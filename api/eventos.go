package main

import (
	"fmt"
	"log"
	"net/http"
	"net/url"
	"os"
	"strings"
	"sync"
	"time"
)

const origemCORS = "http://localhost:3000"

var fuso = time.FixedZone("-03:00", -3*60*60)

type filtro struct {
	temInicio bool
	inicio    time.Time
	temFim    bool
	fim       time.Time
}

func (f filtro) casa(t time.Time) bool {
	if f.temInicio && t.Before(f.inicio) {
		return false
	}
	if f.temFim && !t.Before(f.fim) {
		return false
	}
	return true
}

func parseFiltro(q url.Values) (filtro, error) {
	var f filtro
	if s := q.Get("startDate"); s != "" {
		t, err := time.ParseInLocation("2006-01-02", s, fuso)
		if err != nil {
			return filtro{}, fmt.Errorf("startDate")
		}
		f.temInicio = true
		f.inicio = t
	}
	if s := q.Get("endDate"); s != "" {
		t, err := time.ParseInLocation("2006-01-02", s, fuso)
		if err != nil {
			return filtro{}, fmt.Errorf("endDate")
		}
		f.temFim = true
		f.fim = t.AddDate(0, 0, 1)
	}
	return f, nil
}

type base struct {
	caminho  string
	mu       sync.Mutex
	clientes map[chan string]filtro
}

func novaBase(caminho string) *base {
	return &base{
		caminho:  caminho,
		clientes: make(map[chan string]filtro),
	}
}

func (b *base) gravar(t time.Time) error {
	linha := t.Format(time.RFC3339Nano)
	b.mu.Lock()
	defer b.mu.Unlock()

	if err := anexarLinha(b.caminho, linha); err != nil {
		return err
	}
	for ch, f := range b.clientes {
		if !f.casa(t) {
			continue
		}
		select {
		case ch <- linha:
		default:
			log.Println("cliente SSE lento, evento nao empurrado")
		}
	}
	return nil
}

func (b *base) assinar(f filtro) (hist []string, ch chan string, cancelar func()) {
	b.mu.Lock()
	defer b.mu.Unlock()

	hist = b.lerCasa(f)
	ch = make(chan string, 256)
	b.clientes[ch] = f
	cancelar = func() {
		b.mu.Lock()
		delete(b.clientes, ch)
		b.mu.Unlock()
	}
	return hist, ch, cancelar
}

func (b *base) lerCasa(f filtro) []string {
	dados, err := os.ReadFile(b.caminho)
	if err != nil {
		if !os.IsNotExist(err) {
			log.Println("erro ao ler csv:", err)
		}
		return nil
	}

	agora := time.Now()
	var out []string
	var gravar []string
	mudou := false
	for _, linha := range strings.Split(string(dados), "\n") {
		linha = strings.TrimSpace(strings.TrimSuffix(linha, "\r"))
		if linha == "" {
			continue
		}
		if linha == "timestamp" {
			gravar = append(gravar, linha)
			continue
		}
		t, err := time.Parse(time.RFC3339Nano, linha)
		if err != nil {
			log.Println("linha ignorada:", linha)
			gravar = append(gravar, linha)
			continue
		}
		if t.After(agora) {
			t = agora
			linha = t.Format(time.RFC3339Nano)
			mudou = true
			log.Printf("evento futuro truncado para %s", linha)
		}
		gravar = append(gravar, linha)
		if f.casa(t) {
			out = append(out, linha)
		}
	}
	if mudou {
		if err := os.WriteFile(b.caminho, []byte(strings.Join(gravar, "\n")+"\n"), 0644); err != nil {
			log.Println("erro ao truncar csv:", err)
		}
	}
	return out
}

func anexarLinha(path, linha string) error {
	novo := false
	if _, err := os.Stat(path); os.IsNotExist(err) {
		novo = true
	}

	f, err := os.OpenFile(path, os.O_APPEND|os.O_CREATE|os.O_WRONLY, 0644)
	if err != nil {
		return err
	}
	defer f.Close()

	if novo {
		if _, err := fmt.Fprintln(f, "timestamp"); err != nil {
			return err
		}
	}
	_, err = fmt.Fprintln(f, linha)
	return err
}

func (b *base) tratarEventos(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Access-Control-Allow-Origin", origemCORS)
	w.Header().Set("Access-Control-Allow-Methods", "GET, OPTIONS")

	if r.Method == http.MethodOptions {
		w.WriteHeader(http.StatusNoContent)
		return
	}
	if r.Method != http.MethodGet {
		http.Error(w, "metodo", http.StatusMethodNotAllowed)
		return
	}

	f, err := parseFiltro(r.URL.Query())
	if err != nil {
		http.Error(w, "data invalida", http.StatusBadRequest)
		return
	}

	flusher, ok := w.(http.Flusher)
	if !ok {
		http.Error(w, "stream", http.StatusInternalServerError)
		return
	}

	w.Header().Set("Content-Type", "text/event-stream")
	w.Header().Set("Cache-Control", "no-cache")
	w.Header().Set("Connection", "keep-alive")

	hist, ch, cancelar := b.assinar(f)
	defer cancelar()

	for _, linha := range hist {
		if r.Context().Err() != nil {
			return
		}
		fmt.Fprintf(w, "data: %s\n\n", linha)
		flusher.Flush()
	}
	// Sem histórico o loop acima não corre. Sem este flush o browser
	// não abre o SSE e a página fica em "ligando".
	flusher.Flush()

	for {
		select {
		case <-r.Context().Done():
			return
		case linha := <-ch:
			if _, err := fmt.Fprintf(w, "data: %s\n\n", linha); err != nil {
				return
			}
			flusher.Flush()
		}
	}
}
