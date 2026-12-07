#include <RF24.h>
#include <printf.h>

// PACKET, 30 bytes. nRF24 aceita no maximo 32.
// +------+--------+------+------+-----+-----+------------------+
// | DEST | SOURCE | FLAG | TIPO | LEN | ERR | MILLIS[LEN]      |
// +------+--------+------+------+-----+-----+------------------+
// FLAG: 0 = DATA, 1 = ACK
// TIPO: SETUP 0x01, BEGIN 0x02, ENTRADA 0x03, SAIDA 0x04
// ACK: ERR 0 = ok, 1 = NO_CONN, 2 = FALHA. Os millis voltam iguais.
// shortcut: 6 millis por quadro; o buffer guarda 10 ate o ACK
// Saida: Godoi, endereco 30.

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
const byte GODOI = 30;
const byte MY_ADDRESS = GODOI;
const byte MEU_TIPO = 0x04;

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
const unsigned long PAUSA_ENVIO = 5000;

const int trigger = 4;
const int echo = 6; // 8 e o CSN do radio
const float LIMITE_CM = 10;

uint32_t bufMs[BUF];
byte nBuf = 0;
byte fase = 0;
bool visto = false;
bool ancoraDoBuffer = false;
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
  Serial.println(F("setup serial 115200"));
  while (!Serial) {}
  Serial.println(F("setup serial pronta"));
  pinMode(trigger, OUTPUT);
  pinMode(echo, INPUT);
  Serial.println(F("setup pins D4 trig D6 echo D7 CE D8 CSN"));

  Serial.println(F("setup radio begin"));
  if (!radio.begin()) {
    Serial.println(F("Radio hardware is not responding!!"));
    while (1) {}
  }
  Serial.println(F("setup radio ok"));

  radio.setPALevel(RF24_PA_MAX);
  radio.setChannel(37); // Set before flashing
  radio.setPayloadSize(sizeof(Packet));
  radio.setAutoAck(false);
  radio.setCRCLength(RF24_CRC_DISABLED);
  radio.setDataRate(RF24_250KBPS);

  radio.openWritingPipe(address[0]);
  radio.openReadingPipe(0, address[1]);
  Serial.println(F("setup pipes ch 37 Godoi 30"));

  printf_begin();
  radio.printDetails();
  radio.printPrettyDetails();
  radio.stopListening();
  Serial.println(F("setup pausa 10s"));
  delay(1000);
  Serial.println(F("setup fim, entra fase 0"));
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
    Serial.println(F("tx"));
    radio.write(&packet, sizeof(packet));
    return true;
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
  Serial.print(F("envia tipo="));
  Serial.print(packet.tipo);
  Serial.print(F(" dest="));
  Serial.print(packet.dest);
  Serial.print(F(" len="));
  Serial.print(packet.len);
  Serial.print(F(" fase="));
  Serial.println(fase);
  radio.stopListening();
  if (!sendIfIdle(packet)) {
    Serial.println(F("Gave up resending, meio ocupado"));
    return -1;
  }
  radio.startListening();
  delayMicroseconds(300);
  unsigned long started = millis();
  while (millis() - started < 1500) {
    if (!radio.available()) continue;

    Packet reply;
    radio.read(&reply, sizeof(reply));
    printPacket(&reply, 8);
    if (!ackDeste(reply, packet)) continue;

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

  int r = enviar(packet);
  if (r == ERR_OK) {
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
  //Serial.print(F("Distancia = "));
  //Serial.print(dist);
  //Serial.println(F(" cm"));

  bool perto = dist > 0 && dist < LIMITE_CM;
  if (perto && !visto) {
    if (guardar(millis())) visto = true;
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
    Serial.print(F("SETUP r="));
    Serial.println(r);
    registrarEnvio(r);
    if (r == ERR_OK) {
      fase = 1;
      Serial.println(F("fase 1"));
    }
    delay(60);
    return;
  }
  if (fase == 1) {
    Serial.println(F("fase 1 BEGIN"));
    uint32_t ms = millis();
    ancoraDoBuffer = false;
    if (nBuf > 0) {
      ms = bufMs[0];
      ancoraDoBuffer = true;
    }
    int r = enviarControle(TIPO_BEGIN, ms);
    registrarEnvio(r);
    if (r == ERR_OK) fase = 2;
    delay(60);
    return;
  }

  if (ancoraDoBuffer && nBuf == 0) {
    fase = 1;
    ancoraDoBuffer = false;
    delay(60);
    return;
  }
  if (nBuf) registrarEnvio(enviarLote());

  delay(100);
}
