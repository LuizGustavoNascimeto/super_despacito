#include <RF24.h>
#include <printf.h>
#include "bell.h"
#include "eyeTiger.h"

// PACKET, 30 bytes. nRF24 aceita no maximo 32.
// +------+--------+------+------+-----+-----+------------------+
// | DEST | SOURCE | FLAG | TIPO | LEN | ERR | MILLIS[LEN]      |
// +------+--------+------+------+-----+-----+------------------+
// FLAG: 0 = DATA, 1 = ACK
// TIPO: SETUP 0x01, BEGIN 0x02, ENTRADA 0x03, SAIDA 0x04
// ACK: ERR 0 = ok, 1 = NO_CONN, 2 = FALHA. Os millis voltam iguais.
// shortcut: 6 millis por quadro; o buffer guarda 10 ate o ACK
// Entrada: Murillo, endereco 2.

struct Packet {
  byte dest;
  byte source;
  byte flag;
  byte tipo;
  byte len;
  byte err;
  byte ms[24];
};

static_assert(sizeof(Packet) == 30, "payload");

const byte CE_PIN = 7;
const byte CSN_PIN = 8;
RF24 radio(CE_PIN, CSN_PIN);
uint64_t address[2] = {0x3030303030LL, 0x3030303030LL};

const byte LUIZ = 25;
const byte MURILLO = 2;
const byte MY_ADDRESS = MURILLO;
const byte MEU_TIPO = 0x03;

const byte DATA = 0;
const byte ACK = 1;
const byte TIPO_SETUP = 0x01;
const byte TIPO_BEGIN = 0x02;
const byte ERR_OK = 0;
const byte ERR_NO_CONN = 1;
const byte ERR_FALHA = 2;
const byte MAX_NO_AR = 6;
const byte BUF = 10;
const byte TENTATIVAS = 3;
const unsigned long PAUSA_ENVIO = 1000;

const int trigger = 4;
const int echo = 6; // 8 e o CSN do radio
const float LIMITE_CM = 10;
const int buzzer = 10;

uint32_t bufMs[BUF];
byte nBuf = 0;
byte fase = 0;
bool visto = false;
bool ancoraDoBuffer = false;
uint16_t pessoas = 0;
byte falhasEnvio = 0;
unsigned long marcaFalha = 0;

uint32_t lerMs(const Packet &p, byte i) {
  const byte *b = p.ms + i * 4;
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

void porMs(Packet &p, byte i, uint32_t v) {
  byte *b = p.ms + i * 4;
  b[0] = (byte)v;
  b[1] = (byte)(v >> 8);
  b[2] = (byte)(v >> 16);
  b[3] = (byte)(v >> 24);
}

float readDistance() {
  digitalWrite(trigger, LOW);
  delayMicroseconds(5);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigger, LOW);
  return pulseIn(echo, HIGH, 30000) / 58.0;
}

bool guardar(uint32_t ms) {
  for (byte i = 0; i < nBuf; i++) {
    if (bufMs[i] == ms) return true;
  }
  if (nBuf >= BUF) return false;
  bufMs[nBuf++] = ms;
  return true;
}

