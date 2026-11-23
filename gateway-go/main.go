package main

import (
	"log"
	"net/http"
)

const (
	arquivo      = "data.csv"
	enderecoHTTP = "127.0.0.1:8080"
)

func main() {
	b := novaBase(arquivo)
	go loopSerial(b)

	mux := http.NewServeMux()
	mux.HandleFunc("/events", b.tratarEventos)
	log.Println("HTTP em", enderecoHTTP)
	log.Fatal(http.ListenAndServe(enderecoHTTP, mux))
}
