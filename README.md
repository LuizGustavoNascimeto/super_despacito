# Super despacito

O gateway lê o Arduino na serial e grava cada evento. A página mostra esses horários.

São dois processos. Os dois ficam abertos ao mesmo tempo.

## Gateway

Precisa do Go 1.26, como em `gateway-go/go.mod`. No PowerShell ou no terminal, a partir da pasta do gateway:

```bash
cd gateway-go
go run .
```

Sobe em `http://127.0.0.1:8080`. Entrada em `/events`, saída em `/saidas`. Os arquivos `data.csv` e `exit.csv` aparecem nessa pasta.

A serial está fixa em `COM3`, 9600. Sem o Arduino nessa porta o HTTP continua no ar e a serial tenta de novo. Com o Arduino, abrir a COM reseta a placa.

## Web

A página é estática, na pasta `web`. O CORS do gateway só aceita `http://localhost:3000`. Abra esse endereço, não `127.0.0.1:3000`.

Em outro terminal:

```bash
cd web
python -m http.server 3000
```

Aí abra [http://localhost:3000](http://localhost:3000). O gateway já precisa estar rodando. Sem ele, o topo da página fica sem ligação.