void tirarMs(uint32_t ms) {
  for (byte i = 0; i < nBuf; i++) {
    if (bufMs[i] != ms) continue;
    while (i + 1 < nBuf) {
      bufMs[i] = bufMs[i + 1];
      i++;
    }
    nBuf--;
    return;
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  pinMode(trigger, OUTPUT);
  pinMode(echo, INPUT);
  pinMode(buzzer, OUTPUT);
  tocarSino(buzzer);

  if (!radio.begin()) {
    Serial.println(F("Radio hardware is not responding!!"));
    while (1) {}
  }

  radio.setPALevel(RF24_PA_MAX);
  radio.setChannel(37); // Set before flashing
  radio.setPayloadSize(sizeof(Packet));
  radio.setAutoAck(false);
  radio.setCRCLength(RF24_CRC_DISABLED);
  radio.setDataRate(RF24_250KBPS);

  radio.openWritingPipe(address[0]);
  radio.openReadingPipe(0, address[1]);

  printf_begin();
  radio.printDetails();
  radio.printPrettyDetails();
  radio.stopListening();
  Serial.println(F("entrada Murillo endereco 2"));
  delay(1000);
  Serial.println(F("radio pronto"));
}

void logEnvia(const Packet &p) {
  Serial.print(F("envia tipo="));
  Serial.print(p.tipo);
  Serial.print(F(" len="));
  Serial.print(p.len);
  Serial.print(F(" ms="));
  for (byte i = 0; i < p.len && i < MAX_NO_AR; i++) {
    Serial.print(lerMs(p, i));
    Serial.print(' ');
  }
  Serial.print(F("fase="));
  Serial.print(fase);
  Serial.print(F(" buf="));
  Serial.println(nBuf);
}

void printPacket(const Packet *p, int n) {
  const byte *b = (const byte *)p;
  const char *k[] = {"DEST: ", "SRC: ", "FLAG: ", "DATA: "};

  for (int i = 0; i < n; i++) {
    if (i < 4) Serial.print(k[i]);
    Serial.print(b[i]);
    Serial.print(' ');
  }

  Serial.println();
  Serial.println();
}

bool channelBusy() {
  radio.flush_rx();
  radio.startListening();
  delayMicroseconds(200);
  radio.stopListening();
  return radio.testCarrier();
}

bool sendIfIdle(const Packet &packet) {
  int waitUs = 5;
  for (int attempt = 0; attempt < 4; attempt++) {
    if (channelBusy()) {
      delayMicroseconds(waitUs);
      waitUs *= 5;
      Serial.println(F("new try"));
      continue;
    }
    // write() volta antes do quadro sair; a 250 kbps sao ~1.2 ms
    radio.startFastWrite(&packet, sizeof(packet), false);
    return radio.txStandBy();
  }
  return false;
}

bool ackDeste(const Packet &ack, const Packet &enviado) {
  if (ack.flag != ACK || ack.dest != MY_ADDRESS) return false;
  if (ack.source != enviado.dest || ack.tipo != enviado.tipo || ack.len != enviado.len) return false;
  for (byte i = 0; i < enviado.len; i++) {
    if (lerMs(ack, i) != lerMs(enviado, i)) return false;
  }
  return true;
}

int enviar(Packet &packet) {
  logEnvia(packet);
  radio.stopListening();
  if (!sendIfIdle(packet)) {
    Serial.println(F("Gave up resending, meio ocupado"));
    return -1;
  }
  radio.startListening();
  delayMicroseconds(300);
  unsigned long started = millis();
  while (millis() - started < 3000) {
    if (!radio.available()) continue;

    Packet reply;
    radio.read(&reply, sizeof(reply));
    printPacket(&reply, 8);
    if (!ackDeste(reply, packet)) {
      Serial.println(F("ACK nao casa"));
      continue;
    }

    if (reply.err == ERR_NO_CONN) {
      fase = 0;
      Serial.println(F("NO_CONN"));
      return ERR_NO_CONN;
    }
    if (reply.err == ERR_FALHA) {
      Serial.println(F("FALHA"));
      return ERR_FALHA;
    }
    if (reply.err == ERR_OK) {
      Serial.println(F("ACK recived"));
      return ERR_OK;
    }
  }
  Serial.println(F("gave up"));
  return -1;
}

int enviarControle(byte tipo, uint32_t ms) {
  Packet packet = {};
  packet.dest = LUIZ;
  packet.source = MY_ADDRESS;
  packet.flag = DATA;
  packet.tipo = tipo;
  packet.len = 1;
  porMs(packet, 0, ms);
  return enviar(packet);
}

int enviarLote() {
  byte n = nBuf;
  if (n > MAX_NO_AR) n = MAX_NO_AR;
  Packet packet = {};
  packet.dest = LUIZ;
  packet.source = MY_ADDRESS;
  packet.flag = DATA;
  packet.tipo = MEU_TIPO;
  packet.len = n;
  for (byte i = 0; i < n; i++) porMs(packet, i, bufMs[i]);

  Serial.print(F("lote n="));
  Serial.println(n);
  int r = enviar(packet);
  if (r == ERR_OK) {
    Serial.print(F("lote ok buf="));
    Serial.println(nBuf - n);
    for (byte i = 0; i < n; i++) tirarMs(lerMs(packet, i));
  }
  return r;
}

void receive() {
  radio.startListening();
  if (!radio.available()) return;

  Packet packet;
  radio.read(&packet, sizeof(packet));
  Serial.println(F("recived something"));
  if (packet.dest != MY_ADDRESS || packet.flag != DATA) return;

  Serial.println(F("is for me"));

  Packet ack = packet;
  ack.dest = packet.source;
  ack.source = MY_ADDRESS;
  ack.flag = ACK;
  ack.err = ERR_OK;
  radio.stopListening();
  delayMicroseconds(50);
  radio.write(&ack, sizeof(ack));
  Serial.print(F("ACK sent"));
}

void registrarEnvio(int r) {
  if (r == ERR_OK || r == ERR_NO_CONN) {
    falhasEnvio = 0;
    return;
  }
  falhasEnvio++;
  if (falhasEnvio >= TENTATIVAS) {
    falhasEnvio = TENTATIVAS;
    marcaFalha = millis();
    Serial.println(F("pausa 5s"));
  }
}

bool horaDeEnviar() {
  if (falhasEnvio < TENTATIVAS) return true;
  return millis() - marcaFalha >= PAUSA_ENVIO;
}

void lerSensor() {
  float dist = readDistance();
  Serial.print(F("Distancia = "));
  Serial.print(dist);
  Serial.println(F(" cm"));

  bool perto = dist > 0 && dist < LIMITE_CM;
  if (perto && !visto) {
    uint32_t ms = millis();
    if (guardar(ms)) {
      visto = true;
      pessoas++;
      Serial.print(F("pessoa "));
      Serial.print(pessoas);
      Serial.print(F(" ms="));
      Serial.print(ms);
      Serial.print(F(" buf="));
      Serial.println(nBuf);
      if (pessoas % 10 == 0) {
        Serial.println(F("eye of the tiger"));
        tocarEyeOfTheTiger(buzzer);
      } else {
        tocarSino(buzzer);
      }
    } else {
      Serial.println(F("buffer cheio"));
    }
  } else if (!perto) {
    visto = false;
  }
}

void loop() {
  lerSensor();

  if (!horaDeEnviar()) {
    delay(60);
    return;
  }

  if (fase == 0) {
    Serial.println(F("fase 0 SETUP"));
    int r = enviarControle(TIPO_SETUP, millis());
    registrarEnvio(r);
    if (r == ERR_OK) {
      fase = 1;
      Serial.println(F("fase 1"));
    }
    delay(60);
    return;
  }
  if (fase == 1) {
    uint32_t ms = millis();
    ancoraDoBuffer = false;
    if (nBuf > 0) {
      ms = bufMs[0];
      ancoraDoBuffer = true;
      Serial.println(F("BEGIN na ancora do buffer"));
    }
    Serial.print(F("fase 1 BEGIN ms="));
    Serial.println(ms);
    int r = enviarControle(TIPO_BEGIN, ms);
    registrarEnvio(r);
    if (r == ERR_OK) {
      fase = 2;
      Serial.println(F("fase 2"));
    }
    delay(60);
    return;
  }

  if (ancoraDoBuffer && nBuf == 0) {
    fase = 1;
    ancoraDoBuffer = false;
    Serial.println(F("buffer velho vazio, BEGIN de novo"));
    delay(60);
    return;
  }
  if (nBuf) {
    registrarEnvio(enviarLote());
  }

  delay(100);
}
