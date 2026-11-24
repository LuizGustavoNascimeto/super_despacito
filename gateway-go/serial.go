package main

import (
	"encoding/binary"
	"log"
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
)

// Frame de 7 bytes: 0xAA, tipo, fonte, millis uint32 little-endian.
// SETUP reancora o relógio daquela fonte. BEGIN libera.
// ENTRADA grava data.csv. SAIDA grava exit.csv.

type sessao struct {
	sincronizada bool
	ouvindo      bool
	millisSetup  uint32
	relogioSetup time.Time
}

func (s *sessao) aplicar(tipo byte, ms uint32, agora time.Time) (time.Time, bool) {
	switch tipo {
	case tipoSetup:
		s.sincronizada = true
		s.ouvindo = false
		s.millisSetup = ms
		s.relogioSetup = agora
		log.Printf("SETUP millis=%d", ms)
		return time.Time{}, false
	case tipoBegin:
		if !s.sincronizada {
			log.Println("BEGIN antes de SETUP, ignorado")
			return time.Time{}, false
		}
		s.ouvindo = true
		log.Println("BEGIN")
		return time.Time{}, false
	case tipoEntrada, tipoSaida:
		if !s.sincronizada || !s.ouvindo {
			log.Println("EVENT antes de BEGIN, ignorado")
			return time.Time{}, false
		}
		if ms < s.millisSetup {
			log.Printf("EVENT millis=%d menor que SETUP %d, ignorado", ms, s.millisSetup)
			return time.Time{}, false
		}
		delta := time.Duration(ms-s.millisSetup) * time.Millisecond
		quando := s.relogioSetup.Add(delta)
		if quando.After(agora) {
			log.Printf("EVENT no futuro %s, truncado", quando.Format(time.RFC3339Nano))
			quando = agora
		}
		return quando, true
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

func loopSerial(entrada, saida *base) {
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
		lerPorta(port, entrada, saida)
		port.Close()
		log.Println("serial caiu, reabrindo", portaSerial)
		time.Sleep(pausaReconexao)
	}
}

func aplicarFonte(sessoes map[byte]*sessao, fonte, tipo byte, ms uint32, agora time.Time) (time.Time, bool) {
	s := sessoes[fonte]
	if s == nil {
		s = &sessao{}
		sessoes[fonte] = s
	}
	return s.aplicar(tipo, ms, agora)
}

func lerPorta(port serial.Port, entrada, saida *base) {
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
				ms := binary.LittleEndian.Uint32(frame[3:7])
				quando, ok := aplicarFonte(sessoes, frame[2], frame[1], ms, time.Now())
				if !ok {
					continue
				}
				destino := entrada
				if frame[1] == tipoSaida {
					destino = saida
				}
				if err := destino.gravar(quando); err != nil {
					log.Println("erro ao escrever no csv:", err)
				}
			}
		}
		if err != nil {
			log.Println("erro na serial:", err)
			return
		}
	}
}
