# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Stack

HTML, CSS e JS estáticos. Uma página. Sem framework. Escolha do usuário.

## Users

Quem opera o gateway na bancada, ao vivo, ao lado do Arduino, e quem revisa um intervalo de datas depois. Os dois usam a mesma tela.

## Product Purpose

Mostrar os eventos que o gateway grava a partir da serial. Cada evento é um instante. Sucesso é ver, no intervalo escolhido, em que horas do dia eles caem e ler cada instante sem esforço.

## Positioning

A página é a janela do stream SSE do gateway. O único dado é o timestamp. Não é um painel genérico de analytics.

## Operating Context

O Arduino na COM3 manda frames. O gateway em `127.0.0.1:8080` grava `data.csv` e empurra `GET /events` como SSE. A página abre em `http://localhost:3000` (única origem que o CORS aceita). O fuso dos filtros é `-03:00`.

## Capabilities and Constraints

- Dois cards. O primeiro agrupa eventos em 24 barras, hora do dia `00–23`, no fuso `-03`. O último é a tabela com todos os instantes crus.
- Filtros iguais aos do back: `startDate` e `endDate`, `YYYY-MM-DD`, dia inteiro. Fim inclusivo.
- Status da conexão fica no topo. Não vira card.
- Sem card de pulso, total ou último evento.
- Evento ao vivo entra na hora, no mesmo filtro.
- Sem autenticação, sem outros campos, sem outras rotas.

## Evidence on Hand

Amostra real em `gateway-go/data.csv`: rajadas de timestamps RFC3339 no fuso `-03`. Não inventar outros tipos de evento, clientes ou métricas.

## Product Principles

- Ao vivo e histórico compartilham um stream e um filtro.
- O único fato é quando o evento aconteceu. A tela torna esse instante legível.
- Os filtros são os do back, sem atalho extra.
- Duas vistas só: barras por hora do dia e o registro cru.
