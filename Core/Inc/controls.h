#ifndef CONTROLS_H
#define CONTROLS_H

#include <stdint.h>

#define ENCODER_COUNT     3
#define FOOTSWITCH_COUNT  4

void Controls_Init(void);
void Controls_Task(void);   // wolac jak najczesciej, bez HAL_Delay()

// Liczba krokow enkodera od ostatniego wywolania (potem zeruje). index 0..2
int Controls_GetEncoderDelta(int index);

// Zwracaja 1 tylko raz na jedno wcisniecie
int Controls_WasEncoderPressed(int index);      // 0..2
int Controls_WasFootswitchPressed(int index);   // 0..3

#endif
