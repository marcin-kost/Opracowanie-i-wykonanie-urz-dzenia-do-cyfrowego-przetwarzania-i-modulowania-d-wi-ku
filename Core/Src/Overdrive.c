/*
 * Overdrive.c
 *
 *  Created on: Nov 13, 2026
 *      Author: Marcin
 */

#include "overdrive.h"
#include "math.h"
#include "biquad.h"
#define FS 48000.0f
#define PI 3.14159265f
#define FILTER_Q 0.70710678f

static volatile float input_gain = 1.0f;
static volatile float drive = 5.0f;
static volatile float level = 0.5f;

static Biquad hpf;
static Biquad lpf;

static void SetFilter(Biquad *f, float freq, int high) {
	float w = 2.0f * PI * freq / FS;
	float c = cosf(w);
	float alpha = sinf(w) / (2.0f * FILTER_Q);

	float b0, b1, b2;
	float a0 = 1.0f + alpha;
	float a1 = -2.0f * c;
	float a2 = 1.0f - alpha;

	if (high) {
		// HPF
		b0 = (1.0f + c) / 2.0f;
		b1 = -(1.0f + c);
		b2 = b0;
	} else {
		// LPF
		b0 = (1.0f - c) / 2.0f;
		b1 = 1.0f - c;
		b2 = b0;
	}

	Biquad_SetCoeffs(f, b0, b1, b2, a0, a1, a2);
}

void Overdrive_Init(void) {
	SetFilter(&hpf, 250.0f, 1);
	SetFilter(&lpf, 6000.0f, 0);
}

void Overdrive_SetInputGain(float value) {
	if (value < 0.1f)
		value = 0.1f;
	if (value > 10.0f)
		value = 10.0f;

	input_gain = value;
}

void Overdrive_SetGain(float value) {
	if (value < 1.0f)
		value = 1.0f;
	if (value > 100.0f)
		value = 100.0f;

	drive = value;
}

void Overdrive_SetLevel(float value) {
	if (value < 0.0f)
		value = 0.0f;
	if (value > 1.0f)
		value = 1.0f;

	level = value;
}

float Overdrive_Process(float x) {
	float y = Biquad_Process(&hpf, x);
	y *= input_gain * drive;

	float sign = (y < 0.0f) ? -1.0f : 1.0f;
	float a = fabsf(y);

	//soft clipping
	if (a <= 1.0f / 3.0f)
		y = 2.0f * a; //część liniowa
	else if (a <= 2.0f / 3.0f)
		y = (3.0f - (2.0f - 3.0f * a) * (2.0f - 3.0f * a)) / 3.0f; //część nieliniowa
	else
		y = 1.0f; //nasycenie

	y *= sign;

	y = Biquad_Process(&lpf, y);

	return y * level;
}
