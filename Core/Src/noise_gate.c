/*
 * noise_gate.c
 *
 *  Created on: Dec 4, 2026
 *      Author: Marcin
 */
#include "noise_gate.h"
#include <math.h>

#define GATE_OPEN   (3000.0f / 8388608.0f)   // otwiera sie powyzej
#define GATE_CLOSE  (1500.0f / 8388608.0f)   // zamyka sie ponizej
#define GATE_HOLD   4800

static float gate_env = 0.0f;
static float gate_gain = 0.0f;
static int gate_hold = 0;
static int gate_is_open = 0;

float Gate(float x) {
	float a = fabsf(x);

	// detektor obwiedni
	if (a > gate_env)
		gate_env = 0.99f * gate_env + 0.01f * a;
	else
		gate_env = 0.9995f * gate_env + 0.0005f * a;

	// histereza i podtrzymanie
	if (gate_env > GATE_OPEN) {
		gate_is_open = 1;
		gate_hold = GATE_HOLD;
	} else if (gate_env < GATE_CLOSE) {
		if (gate_hold > 0)
			gate_hold--;
		else
			gate_is_open = 0;
	}

	// wygładzanie wzmocnienia
	if (gate_is_open)
		gate_gain = 0.99f * gate_gain + 0.01f;
	else
		gate_gain = 0.9998f * gate_gain;

	return x * gate_gain;
}
