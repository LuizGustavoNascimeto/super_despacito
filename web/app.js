const FUSO_MIN = -3 * 60;
const MESES = [
  "janeiro", "fevereiro", "março", "abril", "maio", "junho",
  "julho", "agosto", "setembro", "outubro", "novembro", "dezembro",
];
const RE = /^(\d{4}-\d{2}-\d{2})T(\d{2}):(\d{2}):(\d{2})(\.\d+)?(Z|[+-]\d{2}:\d{2})$/;

function instante(iso, agora) {
  const m = String(iso).trim().match(RE);
  if (!m) return null;
  let fracao = (m[5] || "").slice(1);
  const ms = (fracao + "000").slice(0, 3);
  let t = Date.parse(m[1] + "T" + m[2] + ":" + m[3] + ":" + m[4] + "." + ms + m[6]);
  if (Number.isNaN(t)) return null;
  if (agora == null) agora = Date.now();
  const futuro = t > agora;
  if (futuro) {
    t = agora;
    fracao = String(agora % 1000).padStart(3, "0");
  }
  const f = new Date(t + FUSO_MIN * 60 * 1000);
  const dia = f.getUTCFullYear() + "-" + p2(f.getUTCMonth() + 1) + "-" + p2(f.getUTCDate());
  const hora = f.getUTCHours();
  const mostrado = futuro
    ? dia + "T" + p2(hora) + ":" + p2(f.getUTCMinutes()) + ":" + p2(f.getUTCSeconds()) + "." + fracao + "-03:00"
    : String(iso).trim();
  return {
    t,
    iso: mostrado,
    dia,
    hora,
    relogio: p2(hora) + ":" + p2(f.getUTCMinutes()) + ":" + p2(f.getUTCSeconds()),
    fracao,
  };
}

function barrasJanela(tempos, modo, agora) {
  const passo = modo === "s" ? 1000 : modo === "m" ? 60000 : 3600000;
  const n = modo === "h" ? 24 : 60;
  const fim = Math.floor(agora / passo) * passo;
  const inicio = fim - (n - 1) * passo;
  const contagens = Array(n).fill(0);
  for (let k = 0; k < tempos.length; k++) {
    const i = Math.floor((tempos[k] - inicio) / passo);
    if (i >= 0 && i < n) contagens[i] += 1;
  }
  return { contagens, inicio, passo, n };
}

function rotuloRelogio(ms, modo) {
  const f = new Date(ms + FUSO_MIN * 60 * 1000);
  const hh = p2(f.getUTCHours());
  const mm = p2(f.getUTCMinutes());
  if (modo === "s") return hh + ":" + mm + ":" + p2(f.getUTCSeconds());
  return hh + ":" + mm;
}

function p2(n) {
  return String(n).padStart(2, "0");
}

function degraus(contagens, topo) {
  const max = topo == null ? contagens.reduce((a, b) => Math.max(a, b), 0) : topo;
  return contagens.map((n) => (n === 0 || max === 0 ? 0 : Math.ceil((n / max) * 4)));
}

function urlSerie(caminho, de, ate) {
  const q = new URLSearchParams();
  if (de) q.set("startDate", de);
  if (ate) q.set("endDate", ate);
  const s = q.toString();
  return "http://127.0.0.1:8080" + caminho + (s ? "?" + s : "");
}

function urlEventos(de, ate) {
  return urlSerie("/events", de, ate);
}

function intervaloValido(de, ate) {
  return !(de && ate && ate < de);
}

function ordemEventos(lista, sentido) {
  const copia = lista.slice();
  copia.sort((a, b) => (sentido === "novo" ? b.t - a.t : a.t - b.t));
  return copia;
}

