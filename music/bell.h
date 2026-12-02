#ifndef SINO_H
#define SINO_H

#include <Arduino.h>

void tocarSino(int pino) {
  tone(pino, 1319, 90);
  delay(95);
  tone(pino, 1047, 140);
  delay(145);
  tone(pino, 784, 180);
  delay(190);
  tone(pino, 523, 260);
  delay(270);
  noTone(pino);
}

#endif
