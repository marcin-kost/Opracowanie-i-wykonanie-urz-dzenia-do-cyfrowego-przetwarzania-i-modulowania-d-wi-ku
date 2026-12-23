#ifndef EQ_H
#define EQ_H

// Korektor 3-pasmowy: 0 = bass, 1 = middle, 2 = treble

void EQ_Init(void);
void EQ_SetGain(int band, float gain_db);   // zakres -12 ... +12 dB
float EQ_Process(float x);                  // jedna probka, wartosci -1 ... 1

#endif
