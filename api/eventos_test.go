package main

import (
	"bufio"
	"encoding/binary"
	"net/http"
	"net/http/httptest"
	"net/url"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

func quadroBytes(tipo, fonte byte, ms ...uint32) []byte {
	b := []byte{marcaFrame, tipo, fonte, byte(len(ms))}
	var u [4]byte
	for _, v := range ms {
		binary.LittleEndian.PutUint32(u[:], v)
		b = append(b, u[:]...)
	}
	return b
}

func TestExtrairQuadros(t *testing.T) {
	frame := quadroBytes(tipoEntrada, 30, 1000, 2000)
	buf := []byte{0x00, 0xAA, 0x7F}
	buf = append(buf, frame...)
	buf = append(buf, marcaFrame, tipoSetup)

	qs, resto := extrairQuadros(buf)
	if len(qs) != 1 || qs[0].fonte != 30 || len(qs[0].ms) != 2 || qs[0].ms[1] != 2000 {
		t.Fatalf("quadros=%v", qs)
	}
	if len(resto) != 2 || resto[0] != marcaFrame || resto[1] != tipoSetup {
		t.Fatalf("resto=%v", resto)
	}
}

func TestSessao(t *testing.T) {
	var s conexao
	ancora := time.Date(2026, 11, 18, 12, 0, 0, 0, fuso)

	if _, ok := s.aplicar(tipoEntrada, 50, ancora); ok {
		t.Fatal("evento antes de SETUP")
	}
	if _, ok := s.aplicar(tipoBegin, 0, ancora); ok {
		t.Fatal("BEGIN nao grava")
	}
	if _, ok := s.aplicar(tipoSetup, 1000, ancora); ok {
		t.Fatal("SETUP nao grava")
	}
	if _, ok := s.aplicar(tipoEntrada, 1500, ancora); ok {
		t.Fatal("evento antes de BEGIN")
	}
	if _, ok := s.aplicar(tipoBegin, 1000, ancora); ok {
		t.Fatal("BEGIN nao grava")
	}

	want := ancora.Add(1500 * time.Millisecond)
	got, ok := s.aplicar(tipoEntrada, 2500, want)
	if !ok {
		t.Fatal("evento valido")
	}
	if !got.Equal(want) {
		t.Fatalf("got %s want %s", got, want)
	}
	if _, ok := s.aplicar(tipoEntrada, 999, ancora); ok {
		t.Fatal("millis menor que BEGIN")
	}

	nova := ancora.Add(time.Hour)
	s.aplicar(tipoSetup, 10, nova)
	if _, ok := s.aplicar(tipoEntrada, 20, nova); ok {
		t.Fatal("SETUP novo exige BEGIN")
	}
	s.aplicar(tipoBegin, 10, nova)
	got, ok = s.aplicar(tipoEntrada, 11, nova.Add(time.Millisecond))
	if !ok || !got.Equal(nova.Add(time.Millisecond)) {
		t.Fatalf("reancora got %s ok %v", got, ok)
	}

	outro := nova.Add(time.Minute)
	s.aplicar(tipoBegin, 100, outro)
	got, ok = s.aplicar(tipoEntrada, 110, outro.Add(10*time.Millisecond))
	if !ok || !got.Equal(outro.Add(10*time.Millisecond)) {
		t.Fatalf("segundo BEGIN got %s ok %v", got, ok)
	}

	futuro := outro.Add(time.Duration(10+48*60*60*1000-100) * time.Millisecond)
	got, ok = s.aplicar(tipoEntrada, 10+48*60*60*1000, nova)
	if !ok || !got.Equal(futuro) {
		t.Fatalf("futuro got %s ok %v", got, ok)
	}
}

func TestFontesNaoDividemRelogio(t *testing.T) {
	sessoes := map[byte]*conexao{}
	ancora := time.Date(2026, 11, 23, 20, 0, 0, 0, fuso)
	if _, ok := aplicarFonte(sessoes, 30, tipoSetup, 1000, ancora); ok {
		t.Fatal("setup grava")
	}
	inicio30 := ancora.Add(4 * time.Second)
	aplicarFonte(sessoes, 30, tipoBegin, 1800, inicio30)
	got, ok := aplicarFonte(sessoes, 30, tipoEntrada, 2800, ancora.Add(5*time.Second))
	if !ok || !got.Equal(ancora.Add(5*time.Second)) {
		t.Fatalf("entrada %s ok %v", got, ok)
	}

	if _, ok := aplicarFonte(sessoes, 2, tipoSetup, 900000, ancora); ok {
		t.Fatal("setup saida grava")
	}
	inicio2 := ancora.Add(4 * time.Second)
	aplicarFonte(sessoes, 2, tipoBegin, 900000, inicio2)
	got, ok = aplicarFonte(sessoes, 2, tipoSaida, 900500, ancora.Add(4500*time.Millisecond))
	if !ok || !got.Equal(ancora.Add(4500*time.Millisecond)) {
		t.Fatalf("saida %s ok %v", got, ok)
	}
	got, ok = aplicarFonte(sessoes, 30, tipoEntrada, 3800, ancora.Add(6*time.Second))
	if !ok || !got.Equal(ancora.Add(6*time.Second)) {
		t.Fatalf("entrada depois da saida %s ok %v", got, ok)
	}
}

func TestChaveMorreComAConexao(t *testing.T) {
	dir := t.TempDir()
	entrada := novaBase(filepath.Join(dir, "data.csv"))
	saida := novaBase(filepath.Join(dir, "exit.csv"))
	sessoes := map[byte]*conexao{}
	agora := time.Date(2026, 12, 2, 20, 0, 0, 0, fuso)
	q := func(tipo, fonte byte, ms ...uint32) quadro {
		return quadro{tipo: tipo, fonte: fonte, ms: ms}
	}
	if tratarFonte(sessoes, q(tipoSetup, 30, 1000), agora, entrada, saida) != respOk {
		t.Fatal("setup")
	}
	if tratarFonte(sessoes, q(tipoEntrada, 30, 1100), agora, entrada, saida) != respNoConn {
		t.Fatal("evento sem begin")
	}
	if tratarFonte(sessoes, q(tipoBegin, 30, 1000), agora, entrada, saida) != respOk {
		t.Fatal("begin")
	}
	if tratarFonte(sessoes, q(tipoEntrada, 30, 1100, 1200), agora, entrada, saida) != respOk {
		t.Fatal("lote")
	}
	if tratarFonte(sessoes, q(tipoEntrada, 30, 1100), agora, entrada, saida) != respOk {
		t.Fatal("repetido")
	}
	if tratarFonte(sessoes, q(tipoSetup, 2, 50), agora, entrada, saida) != respOk {
		t.Fatal("setup 2")
	}
	if tratarFonte(sessoes, q(tipoSetup, 30, 9000), agora, entrada, saida) != respOk {
		t.Fatal("setup de novo")
	}
	if len(sessoes[30].visto) != 0 || !sessoes[2].conhecida {
		t.Fatal("chaves")
	}
	corpo, err := os.ReadFile(entrada.caminho)
	if err != nil {
		t.Fatal(err)
	}
	if strings.Count(string(corpo), "\n") != 3 {
		t.Fatalf("csv %s", corpo)
	}
}

func TestTruncaEventoFuturoNoCSV(t *testing.T) {
	dir := t.TempDir()
	caminho := filepath.Join(dir, "data.csv")
	corpo := "timestamp\n2027-01-10T17:13:51.5796646-03:00\n2026-11-18T20:46:26.8609391-03:00\n"
	if err := os.WriteFile(caminho, []byte(corpo), 0644); err != nil {
		t.Fatal(err)
	}
	b := novaBase(caminho)
	antes := time.Now().Add(-time.Second)
	out := b.lerCasa(filtro{})
	if len(out) != 2 {
		t.Fatalf("linhas %d", len(out))
	}
	got, err := time.Parse(time.RFC3339Nano, out[0])
	if err != nil || got.Before(antes) || got.After(time.Now()) {
		t.Fatalf("truncado %s err %v", out[0], err)
	}
	if out[1] != "2026-11-18T20:46:26.8609391-03:00" {
		t.Fatalf("vizinho %s", out[1])
	}
	disco, err := os.ReadFile(caminho)
	if err != nil || strings.Contains(string(disco), "2027-01-10") {
		t.Fatalf("csv %s err %v", disco, err)
	}
	deNovo := b.lerCasa(filtro{})
	if deNovo[0] != out[0] {
		t.Fatalf("releitura %s vs %s", deNovo[0], out[0])
	}
}

func TestFiltroDiaInteiro(t *testing.T) {
	q := url.Values{}
	q.Set("startDate", "2026-11-18")
	q.Set("endDate", "2026-11-18")
	f, err := parseFiltro(q)
	if err != nil {
		t.Fatal(err)
	}

	dentro := time.Date(2026, 11, 18, 23, 59, 59, 999999999, fuso)
	antes := time.Date(2026, 11, 17, 23, 59, 59, 0, fuso)
	depois := time.Date(2026, 11, 19, 0, 0, 0, 0, fuso)
	if !f.casa(dentro) || f.casa(antes) || f.casa(depois) {
		t.Fatalf("intervalo fechado dentro=%v antes=%v depois=%v", f.casa(dentro), f.casa(antes), f.casa(depois))
	}

	soFim, err := parseFiltro(url.Values{"endDate": {"2026-11-18"}})
	if err != nil {
		t.Fatal(err)
	}
	if !soFim.casa(antes) || !soFim.casa(dentro) || soFim.casa(depois) {
		t.Fatal("so endDate")
	}

	soInicio, err := parseFiltro(url.Values{"startDate": {"2026-11-18"}})
	if err != nil {
		t.Fatal(err)
	}
	if soInicio.casa(antes) || !soInicio.casa(dentro) || !soInicio.casa(depois) {
		t.Fatal("so startDate")
	}

	if _, err := parseFiltro(url.Values{"startDate": {"18-11-2026"}}); err == nil {
		t.Fatal("data invalida")
	}
}

func TestSSEHistoricoELive(t *testing.T) {
	dir := t.TempDir()
	caminho := filepath.Join(dir, "data.csv")
	corpo := "timestamp\n2026-11-18T20:46:26.8609391-03:00\n2026-11-17T10:00:00-03:00\n"
	if err := os.WriteFile(caminho, []byte(corpo), 0644); err != nil {
		t.Fatal(err)
	}

	b := novaBase(caminho)
	mux := http.NewServeMux()
	mux.HandleFunc("/events", b.tratarEventos)
	srv := httptest.NewServer(mux)
	t.Cleanup(srv.Close)

	res, err := http.Get(srv.URL + "/events?startDate=2026-11-18&endDate=2026-11-18")
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { res.Body.Close() })

	if res.StatusCode != http.StatusOK {
		t.Fatalf("status %d", res.StatusCode)
	}
	if got := res.Header.Get("Access-Control-Allow-Origin"); got != origemCORS {
		t.Fatalf("cors %s", got)
	}
	if ct := res.Header.Get("Content-Type"); ct != "text/event-stream" {
		t.Fatalf("content-type %s", ct)
	}

	lido := make(chan string, 4)
	go func() {
		sc := bufio.NewScanner(res.Body)
		var bloco strings.Builder
		for sc.Scan() {
			linha := sc.Text()
			if linha == "" {
				if bloco.Len() > 0 {
					lido <- bloco.String()
					bloco.Reset()
				}
				continue
			}
			bloco.WriteString(linha)
			bloco.WriteByte('\n')
		}
	}()

	select {
	case got := <-lido:
		if got != "data: 2026-11-18T20:46:26.8609391-03:00\n" {
			t.Fatalf("historico %q", got)
		}
	case <-time.After(2 * time.Second):
		t.Fatal("timeout historico")
	}

	fora := time.Date(2026, 11, 19, 12, 0, 0, 0, fuso)
	if err := b.gravar(fora); err != nil {
		t.Fatal(err)
	}
	dentro := time.Date(2026, 11, 18, 21, 0, 0, 0, fuso)
	if err := b.gravar(dentro); err != nil {
		t.Fatal(err)
	}

	select {
	case got := <-lido:
		want := "data: " + dentro.Format(time.RFC3339Nano) + "\n"
		if got != want {
			t.Fatalf("live %q", got)
		}
	case <-time.After(2 * time.Second):
		t.Fatal("timeout live")
	}

	salvo, err := os.ReadFile(caminho)
	if err != nil {
		t.Fatal(err)
	}
	texto := string(salvo)
	if !strings.Contains(texto, "2026-11-18T20:46:26.8609391-03:00") {
		t.Fatal("apagou historico")
	}
	if !strings.Contains(texto, fora.Format(time.RFC3339Nano)) {
		t.Fatal("nao gravou fora do filtro")
	}
	if !strings.Contains(texto, dentro.Format(time.RFC3339Nano)) {
		t.Fatal("nao gravou dentro do filtro")
	}
}

func TestDataInvalida(t *testing.T) {
	b := novaBase(filepath.Join(t.TempDir(), "data.csv"))
	req := httptest.NewRequest(http.MethodGet, "/events?endDate=2026-13-40", nil)
	rec := httptest.NewRecorder()
	b.tratarEventos(rec, req)
	if rec.Code != http.StatusBadRequest {
		t.Fatalf("status %d", rec.Code)
	}
}
