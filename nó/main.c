#include <RF24.h>
#include <printf.h>

#include "music/sino.h"

// PACKET
// +------+--------+------+------+--------+
// | DEST | SOURCE | FLAG | TIPO | MILLIS |
// +------+--------+------+------+--------+
// FLAG: 0 = DATA, 1 = ACK
// TIPO: SETUP 0x01, BEGIN 0x02, ENTRADA 0x03, SAIDA 0x04
// MILLIS: uint32 little-endian, relogio deste no
// ACK: o quinto byte (LSB do millis) e o ERR da API. 0 = ok, 1 = NO_CONN.

struct Packet {
  byte dest;
  byte source;
  byte flag;
  byte tipo;
  uint32_t ms;
};

static_assert(sizeof(Packet) == 8, "payload");

const byte CE_PIN = 7;
const byte CSN_PIN = 8;
RF24 radio(CE_PIN, CSN_PIN);
uint64_t address[2] = {0x3030303030LL, 0x3030303030LL};

const byte LUIZ = 25;
const byte GODOI = 30;
const byte MURILLO = 2;
const byte MY_ADDRESS = GODOI; // Set before flashing

const byte DATA = 0;
const byte ACK = 1;
const byte TIPO_SETUP = 0x01;
const byte TIPO_BEGIN = 0x02;
const byte TIPO_ENTRADA = 0x03;
const byte TIPO_SAIDA = 0x04;
const byte ERR_OK = 0;
const byte ERR_NO_CONN = 1;
const byte MEU_TIPO = TIPO_ENTRADA; // saida: TIPO_SAIDA e MY_ADDRESS = MURILLO

const int trigger = 4;
const int echo = 6; // 8 e o CSN do radio
const float LIMITE_CM = 10;

const int buzzer = 10;

// shortcut: fila de 4, subir se o no emitir mais rapido que o ACK
const byte FILA = 4;
Packet pendentes[FILA];
byte nPendentes = 0;
byte fase = 0;
bool visto = false;
bool enviandoFila = false;

bool mesmoMillis(uint32_t ack, uint32_t enviado) {
  return (ack & 0xFFFFFF00UL) == (enviado & 0xFFFFFF00UL);
}

float readDistance() {
  digitalWrite(trigger, LOW);
  delayMicroseconds(5);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigger, LOW);
  return pulseIn(echo, HIGH, 30000) / 58.0;
}

bool guardar(byte dest, byte tipo, uint32_t ms) {
  for (byte i = 0; i < nPendentes; i++) {
    if (pendentes[i].dest == dest && pendentes[i].tipo == tipo && pendentes[i].ms == ms)
      return true;
  }
  if (nPendentes >= FILA) return false;
  pendentes[nPendentes++] = {dest, MY_ADDRESS, DATA, tipo, ms};
  return true;
}

void tirar(byte i) {
  while (i + 1 < nPendentes) {
    pendentes[i] = pendentes[i + 1];
    i++;
  }
  nPendentes--;
}

bool confirmar(const Packet &ack) {
  if (ack.flag != ACK || ack.dest != MY_ADDRESS) return false;
  for (byte i = 0; i < nPendentes; i++) {
    if (ack.source != pendentes[i].dest || ack.tipo != pendentes[i].tipo) continue;
    if (!mesmoMillis(ack.ms, pendentes[i].ms)) continue;
    tirar(i);
    return true;
  }
  return false;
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
  delay(10000);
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

// Listen briefly and report whether the channel is busy.
bool channelBusy() {
  radio.flush_rx();
  radio.startListening();
  delayMicroseconds(200);
  radio.stopListening();
  return radio.testCarrier();
}

// Returns false when the channel stays busy.
bool sendIfIdle(const Packet &packet) {
  int waitUs = 5;
  for (int attempt = 0; attempt < 4; attempt++) {
    if (channelBusy()) {
      delayMicroseconds(waitUs);
      waitUs *= 5;
      Serial.println(F("new try"));
      continue;
    }
    radio.write(&packet, sizeof(packet));
    return true;
  }
  return false;
}

bool send(byte dest, byte tipo, uint32_t ms);

bool checarFila() {
  byte i = 0;
  while (i < nPendentes) {
    Packet p = pendentes[i];
    if (send(LUIZ, p.tipo, p.ms)) continue;
    if (nPendentes == 0) return false;
    i++;
  }
  return true;
}

bool send(byte dest, byte tipo, uint32_t ms) {
  if (!enviandoFila && tipo != TIPO_SETUP && tipo != TIPO_BEGIN) {
    enviandoFila = true;
    bool segue = checarFila();
    enviandoFila = false;
    if (!segue) return false;
  }

  Packet packet = {dest, MY_ADDRESS, DATA, tipo, ms};

  tocarSino(buzzer);

  radio.stopListening();
  if (!sendIfIdle(packet)) {
    Serial.println(F("Gave up resending, meio ocupado"));
    return false;
  }
  guardar(dest, tipo, ms);
  radio.startListening();
  delayMicroseconds(300);
  unsigned long started = millis();
  while (millis() - started < 1000) {
    if (!radio.available()) continue;

    Packet reply;
    radio.read(&reply, sizeof(reply));
    printPacket(&reply, sizeof(reply));
    if (reply.flag != ACK || reply.dest != MY_ADDRESS) continue;
    if (reply.source != dest || reply.tipo != tipo || !mesmoMillis(reply.ms, ms)) continue;
    printPacket(&packet, sizeof(packet));

    byte err = ((byte *)&reply)[4];
    if (err == ERR_NO_CONN) {
      fase = 0;
      visto = false;
      nPendentes = 0;
      Serial.println(F("NO_CONN"));
      return false;
    }
    if (err != ERR_OK) continue;

    confirmar(reply);
    Serial.println(F("ACK recived"));
    return true;
  }
  Serial.print(F("gave up "));
  Serial.println(ms);
  return false;
}

void receive() {
  radio.startListening();
  if (!radio.available()) return;

  Packet packet;
  radio.read(&packet, sizeof(packet));
  Serial.println(F("recived something"));
  if (packet.dest != MY_ADDRESS || packet.flag != DATA) return;

  Serial.println(F("is for me"));

  Packet ack = {packet.source, MY_ADDRESS, ACK, packet.tipo, packet.ms};
  radio.stopListening();
  delayMicroseconds(50);
  radio.write(&ack, sizeof(ack));
  Serial.print(F("ACK sent"));
}

void loop() {
  if (fase == 0) {
    if (send(LUIZ, TIPO_SETUP, millis())) fase = 1;
    return;
  }
  if (fase == 1) {
    if (send(LUIZ, TIPO_BEGIN, millis())) fase = 2;
    return;
  }

  float dist = readDistance();
  Serial.print(F("Distancia = "));
  Serial.print(dist);
  Serial.println(F(" cm"));

  bool perto = dist > 0 && dist < LIMITE_CM;
  if (perto && !visto) {
    uint32_t ms = millis();
    if (send(LUIZ, MEU_TIPO, ms)) visto = true;
  } else if (!perto) {
    visto = false;
  }

  delay(60);
}
