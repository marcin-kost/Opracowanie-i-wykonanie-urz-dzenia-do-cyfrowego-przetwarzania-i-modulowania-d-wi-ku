/*
 * reverb.c
 *
 *  Created on: Dec 8, 2026
 *      Author: Marcin
 */
#include "reverb.h"
#include <math.h>
#include <string.h>

#define FS 48000.0f
#define ALLPASS_GAIN 0.7f

static const int comb_length[4] = { 1427, 1783, 1973, 2099 };

static const int allpass_length[2] = { 241, 83 };

static float comb_buffer[4][2099];
static float allpass_buffer[2][241];

static int comb_index[4];
static int allpass_index[2];

static float comb_gain[4];
static float mix = 0.3f;

//obliczenie wzmocnien
void Reverb_SetDecay(float decay_ms) {

	if (decay_ms < 100.0f)
		decay_ms = 100.0f;

	if (decay_ms > 1800.0f)
		decay_ms = 1800.0f;

	for (int i = 0; i < 4; i++) {
		comb_gain[i] = powf(10.0f,
				-3.0f * comb_length[i] / (FS * decay_ms / 1000.0f));
	}
}

void Reverb_SetMix(float value) {

	if (value < 0.0f)
		value = 0.0f;

	if (value > 1.0f)
		value = 1.0f;

	mix = value;
}

void Reverb_Init(void) {

	memset(comb_buffer, 0, sizeof(comb_buffer));
	memset(allpass_buffer, 0, sizeof(allpass_buffer));

	memset(comb_index, 0, sizeof(comb_index));
	memset(allpass_index, 0, sizeof(allpass_index));

	Reverb_SetDecay(900.0f);
	Reverb_SetMix(0.3f);
}

float Reverb_Process(float x) {

	float wet = 0.0f;

	// Filtry grzebieniowe
	for (int i = 0; i < 4; i++) {

		float delayed = comb_buffer[i][comb_index[i]];

		comb_buffer[i][comb_index[i]] = x + comb_gain[i] * delayed;

		wet += delayed;

		comb_index[i]++;

		if (comb_index[i] >= comb_length[i])
			comb_index[i] = 0;
	}

	// Filtry wszechprzepustowe
	for (int i = 0; i < 2; i++) {

		float delayed = allpass_buffer[i][allpass_index[i]];

		float v = wet + ALLPASS_GAIN * delayed;

		allpass_buffer[i][allpass_index[i]] = v;

		wet = delayed - ALLPASS_GAIN * v;

		allpass_index[i]++;

		if (allpass_index[i] >= allpass_length[i])
			allpass_index[i] = 0;
	}

	//mix
	return (1.0f - mix) * x + mix * wet;
}

