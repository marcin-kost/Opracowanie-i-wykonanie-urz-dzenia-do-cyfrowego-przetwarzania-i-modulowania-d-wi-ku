/*
 * biquad.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Marcin
 */
#include "biquad.h"
#include "main.h"

void Biquad_SetCoeffs(Biquad *f, float b0, float b1, float b2, float a0,
		float a1, float a2) {
	float nb0 = b0 / a0;
	float nb1 = b1 / a0;
	float nb2 = b2 / a0;
	float na1 = a1 / a0;
	float na2 = a2 / a0;

	//zapisanie, aktualizacja i przywrócenie rejestru maskowania przerwań, na wypadek przerwania DMA
	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	f->b0 = nb0;
	f->b1 = nb1;
	f->b2 = nb2;
	f->a1 = na1;
	f->a2 = na2;

	__set_PRIMASK(primask);
}

float Biquad_Process(Biquad *f, float x) {
	float y = f->b0 * x + f->b1 * f->x1 + f->b2 * f->x2 - f->a1 * f->y1
			- f->a2 * f->y2;

	f->x2 = f->x1;
	f->x1 = x;
	f->y2 = f->y1;
	f->y1 = y;

	return y;
}

void Biquad_Reset(Biquad *f) {
	f->x1 = 0.0f;
	f->x2 = 0.0f;
	f->y1 = 0.0f;
	f->y2 = 0.0f;
}

