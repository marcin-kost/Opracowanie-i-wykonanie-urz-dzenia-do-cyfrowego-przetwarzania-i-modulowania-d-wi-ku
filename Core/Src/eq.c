#include "eq.h"
#include "main.h"
#include <math.h>
#include <string.h>
#include "biquad.h"

#define FS  48000.0f
#define PI  3.14159265f

#define BASS_FREQ    100.0f
#define MIDDLE_FREQ  500.0f
#define TREBLE_FREQ  1800.0f

static Biquad filters[3];

static void SetCoeffs(int band, float b0, float b1, float b2, float a0,
		float a1, float a2) {
	Biquad_SetCoeffs(&filters[band], b0, b1, b2, a0, a1, a2);
}

//wyznaczenie współczynników peaking EQ
static void SetPeak(int band, float freq, float q, float gain_db) {
	float A = powf(10.0f, gain_db / 40.0f);
	float w = 2.0f * PI * freq / FS;
	float alpha = sinf(w) / (2.0f * q);
	float c = cosf(w);

	SetCoeffs(band, 1.0f + alpha * A, -2.0f * c, 1.0f - alpha * A,
			1.0f + alpha / A, -2.0f * c, 1.0f - alpha / A);
}
//wyznaczenie współczynników...
static void SetShelf(int band, float freq, float gain_db, int high) {
	float A = powf(10.0f, gain_db / 40.0f);
	float w = 2.0f * PI * freq / FS;
	float c = cosf(w);
	float alpha = sinf(w) / 2.0f * sqrtf(2.0f);
	float k = 2.0f * sqrtf(A) * alpha;

	float b0, b1, b2, a0, a1, a2;
	//lowshelf
	if (high == 0) {
		b0 = A * ((A + 1) - (A - 1) * c + k);
		b1 = 2 * A * ((A - 1) - (A + 1) * c);
		b2 = A * ((A + 1) - (A - 1) * c - k);
		a0 = (A + 1) + (A - 1) * c + k;
		a1 = -2 * ((A - 1) + (A + 1) * c);
		a2 = (A + 1) + (A - 1) * c - k;
	}
	//highshelf
	else {
		b0 = A * ((A + 1) + (A - 1) * c + k);
		b1 = -2 * A * ((A - 1) + (A + 1) * c);
		b2 = A * ((A + 1) + (A - 1) * c - k);
		a0 = (A + 1) - (A - 1) * c + k;
		a1 = 2 * ((A - 1) - (A + 1) * c);
		a2 = (A + 1) - (A - 1) * c - k;
	}

	SetCoeffs(band, b0, b1, b2, a0, a1, a2);
}

void EQ_SetGain(int band, float gain_db) {
	if (gain_db > 12.0f)
		gain_db = 12.0f;
	if (gain_db < -12.0f)
		gain_db = -12.0f;

	if (band == 0)
		SetShelf(0, BASS_FREQ, gain_db, 0);
	else if (band == 1)
		SetPeak(1, MIDDLE_FREQ, 0.8f, gain_db);
	else if (band == 2)
		SetShelf(2, TREBLE_FREQ, gain_db, 1);
}

void EQ_Init(void) {
	memset(filters, 0, sizeof(filters));

	EQ_SetGain(0, 0.0f);
	EQ_SetGain(1, 0.0f);
	EQ_SetGain(2, 0.0f);
}

float EQ_Process(float x) {
	for (int i = 0; i < 3; i++) {
		x = Biquad_Process(&filters[i], x);
	}

	return x;
}
