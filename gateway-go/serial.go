package main

import (
	"log"
	"time"

	"go.bug.st/serial"
)

const (
	portaSerial    = "COM3"
	baud           = 9600
	pausaReconexao = 2 * time.Second
)

func loopSerial(entrada, saida *base) {
	sessoes := map[byte]*conexao{}
	for {
		// Abrir a COM reseta o Nano. A conexao da API fica: a queda da
		// serial nao apaga as chaves. So um SETUP novo apaga a daquela fonte.
		port, err := serial.Open(portaSerial, &serial.Mode{BaudRate: baud})
		if err != nil {
			log.Println("erro ao abrir", portaSerial, ":", err)
			time.Sleep(pausaReconexao)
			continue
		}
		log.Println(portaSerial, "aberta em 9600")
		lerPorta(port, entrada, saida, sessoes)
		port.Close()
		log.Println("serial caiu, reabrindo", portaSerial)
		time.Sleep(pausaReconexao)
	}
}

func lerPorta(port serial.Port, entrada, saida *base, sessoes map[byte]*conexao) {
	acc := make([]byte, 0, 64)
	tmp := make([]byte, 256)

	for {
		n, err := port.Read(tmp)
		if n > 0 {
			acc = append(acc, tmp[:n]...)
			quadros, resto := extrairQuadros(acc)
			acc = resto
			for _, q := range quadros {
				veredito := tratarFonte(sessoes, q, time.Now(), entrada, saida)
				if _, werr := port.Write([]byte{veredito}); werr != nil {
					log.Println("erro ao responder serial:", werr)
				}
			}
		}
		if err != nil {
			log.Println("erro na serial:", err)
			return
		}
	}
}
