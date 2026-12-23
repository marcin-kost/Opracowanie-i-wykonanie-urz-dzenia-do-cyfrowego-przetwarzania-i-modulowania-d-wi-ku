/*
 * distortion.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Marcin
 */

/*
 * Distortion.c
 *
 *  Created on: Nov 13, 2026
 *      Author: Marcin
 */

#include "distortion.h"
#include "math.h"
#include "biquad.h"
#define FS 48000.0f
#define PI 3.14159265f
#define FILTER_Q 0.70710678f
#define OS_FACTOR 8
#define OS_FS (FS * OS_FACTOR)
volatile float distortion_peak = 0.0f;
static volatile float input_gain = 1.0f;
static volatile float drive = 5.0f;
static volatile float level = 0.5f;

static Biquad hpf;
static Biquad lpf;
static float previous_sample = 0.0f;

static Biquad os_lpf1;
static Biquad os_lpf2;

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

void Distortion_SetInputGain(float value) {
	if (value < 0.1f)
		value = 0.1f;
	if (value > 10.0f)
		value = 10.0f;

	input_gain = value;
}

void Distortion_SetGain(float value) {
	if (value < 1.0f)
		value = 1.0f;
	if (value > 100.0f)
		value = 100.0f;

	drive = value;
}

void Distortion_SetLevel(float value) {
	if (value < 0.0f)
		value = 0.0f;
	if (value > 1.0f)
		value = 1.0f;

	level = value;
}
void Distortion_SetTone(float value) {
	if (value < 0.0f)
		value = 0.0f;
	if (value > 100.0f)
		value = 100.0f;

	float freq = 2000.0f + 6000.0f * value / 100.0f;

	SetFilter(&lpf, freq, 0);
}
static void SetOversamplingFilter(Biquad *f, float freq, float Q) {
	float w = 2.0f * PI * freq / OS_FS;
	float c = cosf(w);
	float alpha = sinf(w) / (2.0f * Q);

	float b0 = (1.0f - c) / 2.0f;
	float b1 = 1.0f - c;
	float b2 = b0;

	float a0 = 1.0f + alpha;
	float a1 = -2.0f * c;
	float a2 = 1.0f - alpha;

	Biquad_SetCoeffs(f, b0, b1, b2, a0, a1, a2);
}
void Distortion_Init(void) {
	SetFilter(&hpf, 100.0f, 1);
	Distortion_SetTone(50.0f);

	SetOversamplingFilter(&os_lpf1, 12000.0f, 0.5411961f);
	SetOversamplingFilter(&os_lpf2, 12000.0f, 1.3065630f);

	Biquad_Reset(&os_lpf1);
	Biquad_Reset(&os_lpf2);

	previous_sample = 0.0f;
}

float Distortion_Process(float x) {
	x = Biquad_Process(&hpf, x);

	float gain = input_gain * drive;
	float step = (x - previous_sample) / OS_FACTOR;

	float y = 0.0f;
	//na każdą oryginalną próbkę jest 7 dodatkowych, ale przekazywana dalej jest tylko ostatnia
	for (int i = 1; i <= OS_FACTOR; i++) {
		// interpolacja
		float s = previous_sample + step * i;

		//wzmocnienie
		s *= gain;

		s = copysignf(1.0f - expf(-fabsf(s)), s);

		//filtracja antyaliasingowa
		s = Biquad_Process(&os_lpf1, s);
		s = Biquad_Process(&os_lpf2, s);

		y = s;
	}

	previous_sample = x;

	y = Biquad_Process(&lpf, y);

	return y * level;
}
