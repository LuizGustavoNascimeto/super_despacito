#include <RF24.h>

// PACKET
// +------+--------+------+------+--------+
// | DEST | SOURCE | FLAG | TIPO | MILLIS |
// +------+--------+------+------+--------+
// FLAG: 0 = DATA, 1 = ACK
// TIPO: SETUP 0x01, BEGIN 0x02, ENTRADA 0x03, SAIDA 0x04
// MILLIS: uint32 little-endian, relogio do no
// ACK: o quinto byte (LSB do millis) e ERR. 0 = ok, 1 = NO_CONN.
// Serial pro Go: 0xAA, tipo, source do pacote, ms do pacote.
// O Go responde um byte: 0 ok, 1 NO_CONN. O ACK sai depois dessa resposta.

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
const byte MY_ADDRESS = LUIZ; // Set before flashing

const byte DATA = 0;
const byte ACK = 1;
const byte ERR_OK = 0;
const byte ERR_NO_CONN = 1;
const byte MARCA_FRAME = 0xAA;
const byte TIPO_SETUP = 0x01;
const byte TIPO_BEGIN = 0x02;
const byte TIPO_ENTRADA = 0x03;
const byte TIPO_SAIDA = 0x04;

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
}

bool tipoValido(byte tipo) {
  return tipo == TIPO_SETUP || tipo == TIPO_BEGIN || tipo == TIPO_ENTRADA || tipo == TIPO_SAIDA;
}

void quadro(byte tipo, byte fonte, uint32_t ms, byte out[7]) {
  out[0] = MARCA_FRAME;
  out[1] = tipo;
  out[2] = fonte;
  out[3] = (byte)ms;
  out[4] = (byte)(ms >> 8);
  out[5] = (byte)(ms >> 16);
  out[6] = (byte)(ms >> 24);
}

void escreverQuadro(byte tipo, byte fonte, uint32_t ms) {
  byte out[7];
  quadro(tipo, fonte, ms, out);
  Serial.write(out, sizeof(out));
}

void checarQuadro() {
  byte out[7];
  quadro(TIPO_ENTRADA, 0x1E, 0xA1B2C3D4UL, out);
  if (out[0] != MARCA_FRAME || out[1] != TIPO_ENTRADA || out[2] != 0x1E ||
      out[3] != 0xD4 || out[4] != 0xC3 || out[5] != 0xB2 || out[6] != 0xA1) {
    while (1) {}
  }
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
      // Serial.println(F("new try")); 
      continue;
    }
    radio.write(&packet, sizeof(packet));
    // Serial.println(F("send")); 
    return true;
  }
  return false;
}

void send(byte dest, byte tipo, uint32_t ms) {
  Packet packet = {dest, MY_ADDRESS, DATA, tipo, ms};

  radio.stopListening();
  if (!sendIfIdle(packet)) {
    // Serial.println(F("Gave up resending, meio ocupado")); 
    return;
  }
  radio.startListening();
  delayMicroseconds(300);
  unsigned long started = millis();
  while (millis() - started < 4000) {
    if (!radio.available()) continue;

    Packet reply;
    radio.read(&reply, sizeof(reply));
    // Serial.println(F("recebi algo")); 

    if (reply.dest != MY_ADDRESS) continue;
    // Serial.println(F("is for me")); 

    if (reply.flag == ACK && reply.source == dest && reply.tipo == tipo && reply.ms == ms) {
      // Serial.println(F("ACK recived"));
      return;
    }
  }
  // Serial.println(F("DESISTI DO ACK")); 
}

byte lerVeredito() {
  unsigned long started = millis();
  while (millis() - started < 800) {
    if (!Serial.available()) continue;
    byte err = Serial.read();
    if (err == ERR_OK) return ERR_OK;
    return ERR_NO_CONN;
  }
  return ERR_NO_CONN;
}

void receive() {
  if (!radio.available()) return;

  Packet packet;
  radio.read(&packet, sizeof(packet));
  if (packet.dest != MY_ADDRESS || packet.flag != DATA) return;
  if (!tipoValido(packet.tipo)) return;

  // millis do no, nao o millis() daqui: o no segurou o quadro no buffer
  escreverQuadro(packet.tipo, packet.source, packet.ms);
  Serial.flush();
  byte err = lerVeredito();

  Packet ack = {packet.source, MY_ADDRESS, ACK, packet.tipo, packet.ms};
  ((byte *)&ack)[4] = err;
  radio.stopListening();
  delayMicroseconds(50);
  radio.write(&ack, sizeof(ack));
  radio.startListening();
}

void loop() {
  //send(GODOI, TIPO_ENTRADA, millis());
  receive();

  //delay(1000);
}

