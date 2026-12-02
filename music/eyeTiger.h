#ifndef EYE_OF_THE_TIGER_H
#define EYE_OF_THE_TIGER_H

#include <Arduino.h>

#define NOTE_C4  262
#define NOTE_AS3 233
#define NOTE_GS3 208
#define NOTE_G3  196
#define NOTE_F3  175

void tocarEyeOfTheTiger(int pino) {
  int melodia[] = {
    NOTE_C4,
    NOTE_C4, NOTE_AS3, NOTE_C4,
    NOTE_C4, NOTE_AS3, NOTE_C4,
    NOTE_C4, NOTE_AS3, NOTE_GS3,
    NOTE_G3
  };

  int duracoes[] = {
    350,
    180, 180, 350,
    180, 180, 350,
    180, 180, 350,
    700
  };

  int pausas[] = {
    280,
    60, 60, 280,
    60, 60, 280,
    60, 60, 120,
    400
  };

  int totalNotas = sizeof(melodia) / sizeof(melodia[0]);

  for (int i = 0; i < totalNotas; i++) {
    tone(pino, melodia[i], duracoes[i]);
    delay(duracoes[i] + pausas[i]);
    noTone(pino);
  }
}

#endif
