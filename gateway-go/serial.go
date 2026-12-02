package main

import (
	"encoding/binary"
	"log"
	"strconv"
	"time"

	"go.bug.st/serial"
)

const (
	portaSerial         = "COM3"
	baud                = 9600
	pausaReconexao      = 2 * time.Second
	marcaFrame     byte = 0xAA
	tipoSetup      byte = 0x01
	tipoBegin      byte = 0x02
	tipoEntrada    byte = 0x03
	tipoSaida      byte = 0x04
	tamFrame            = 7
	respOk         byte = 0
	respNoConn     byte = 1
)

// Frame de 7 bytes: 0xAA, tipo, fonte, millis uint32 little-endian.
// SETUP apresenta a fonte e fecha a sessao. Cada BEGIN abre a sessao
// e grava o millis daquele no como referencial. ENTRADA grava data.csv.
// SAIDA grava exit.csv. fonte+millis repetido nao reaplica.
// Cada quadro recebe um byte de volta: 0 ok, 1 NO_CONN.

type sessao struct {
	fonte       byte
	conhecida   bool
	aberta      bool
	millisBegin uint32
	relogio     time.Time
}

func (s *sessao) aplicar(tipo byte, ms uint32, agora time.Time) (time.Time, bool) {
	switch tipo {
	case tipoSetup:
		s.conhecida = true
		s.aberta = false
		log.Printf("SETUP fonte=%d millis=%d", s.fonte, ms)
		return time.Time{}, false
	case tipoBegin:
		if !s.conhecida {
			log.Printf("BEGIN antes de SETUP, ignorado")
			return time.Time{}, false
		}
		s.aberta = true
		s.millisBegin = ms
		s.relogio = agora
		log.Printf("BEGIN fonte=%d millis=%d", s.fonte, ms)
		return time.Time{}, false
	case tipoEntrada, tipoSaida:
		if !s.aberta {
			log.Println("EVENT antes de BEGIN, ignorado")
			return time.Time{}, false
		}
		if ms < s.millisBegin {
			log.Printf("EVENT millis=%d menor que BEGIN %d, ignorado", ms, s.millisBegin)
			return time.Time{}, false
		}
		delta := time.Duration(ms-s.millisBegin) * time.Millisecond
		return s.relogio.Add(delta), true
	default:
		return time.Time{}, false
	}
}

func tipoValido(tipo byte) bool {
	return tipo == tipoSetup || tipo == tipoBegin || tipo == tipoEntrada || tipo == tipoSaida
}

func extrairFrames(buf []byte) (frames [][7]byte, resto []byte) {
	i := 0
	for len(buf[i:]) >= tamFrame {
		if buf[i] != marcaFrame || !tipoValido(buf[i+1]) {
			i++
			continue
		}
		var frame [7]byte
		copy(frame[:], buf[i:i+tamFrame])
		frames = append(frames, frame)
		i += tamFrame
	}
	resto = append([]byte(nil), buf[i:]...)
	return frames, resto
}

// shortcut: concatena decimal sem separador; fonte 2 é prefixo de 25, separar se entrar placa de um dígito
func chaveEvento(fonte byte, ms uint32) string {
	return strconv.FormatUint(uint64(fonte), 10) + strconv.FormatUint(uint64(ms), 10)
}

func loopSerial(entrada, saida *base) {
	visto := map[string]struct{}{}
	for {
		// Abrir a COM reseta o Nano. Ler na hora: o frame de SETUP
		// chega nesse intervalo. Purge depois do boot apaga ele.
		port, err := serial.Open(portaSerial, &serial.Mode{BaudRate: baud})
		if err != nil {
			log.Println("erro ao abrir", portaSerial, ":", err)
			time.Sleep(pausaReconexao)
			continue
		}
		log.Println(portaSerial, "aberta em 9600")
		lerPorta(port, entrada, saida, visto)
		port.Close()
		log.Println("serial caiu, reabrindo", portaSerial)
		time.Sleep(pausaReconexao)
	}
}

func aplicarFonte(sessoes map[byte]*sessao, fonte, tipo byte, ms uint32, agora time.Time) (time.Time, bool) {
	s := sessoes[fonte]
	if s == nil {
		if tipo != tipoSetup {
			log.Printf("fonte %d sem SETUP, ignorado", fonte)
			return time.Time{}, false
		}
		s = &sessao{fonte: fonte}
		sessoes[fonte] = s
	}
	return s.aplicar(tipo, ms, agora)
}

func lerPorta(port serial.Port, entrada, saida *base, visto map[string]struct{}) {
	acc := make([]byte, 0, 64)
	tmp := make([]byte, 256)
	sessoes := map[byte]*sessao{}

	for {
		n, err := port.Read(tmp)
		if n > 0 {
			acc = append(acc, tmp[:n]...)
			frames, resto := extrairFrames(acc)
			acc = resto
			for _, frame := range frames {
				tipo := frame[1]
				fonte := frame[2]
				ms := binary.LittleEndian.Uint32(frame[3:7])
				chave := chaveEvento(fonte, ms)
				veredito := respNoConn
				if _, ok := visto[chave]; ok {
					log.Printf("conflito fonte=%d millis=%d", fonte, ms)
					veredito = respOk
				} else {
					antes := sessoes[fonte]
					semSetup := antes == nil || !antes.conhecida
					beginAceito := tipo == tipoBegin && !semSetup
					quando, ok := aplicarFonte(sessoes, fonte, tipo, ms, time.Now())
					aceito := false
					if tipo == tipoSetup {
						aceito = true
					} else if tipo == tipoBegin {
						aceito = beginAceito
					} else if ok {
						destino := entrada
						if tipo == tipoSaida {
							destino = saida
						}
						if err := destino.gravar(quando); err != nil {
							log.Println("erro ao escrever no csv:", err)
						} else {
							aceito = true
						}
					}
					if aceito {
						if tipo == tipoEntrada || tipo == tipoSaida {
							visto[chave] = struct{}{}
						}
						veredito = respOk
					}
				}
				if veredito == respNoConn {
					log.Printf("NO_CONN fonte=%d millis=%d", fonte, ms)
				}
				if _, err := port.Write([]byte{veredito}); err != nil {
					log.Println("erro ao responder serial:", err)
				}
			}
		}
		if err != nil {
			log.Println("erro na serial:", err)
			return
		}
	}
}
