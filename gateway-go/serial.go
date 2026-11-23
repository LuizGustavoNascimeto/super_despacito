package main

import (
	"encoding/binary"
	"log"
	"time"

	"go.bug.st/serial"
)

const (
	portaSerial         = "COM5"
	baud                = 9600
	pausaReconexao      = 2 * time.Second
	marcaFrame     byte = 0xAA
	tipoSetup      byte = 0x01
	tipoBegin      byte = 0x02
	tipoEvento     byte = 0x03
)

// Frame de 6 bytes: 0xAA, tipo, millis uint32 little-endian.
// SETUP reancora e já traz o millis de sync. BEGIN libera evento.
// EVENT grava o millis. Estouro de millis é ignorado.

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
	case tipoEvento:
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
	return tipo == tipoSetup || tipo == tipoBegin || tipo == tipoEvento
}

func extrairFrames(buf []byte) (frames [][6]byte, resto []byte) {
	i := 0
	for len(buf[i:]) >= 6 {
		if buf[i] != marcaFrame || !tipoValido(buf[i+1]) {
			i++
			continue
		}
		var frame [6]byte
		copy(frame[:], buf[i:i+6])
		frames = append(frames, frame)
		i += 6
	}
	resto = append([]byte(nil), buf[i:]...)
	return frames, resto
}

func loopSerial(b *base) {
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
		lerPorta(port, b)
		port.Close()
		log.Println("serial caiu, reabrindo", portaSerial)
		time.Sleep(pausaReconexao)
	}
}

func lerPorta(port serial.Port, b *base) {
	acc := make([]byte, 0, 64)
	tmp := make([]byte, 256)
	var s sessao

	for {
		n, err := port.Read(tmp)
		if n > 0 {
			acc = append(acc, tmp[:n]...)
			frames, resto := extrairFrames(acc)
			acc = resto
			for _, frame := range frames {
				ms := binary.LittleEndian.Uint32(frame[2:6])
				quando, ok := s.aplicar(frame[1], ms, time.Now())
				if !ok {
					continue
				}
				if err := b.gravar(quando); err != nil {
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
