#include "tuner.h"
#include "main.h"
#include <math.h>
#include <stdio.h>
#include "biquad.h"

#define AUDIO_FS       48000
#define DECIMATION     4
#define TUNER_FS       (AUDIO_FS / DECIMATION)
#define BUFFER_SIZE    1024
#define MIN_FREQ       60
#define MAX_FREQ       1500
#define MIN_TAU        (TUNER_FS / MAX_FREQ)
#define MAX_TAU        (TUNER_FS / MIN_FREQ)
#define WINDOW_SIZE    (BUFFER_SIZE - MAX_TAU - 1)
#define MIN_LEVEL      (3000.0f / 8388608.0f)
#define YIN_THRESHOLD  0.1f

static volatile bool enabled;
static volatile bool buffer_ready;
static unsigned int sample_index;
static unsigned int decimation_count;
static float samples[BUFFER_SIZE];
static float difference[MAX_TAU + 2];
static float cmndf[MAX_TAU + 2];
static TunerResult result;
static int reference_hz;
static Biquad lpf[2];

static void UpdateNote(float frequency) {
	static const char names[12][3] = { "C", "C#", "D", "D#", "E", "F", "F#",
			"G", "G#", "A", "A#", "B" };
	//obliczenie częstotliwości nuty
	float p = 69.0f + 12.0f * log2f(frequency / reference_hz);
	//zaokrąglenie p do MIDI
	int P = (int) roundf(p);
	snprintf(result.note, sizeof(result.note), "%s%d", names[P % 12],
			P / 12 - 1);
	result.frequency = frequency;
	result.cents = 100.0f * (p - P);
	result.valid = true;
}

void Tuner_SetReference(int hz) {
	if (hz < 420)
		hz = 420;
	if (hz > 460)
		hz = 460;
	reference_hz = hz;
	if (result.valid)
		UpdateNote(result.frequency);
}

int Tuner_GetReference(void) {
	return reference_hz;
}

void Tuner_Init(void) {
	reference_hz = 440;
	Biquad_SetCoeffs(&lpf[0], 0.0137493702f, 2.0f * 0.0137493702f,
			0.0137493702f, 1.0f, -1.5590543011f, 0.6140517819f);
	Biquad_SetCoeffs(&lpf[1], 0.0155017084f, 2.0f * 0.0155017084f,
			0.0155017084f, 1.0f, -1.7577536095f, 0.8197604429f);
	Tuner_SetEnabled(false);
}
//reset stroika i przerwanie obliczen po wylaczeniu
void Tuner_SetEnabled(bool state) {
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	buffer_ready = false;
	sample_index = 0;
	decimation_count = 0;
	Biquad_Reset(&lpf[0]);
	Biquad_Reset(&lpf[1]);
	enabled = state;
	__DMB();
	__set_PRIMASK(primask);
	result = (TunerResult ) { 0.0f, 0.0f, "--", false };
}

bool Tuner_IsEnabled(void) {
	return enabled;
}

void Tuner_AddSample(float sample) {
	if (!enabled)
		return;

	sample = Biquad_Process(&lpf[0], sample);
	sample = Biquad_Process(&lpf[1], sample);

	decimation_count++;
	if (decimation_count < DECIMATION)
		return;
	decimation_count = 0;

	if (buffer_ready)
		return;
	samples[sample_index++] = sample;
	if (sample_index == BUFFER_SIZE) {
		__DMB();
		buffer_ready = true;
	}
}

static void Tuner_Process(void) {
	result = (TunerResult ) { 0.0f, 0.0f, "--", false };

	// Sprawdzenie obecności sygnału
	int i;
	for (i = 0; i < BUFFER_SIZE; i++) {
		if (fabsf(samples[i]) > MIN_LEVEL)
			break;
	}
	if (i == BUFFER_SIZE)
		return;

	// Funkcja różnicowa i normalizacja CMNDF
	cmndf[0] = 1.0f;
	float sum = 0.0f;
	for (int tau = 1; tau <= MAX_TAU + 1; tau++) {
		difference[tau] = 0.0f;
		for (int n = 0; n < WINDOW_SIZE; n++) {
			float diff = samples[n] - samples[n + tau];
			difference[tau] += diff * diff;
		}
		sum += difference[tau];
		if (sum > 0.0f)
			cmndf[tau] = difference[tau] / (sum / tau);
		else
			cmndf[tau] = 1.0f;
	}

	// Wyszukiwanie pierwszego minimum lokalnego
	int tau;
	for (tau = MIN_TAU; tau <= MAX_TAU; tau++) {
		if (cmndf[tau] < YIN_THRESHOLD && cmndf[tau] <= cmndf[tau - 1]
				&& cmndf[tau] <= cmndf[tau + 1])
			break;
	}
	if (tau > MAX_TAU)
		return;

	// Interpolacja paraboliczna
	float alfa = difference[tau - 1];
	float beta = difference[tau];
	float gamma = difference[tau + 1];
	float denominator = alfa - 2.0f * beta + gamma;
	float delta = 0.0f;
	if (denominator > 0.0f) {
		delta = 0.5f * (alfa - gamma) / denominator;
		if (delta < -1.0f)
			delta = -1.0f;
		if (delta > 1.0f)
			delta = 1.0f;
	}

	// Wyznaczenie częstotliwości podstawowej
	float frequency = TUNER_FS / (tau + delta);
	if (!(frequency >= MIN_FREQ && frequency <= MAX_FREQ))
		return;

	UpdateNote(frequency);
}

bool Tuner_Task(void) {
	if (!enabled || !buffer_ready)
		return false;
	__DMB();
	Tuner_Process();
	sample_index = 0;
	__DMB();
	buffer_ready = false;
	return true;
}

TunerResult Tuner_GetResult(void) {
	return result;
}
