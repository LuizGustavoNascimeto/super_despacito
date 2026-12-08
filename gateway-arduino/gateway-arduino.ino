#include <RF24.h>

// PACKET, 30 bytes. nRF24 aceita no maximo 32.
// +------+--------+------+------+-----+-----+------------------+
// | DEST | SOURCE | FLAG | TIPO | LEN | ERR | MILLIS[LEN]      |
// +------+--------+------+------+-----+-----+------------------+
// FLAG: 0 = DATA, 1 = ACK
// TIPO: SETUP 0x01, BEGIN 0x02, ENTRADA 0x03, SAIDA 0x04
// LEN: 1 no SETUP e no BEGIN. 1 a 6 nos eventos.
// MILLIS: uint32 little-endian, relogio do no. ERR no DATA e 0.
// ACK: ERR 0 = ok, 1 = NO_CONN, 2 = FALHA. Os millis voltam iguais.
// Serial pro Go: 0xAA, tipo, source, len, millis[len]. O Go responde um byte.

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
const byte MY_ADDRESS = LUIZ; // Set before flashing

const byte DATA = 0;
const byte ACK = 1;
const byte ERR_OK = 0;
const byte ERR_NO_CONN = 1;
const byte ERR_FALHA = 2;
const byte MARCA_FRAME = 0xAA;
const byte TIPO_SETUP = 0x01;
const byte TIPO_BEGIN = 0x02;
const byte TIPO_ENTRADA = 0x03;
const byte TIPO_SAIDA = 0x04;
const byte MAX_NO_AR = 6;

void setup() {
  checarQuadro();
  Serial.begin(9600);
  while (!Serial) {}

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
  radio.startListening();
  delay(5000);
}

bool tipoValido(byte tipo) {
  return tipo == TIPO_SETUP || tipo == TIPO_BEGIN || tipo == TIPO_ENTRADA || tipo == TIPO_SAIDA;
}

bool quadroAceito(const Packet &packet) {
  if (packet.dest != MY_ADDRESS || packet.flag != DATA) return false;
  if (!tipoValido(packet.tipo)) return false;
  if (packet.len < 1 || packet.len > MAX_NO_AR) return false;
  if ((packet.tipo == TIPO_SETUP || packet.tipo == TIPO_BEGIN) && packet.len != 1) return false;
  return true;
}

void escreverQuadro(const Packet &packet) {
  Serial.write(MARCA_FRAME);
  Serial.write(packet.tipo);
  Serial.write(packet.source);
  Serial.write(packet.len);
  Serial.write(packet.ms, packet.len * 4);
}

void checarQuadro() {
  Packet packet = {};
  packet.tipo = TIPO_ENTRADA;
  packet.source = 0x1E;
  packet.len = 1;
  packet.ms[0] = 0xD4;
  packet.ms[1] = 0xC3;
  packet.ms[2] = 0xB2;
  packet.ms[3] = 0xA1;
  byte out[8];
  out[0] = MARCA_FRAME;
  out[1] = packet.tipo;
  out[2] = packet.source;
  out[3] = packet.len;
  for (byte i = 0; i < 4; i++) out[4 + i] = packet.ms[i];
  if (out[0] != MARCA_FRAME || out[1] != TIPO_ENTRADA || out[2] != 0x1E || out[3] != 1 ||
      out[4] != 0xD4 || out[5] != 0xC3 || out[6] != 0xB2 || out[7] != 0xA1) {
    while (1) {}
  }
}

uint32_t lerMs(const Packet &p, byte i) {
  const byte *b = p.ms + i * 4;
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

void imprimirPacote(const Packet &p) {
  Serial.print(F("rx dest="));
  Serial.print(p.dest);
  Serial.print(F(" src="));
  Serial.print(p.source);
  Serial.print(F(" flag="));
  Serial.print(p.flag);
  Serial.print(F(" tipo="));
  Serial.print(p.tipo);
  Serial.print(F(" len="));
  Serial.print(p.len);
  Serial.print(F(" err="));
  Serial.print(p.err);
  Serial.print(F(" ms="));
  byte n = p.len;
  if (n > MAX_NO_AR) n = MAX_NO_AR;
  for (byte i = 0; i < n; i++) {
    Serial.print(lerMs(p, i));
    Serial.print(' ');
  }
  Serial.println();
}

byte lerVeredito() {
  unsigned long started = millis();
  while (millis() - started < 800) {
    if (!Serial.available()) continue;
    byte err = Serial.read();
    if (err == ERR_OK || err == ERR_NO_CONN || err == ERR_FALHA) return err;
    return ERR_FALHA;
  }
  return ERR_FALHA;
}

void receive() {
  if (!radio.available()) return;

  Packet packet;
  radio.read(&packet, sizeof(packet));
  imprimirPacote(packet);
  if (!quadroAceito(packet)) {
    Serial.println(F("ignorado"));
    return;
  }

  escreverQuadro(packet);
  Serial.flush();
  byte err = lerVeredito();
  Serial.print(F("veredito="));
  Serial.println(err);

  Packet ack = packet;
  ack.dest = packet.source;
  ack.source = MY_ADDRESS;
  ack.flag = ACK;
  ack.err = err;
  radio.stopListening();
  // write() volta antes do quadro sair; a 250 kbps sao ~1.2 ms
  radio.startFastWrite(&ack, sizeof(ack), false);
  radio.txStandBy();
  radio.startListening();
}

void loop() {
  receive();
}
