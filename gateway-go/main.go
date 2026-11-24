package main

import (
	"log"
	"net/http"
)

const (
	arquivoEntrada = "data.csv"
	arquivoSaida   = "exit.csv"
	enderecoHTTP   = "127.0.0.1:8080"
)

func main() {
	entrada := novaBase(arquivoEntrada)
	saida := novaBase(arquivoSaida)
	go loopSerial(entrada, saida)

	mux := http.NewServeMux()
	mux.HandleFunc("/events", entrada.tratarEventos)
	mux.HandleFunc("/saidas", saida.tratarEventos)
	log.Println("HTTP em", enderecoHTTP)
	log.Fatal(http.ListenAndServe(enderecoHTTP, mux))
}
