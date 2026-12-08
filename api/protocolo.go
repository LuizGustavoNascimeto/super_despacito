package main

import (
	"encoding/binary"
	"log"
	"time"
)

const (
	marcaFrame  byte = 0xAA
	tipoSetup   byte = 0x01
	tipoBegin   byte = 0x02
	tipoEntrada byte = 0x03
	tipoSaida   byte = 0x04
	respOk      byte = 0
	respNoConn  byte = 1
	respFalha   byte = 2
	// shortcut: nRF24 cabe 32 bytes, 6 millis por quadro; o no guarda 10 e manda em mais de um ACK
	maxMillis = 6
	tamCabo   = 4
)

// Quadro serial: 0xAA, tipo, fonte, len, millis[len] uint32 little-endian.
// SETUP e BEGIN usam len 1. ENTRADA e SAIDA usam len de 1 a 6.

type quadro struct {
	tipo  byte
	fonte byte
	ms    []uint32
}

type conexao struct {
	fonte       byte
	conhecida   bool
	aberta      bool
	millisBegin uint32
	relogio     time.Time
	visto       map[uint32]struct{}
}

func novaConexao(fonte byte) *conexao {
	return &conexao{fonte: fonte, visto: map[uint32]struct{}{}}
}

func tipoValido(tipo byte) bool {
	return tipo == tipoSetup || tipo == tipoBegin || tipo == tipoEntrada || tipo == tipoSaida
}

func extrairQuadros(buf []byte) (qs []quadro, resto []byte) {
	i := 0
	for i < len(buf) {
		if buf[i] != marcaFrame {
			i++
			continue
		}
		if i+tamCabo > len(buf) {
			break
		}
		tipo := buf[i+1]
		n := int(buf[i+3])
		if !tipoValido(tipo) || n < 1 || n > maxMillis {
			i++
			continue
		}
		tam := tamCabo + n*4
		if i+tam > len(buf) {
			break
		}
		ms := make([]uint32, n)
		for k := 0; k < n; k++ {
			off := i + tamCabo + k*4
			ms[k] = binary.LittleEndian.Uint32(buf[off : off+4])
		}
		qs = append(qs, quadro{tipo: tipo, fonte: buf[i+2], ms: ms})
		i += tam
	}
	resto = append([]byte(nil), buf[i:]...)
	return qs, resto
}

func (c *conexao) aplicar(tipo byte, ms uint32, agora time.Time) (time.Time, bool) {
	switch tipo {
	case tipoSetup:
		c.conhecida = true
		c.aberta = false
		log.Printf("SETUP fonte=%d millis=%d", c.fonte, ms)
		return time.Time{}, false
	case tipoBegin:
		if !c.conhecida {
			log.Printf("BEGIN antes de SETUP, ignorado")
			return time.Time{}, false
		}
		c.aberta = true
		c.millisBegin = ms
		c.relogio = agora
		log.Printf("BEGIN fonte=%d millis=%d", c.fonte, ms)
		return time.Time{}, false
	case tipoEntrada, tipoSaida:
		if !c.aberta {
			log.Println("EVENT antes de BEGIN, ignorado")
			return time.Time{}, false
		}
		if ms < c.millisBegin {
			log.Printf("EVENT millis=%d menor que BEGIN %d, ignorado", ms, c.millisBegin)
			return time.Time{}, false
		}
		delta := time.Duration(ms-c.millisBegin) * time.Millisecond
		return c.relogio.Add(delta), true
	default:
		return time.Time{}, false
	}
}

func aplicarFonte(sessoes map[byte]*conexao, fonte, tipo byte, ms uint32, agora time.Time) (time.Time, bool) {
	c := sessoes[fonte]
	if c == nil {
		if tipo != tipoSetup {
			log.Printf("fonte %d sem SETUP, ignorado", fonte)
			return time.Time{}, false
		}
		c = novaConexao(fonte)
		sessoes[fonte] = c
	}
	return c.aplicar(tipo, ms, agora)
}

func tratarFonte(sessoes map[byte]*conexao, q quadro, agora time.Time, entrada, saida *base) byte {
	if q.tipo == tipoSetup {
		if len(q.ms) != 1 {
			return respFalha
		}
		c := novaConexao(q.fonte)
		c.conhecida = true
		sessoes[q.fonte] = c
		log.Printf("SETUP fonte=%d millis=%d", q.fonte, q.ms[0])
		return respOk
	}

	c := sessoes[q.fonte]
	if c == nil || !c.conhecida {
		log.Printf("NO_CONN fonte=%d", q.fonte)
		return respNoConn
	}
	if q.tipo == tipoBegin {
		if len(q.ms) != 1 {
			return respFalha
		}
		c.aberta = true
		c.millisBegin = q.ms[0]
		c.relogio = agora
		log.Printf("BEGIN fonte=%d millis=%d", c.fonte, q.ms[0])
		return respOk
	}
	if q.tipo != tipoEntrada && q.tipo != tipoSaida {
		return respFalha
	}
	if !c.aberta || len(q.ms) == 0 {
		log.Printf("NO_CONN fonte=%d", c.fonte)
		return respNoConn
	}
	for _, ms := range q.ms {
		if ms < c.millisBegin {
			log.Printf("EVENT millis=%d menor que BEGIN %d", ms, c.millisBegin)
			return respNoConn
		}
	}

	destino := entrada
	if q.tipo == tipoSaida {
		destino = saida
	}
	falhou := false
	for _, ms := range q.ms {
		if _, ok := c.visto[ms]; ok {
			log.Printf("conflito fonte=%d millis=%d", c.fonte, ms)
			continue
		}
		quando, ok := c.aplicar(q.tipo, ms, agora)
		if !ok {
			return respNoConn
		}
		if err := destino.gravar(quando); err != nil {
			log.Println("erro ao escrever no csv:", err)
			falhou = true
			continue
		}
		c.visto[ms] = struct{}{}
	}
	if falhou {
		return respFalha
	}
	return respOk
}