function gradeMes(entrada, saida, ano, mes) {
  const offset = (new Date(Date.UTC(ano, mes - 1, 1)).getUTCDay() + 6) % 7;
  const ultimo = new Date(Date.UTC(ano, mes, 0)).getUTCDate();
  const celulas = [];
  for (let i = 0; i < offset; i++) celulas.push(null);
  for (let d = 1; d <= ultimo; d++) {
    const chave = ano + "-" + p2(mes) + "-" + p2(d);
    celulas.push({ d: d, chave: chave, n: entrada[chave] || 0, s: saida[chave] || 0 });
  }
  return celulas;
}

function maisNovo(lista) {
  let melhor = null;
  for (let i = 0; i < lista.length; i++) {
    if (!melhor || lista[i].t >= melhor.t) melhor = lista[i];
  }
  return melhor;
}

function textoConta(n, uma, varias) {
  return n + " " + (n === 1 ? uma : varias);
}

function rotuloDia(dia) {
  const [y, m, d] = dia.split("-");
  return Number(d) + " de " + MESES[Number(m) - 1] + " de " + y;
}

if (typeof document === "undefined") {
  const a = instante("2026-11-18T20:46:26.8609391-03:00");
  if (!a || a.hora !== 20 || a.dia !== "2026-11-18" || a.relogio !== "20:46:26" || a.fracao !== "8609391") {
    throw new Error("parse " + JSON.stringify(a));
  }
  const z = instante("2026-11-19T02:00:00Z");
  if (!z || z.hora !== 23 || z.dia !== "2026-11-18" || z.relogio !== "23:00:00") {
    throw new Error("fuso " + JSON.stringify(z));
  }
  if (instante("timestamp")) throw new Error("lixo");
  const d = degraus([0, 1, 80]);
  if (d.join() !== "0,1,4") throw new Error("degrau " + d);
  if (degraus([0, 0]).join() !== "0,0") throw new Error("zero");
  const u = urlEventos("2026-11-18", "2026-11-18");
  if (!u.endsWith("?startDate=2026-11-18&endDate=2026-11-18")) throw new Error(u);
  if (urlEventos("", "").includes("?")) throw new Error("vazio");
  if (intervaloValido("2026-11-19", "2026-11-18")) throw new Error("ordem");
  if (!intervaloValido("2026-11-18", "2026-11-18")) throw new Error("mesmo dia");
  const agora = Date.parse("2026-11-18T20:47:46.500-03:00");
  const antigo = Date.parse("2026-11-18T20:46:26.000-03:00");
  const perto = Date.parse("2026-11-18T20:47:46.100-03:00");
  const seg = barrasJanela([antigo, perto], "s", agora);
  if (seg.contagens[59] !== 1 || seg.contagens.reduce((x, y) => x + y, 0) !== 1) throw new Error("60s " + seg.contagens);
  const min = barrasJanela([antigo, perto], "m", agora);
  if (min.contagens.reduce((x, y) => x + y, 0) !== 2) throw new Error("60min");
  const hrs = barrasJanela([antigo, perto], "h", agora);
  if (hrs.contagens[23] !== 2) throw new Error("24h " + hrs.contagens);
  const seq = [{ t: 1 }, { t: 2 }];
  const novo = ordemEventos(seq, "novo");
  if (novo[0].t !== 2 || novo[1].t !== 1 || seq[0].t !== 1) throw new Error("ordem");
  if (ordemEventos(seq, "velho")[0].t !== 1) throw new Error("velho");
  const fora = [{ t: 1 }, { t: 3 }, { t: 2 }];
  if (ordemEventos(fora, "novo").map((x) => x.t).join() !== "3,2,1") throw new Error("novo fora");
  if (ordemEventos(fora, "velho").map((x) => x.t).join() !== "1,2,3") throw new Error("velho fora");
  if (degraus([0, 2], 8).join() !== "0,1") throw new Error("par");
  const su = urlSerie("/saidas", "2026-11-18", "2026-11-18");
  if (!su.endsWith("/saidas?startDate=2026-11-18&endDate=2026-11-18")) throw new Error(su);
  const cal = gradeMes({ "2026-11-18": 4 }, { "2026-11-23": 1 }, 2026, 11);
  const d18 = cal.find((c) => c && c.d === 18);
  const d23 = cal.find((c) => c && c.d === 23);
  if (!d18 || d18.n !== 4 || d18.s !== 0 || d18.chave !== "2026-11-18") throw new Error("cal 18");
  if (!d23 || d23.n !== 0 || d23.s !== 1) throw new Error("cal 23");
  if (cal.filter(Boolean).length !== 30) throw new Error("cal dias");
  if (cal[0] !== null || cal[6].d !== 1) throw new Error("cal semana " + cal.slice(0, 8).map((c) => (c ? c.d : "-")));
  const agoraFixo = Date.parse("2026-11-23T20:34:00.000-03:00");
  const fut = instante("2027-01-10T17:13:51.5796646-03:00", agoraFixo);
  if (!fut || fut.t !== agoraFixo || fut.dia !== "2026-11-23" || fut.hora !== 20 || fut.relogio !== "20:34:00") {
    throw new Error("futuro " + JSON.stringify(fut));
  }
  console.log("ok");
} else {
  const horasEl = document.getElementById("horas");
  const janelaEl = document.getElementById("janela");
  const eixoEl = document.getElementById("eixo");
  const calendarioEl = document.getElementById("calendario");
  const mesRotuloEl = document.getElementById("mes-rotulo");
  const registroEl = document.getElementById("registro");
  const vazioEl = document.getElementById("vazio");
  const erroEl = document.getElementById("erro");
  const textoEl = document.getElementById("ligacao-texto");
  const lampadaEl = document.getElementById("lampada");
  const formEl = document.getElementById("filtro");
  const botoes = [];
  const eventos = [];
  let modo = "s";
  let celulasJanela = [];
  const entradasHora = Array(24).fill(0);
  const saidasHora = Array(24).fill(0);
  const primeiro = Array(24).fill(null);
  let fonteEntrada = null;
  let fonteSaida = null;
  let marcada = -1;
  let diaAberto = "";
  let listaAberta = null;
  let sentido = "velho";
  let mesVista = null;
  let total = 0;
  let aberto = false;
  let ultimoEvento = 0;
  let ultimoPulso = 0;
  const reduzido = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  for (let h = 0; h < 24; h++) {
    const b = document.createElement("button");
    b.type = "button";
    b.className = "celula";
    b.dataset.hora = String(h);
    b.innerHTML = '<span class="trilho"><span class="barra entrada"></span><span class="barra saida"></span></span><span class="num">' + p2(h) + "</span>";
    b.addEventListener("click", () => marcar(h));
    horasEl.appendChild(b);
    botoes.push(b);
  }

  function pintar() {
    const max = Math.max(entradasHora.reduce((a, b) => Math.max(a, b), 0), saidasHora.reduce((a, b) => Math.max(a, b), 0));
    const de = degraus(entradasHora, max);
    const ds = degraus(saidasHora, max);
    const novo = maisNovo(eventos);
    for (let h = 0; h < 24; h++) {
      const b = botoes[h];
      const e = entradasHora[h];
      const s = saidasHora[h];
      b.dataset.vazio = e + s === 0 ? "true" : "false";
      b.dataset.recente = novo && novo.hora === h ? "true" : "false";
      b.disabled = e + s === 0;
      b.setAttribute("aria-pressed", h === marcada ? "true" : "false");
      b.setAttribute("aria-label", p2(h) + " h, " + textoConta(e, "entrada", "entradas") + ", " + textoConta(s, "saída", "saídas"));
      b.querySelector(".entrada").style.setProperty("--degrau", String(de[h]));
      b.querySelector(".saida").style.setProperty("--degrau", String(ds[h]));
    }
  }

  function marcar(h) {
    if (!entradasHora[h] && !saidasHora[h]) return;
    marcada = marcada === h ? -1 : h;
    registroEl.querySelectorAll(".marcada").forEach((el) => el.classList.remove("marcada"));
    if (marcada >= 0) {
      registroEl.querySelectorAll('[data-hora="' + marcada + '"]').forEach((el) => el.classList.add("marcada"));
      if (primeiro[marcada]) {
        primeiro[marcada].scrollIntoView({ block: "center", behavior: reduzido ? "auto" : "smooth" });
      }
    }
    pintar();
  }

  function anexar(ev) {
    if (ev.dia !== diaAberto) {
      diaAberto = ev.dia;
      const titulo = document.createElement("h3");
      titulo.className = "dia";
      titulo.textContent = rotuloDia(ev.dia) + ", -03:00";
      listaAberta = document.createElement("ol");
      listaAberta.className = "lista";
      registroEl.appendChild(titulo);
      registroEl.appendChild(listaAberta);
    }
    const li = document.createElement("li");
    li.dataset.hora = String(ev.hora);
    if (ev.hora === marcada) li.classList.add("marcada");
    li.title = ev.iso;
    const tempo = document.createElement("span");
    tempo.className = "relogio";
    tempo.textContent = ev.relogio;
    if (ev.fracao) {
      const fr = document.createElement("span");
      fr.className = "fracao";
      fr.textContent = "." + ev.fracao;
      tempo.appendChild(fr);
    }
    const tipo = document.createElement("span");
    tipo.className = "tipo " + ev.tipo;
    tipo.textContent = ev.tipo === "saida" ? "saída" : "entrada";
    li.appendChild(tempo);
    li.appendChild(tipo);
    listaAberta.appendChild(li);
    if (!primeiro[ev.hora]) primeiro[ev.hora] = li;
  }

  // shortcut: repinta a lista inteira a cada pulso, inserir só a linha nova quando passar de milhares
  function pintarRegistro() {
    registroEl.replaceChildren();
    diaAberto = "";
    listaAberta = null;
    primeiro.fill(null);
    ordemEventos(eventos, sentido).forEach(anexar);
  }

  function pulsar() {
    const agora = Date.now();
    if (agora - ultimoPulso < 200 || reduzido) return;
    ultimoPulso = agora;
    lampadaEl.classList.remove("tick");
    void lampadaEl.offsetWidth;
    lampadaEl.classList.add("tick");
  }

  function montarJanela() {
    const n = modo === "h" ? 24 : 60;
    janelaEl.classList.toggle("densa", n === 60);
    janelaEl.replaceChildren();
    celulasJanela = [];
    for (let i = 0; i < n; i++) {
      const c = document.createElement("div");
      c.className = "celula estatica";
      c.innerHTML = '<span class="trilho"><span class="barra entrada"></span><span class="barra saida"></span></span>';
      janelaEl.appendChild(c);
      celulasJanela.push(c);
    }
    pintarJanela();
  }

  function pintarJanela() {
    const agora = Date.now();
    const entradas = barrasJanela(eventos.filter((ev) => ev.tipo === "entrada").map((ev) => ev.t), modo, agora);
    const saidas = barrasJanela(eventos.filter((ev) => ev.tipo === "saida").map((ev) => ev.t), modo, agora);
    if (celulasJanela.length !== entradas.n) {
      montarJanela();
      return;
    }
    const max = Math.max(
      entradas.contagens.reduce((a, b) => Math.max(a, b), 0),
      saidas.contagens.reduce((a, b) => Math.max(a, b), 0)
    );
    const de = degraus(entradas.contagens, max);
    const ds = degraus(saidas.contagens, max);
    let ultimo = -1;
    for (let i = entradas.n - 1; i >= 0; i--) {
      if (entradas.contagens[i] + saidas.contagens[i] > 0) {
        ultimo = i;
        break;
      }
    }
    const serie = entradas;
    for (let i = 0; i < serie.n; i++) {
      const c = celulasJanela[i];
      const e = entradas.contagens[i];
      const s = saidas.contagens[i];
      c.dataset.vazio = e + s === 0 ? "true" : "false";
      c.dataset.recente = modo === "h" && i === ultimo ? "true" : "false";
      c.setAttribute("aria-label", rotuloRelogio(serie.inicio + i * serie.passo, modo) + ", " + textoConta(e, "entrada", "entradas") + ", " + textoConta(s, "saída", "saídas"));
      c.querySelector(".entrada").style.setProperty("--degrau", String(de[i]));
      c.querySelector(".saida").style.setProperty("--degrau", String(ds[i]));
    }
    eixoEl.replaceChildren();
    [0, Math.floor((serie.n - 1) / 2), serie.n - 1].forEach((i) => {
      const s = document.createElement("span");
      s.textContent = rotuloRelogio(serie.inicio + i * serie.passo, modo);
      eixoEl.appendChild(s);
    });
  }

  function pintarCalendario() {
    if (!mesVista) {
      const dia = maisNovo(eventos);
      if (dia) {
        const p = dia.dia.split("-");
        mesVista = { y: Number(p[0]), m: Number(p[1]) };
      } else {
        const agora = new Date(Date.now() + FUSO_MIN * 60 * 1000);
        mesVista = { y: agora.getUTCFullYear(), m: agora.getUTCMonth() + 1 };
      }
    }
    const contagemEntrada = {};
    const contagemSaida = {};
    for (let i = 0; i < eventos.length; i++) {
      const ev = eventos[i];
      const mapa = ev.tipo === "saida" ? contagemSaida : contagemEntrada;
      mapa[ev.dia] = (mapa[ev.dia] || 0) + 1;
    }
    const novo = maisNovo(eventos);
    mesRotuloEl.textContent = MESES[mesVista.m - 1] + " de " + mesVista.y;
    calendarioEl.replaceChildren();
    gradeMes(contagemEntrada, contagemSaida, mesVista.y, mesVista.m).forEach((c) => {
      const el = document.createElement("div");
      el.className = "dia-cal";
      if (!c) {
        el.classList.add("fora");
        el.setAttribute("aria-hidden", "true");
        calendarioEl.appendChild(el);
        return;
      }
      el.dataset.vazio = c.n + c.s === 0 ? "true" : "false";
      el.dataset.recente = novo && c.chave === novo.dia ? "true" : "false";
      el.setAttribute("aria-label", rotuloDia(c.chave) + ", " + textoConta(c.n, "entrada", "entradas") + ", " + textoConta(c.s, "saída", "saídas"));
      let qtd = "";
      if (c.n) qtd += '<span class="qtd entrada">' + c.n + "</span>";
      if (c.s) qtd += '<span class="qtd saida">' + c.s + "</span>";
      el.innerHTML = "<span>" + c.d + "</span>" + (qtd ? '<span class="qtds">' + qtd + "</span>" : "");
      calendarioEl.appendChild(el);
    });
  }

  function passoMes(delta) {
    let m = mesVista.m + delta;
    let y = mesVista.y;
    if (m < 1) { m = 12; y -= 1; }
    if (m > 12) { m = 1; y += 1; }
    mesVista = { y: y, m: m };
    pintarCalendario();
  }

  function limpar() {
    entradasHora.fill(0);
    saidasHora.fill(0);
    eventos.length = 0;
    primeiro.fill(null);
    marcada = -1;
    diaAberto = "";
    listaAberta = null;
    total = 0;
    registroEl.replaceChildren();
    vazioEl.hidden = true;
    pintar();
    pintarJanela();
    pintarCalendario();
  }

  function estado(nome) {
    textoEl.textContent = nome;
    lampadaEl.classList.toggle("viva", nome === "ao vivo");
    document.getElementById("ligacao").dataset.estado = nome;
  }

  function recontar() {
    entradasHora.fill(0);
    saidasHora.fill(0);
    for (let i = 0; i < eventos.length; i++) {
      if (eventos[i].tipo === "saida") saidasHora[eventos[i].hora] += 1;
      else entradasHora[eventos[i].hora] += 1;
    }
    total = eventos.length;
  }

  // O servidor reenvia o arquivo inteiro a cada conexão.
  function soltar(tipo) {
    let i = 0;
    while (i < eventos.length) {
      if (eventos[i].tipo === tipo) eventos.splice(i, 1);
      else i += 1;
    }
    recontar();
    pintarRegistro();
    pintar();
    pintarJanela();
    pintarCalendario();
    vazioEl.hidden = total > 0;
  }

  function receber(tipo, msg) {
    const ev = instante(msg.data);
    if (!ev) return;
    ev.tipo = tipo;
    const agora = Date.now();
    const vivo = aberto && ultimoEvento > 0 && agora - ultimoEvento > 400;
    ultimoEvento = agora;
    if (tipo === "saida") saidasHora[ev.hora] += 1;
    else entradasHora[ev.hora] += 1;
    eventos.push(ev);
    total += 1;
    vazioEl.hidden = true;
    pintarRegistro();
    pintar();
    pintarJanela();
    pintarCalendario();
    if (vivo) pulsar();
  }

  function abrirFonte(caminho, tipo, de, ate) {
    const fonte = new EventSource(urlSerie(caminho, de, ate));
    fonte.onopen = () => {
      soltar(tipo);
      if (tipo === "entrada") {
        aberto = true;
        estado("ao vivo");
        erroEl.hidden = true;
      }
    };
    fonte.onmessage = (msg) => receber(tipo, msg);
    fonte.onerror = () => {
      if (tipo !== "entrada") return;
      if (fonteEntrada !== fonte) return;
      estado(fonte.readyState === EventSource.CLOSED ? "sem ligação" : "reconectando");
      if (total === 0) {
        erroEl.hidden = false;
        erroEl.textContent = "Sem ligação. O gateway precisa estar em 127.0.0.1:8080.";
      }
    };
    return fonte;
  }

  function ligar(de, ate) {
    if (fonteEntrada) fonteEntrada.close();
    if (fonteSaida) fonteSaida.close();
    limpar();
    aberto = false;
    ultimoEvento = 0;
    estado("ligando");
    fonteEntrada = abrirFonte("/events", "entrada", de, ate);
    fonteSaida = abrirFonte("/saidas", "saida", de, ate);
  }

  formEl.addEventListener("submit", (ev) => {
    ev.preventDefault();
    const de = formEl.startDate.value;
    const ate = formEl.endDate.value;
    if (!intervaloValido(de, ate)) {
      erroEl.hidden = false;
      erroEl.textContent = "A data final é anterior à inicial. Troque as datas e aplique de novo.";
      return;
    }
    erroEl.hidden = true;
    ligar(de, ate);
  });

  document.getElementById("limpar").addEventListener("click", () => {
    limpar();
    vazioEl.hidden = false;
    erroEl.hidden = true;
  });

  document.querySelectorAll("[data-janela]").forEach((botao) => {
    botao.addEventListener("click", () => {
      modo = botao.dataset.janela;
      document.querySelectorAll("[data-janela]").forEach((outro) => {
        outro.setAttribute("aria-pressed", outro === botao ? "true" : "false");
      });
      montarJanela();
    });
  });

  document.getElementById("mes-antes").addEventListener("click", () => passoMes(-1));
  document.getElementById("mes-depois").addEventListener("click", () => passoMes(1));

  document.getElementById("ordem").addEventListener("change", (ev) => {
    sentido = ev.target.value;
    pintarRegistro();
  });

  pintar();
  pintarCalendario();
  montarJanela();
  setInterval(pintarJanela, 1000);
  ligar("", "");
}
