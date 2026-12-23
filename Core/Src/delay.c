/*
 * delay.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Marcin
 */

#include "delay.h"
#include <stdint.h>
#include <string.h>

#define FS              48000
#define MAX_DELAY_MS    600
#define MIN_DELAY_MS    20
#define BUFFER_SIZE     (FS * MAX_DELAY_MS / 1000)

static float delay_buffer[BUFFER_SIZE];
static uint32_t write_index = 0;

static volatile uint32_t delay_samples = 14400;
static volatile float feedback = 0.4f;
static volatile float mix = 0.3f;

void Delay_Init(void) {
	memset(delay_buffer, 0, sizeof(delay_buffer));
	write_index = 0;
}

void Delay_SetTime(float time_ms) {
	if (time_ms < MIN_DELAY_MS)
		time_ms = MIN_DELAY_MS;

	if (time_ms > MAX_DELAY_MS)
		time_ms = MAX_DELAY_MS;

	delay_samples = (uint32_t) (time_ms * FS / 1000.0f);
}

void Delay_SetFeedback(float value) {
	if (value < 0.0f)
		value = 0.0f;
	if (value > 0.9f)
		value = 0.9f;

	feedback = value;
}

void Delay_SetMix(float value) {
	if (value < 0.0f)
		value = 0.0f;
	if (value > 1.0f)
		value = 1.0f;

	mix = value;
}

float Delay_Process(float x) {
	int32_t read_index = (int32_t) write_index - (int32_t) delay_samples;

	if (read_index < 0)
		read_index += BUFFER_SIZE;

	float FB = feedback;
	float BL = 1.0f - mix;
	float FF = mix - FB * BL;

	float delayed = delay_buffer[read_index];

	float xh = x + FB * delayed;

	delay_buffer[write_index] = xh;

	write_index++;

	if (write_index >= BUFFER_SIZE)
		write_index = 0;

	return BL * xh + FF * delayed;
}
