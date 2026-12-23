#include "audio.h"
#include "presets.h"
#include "eq.h"
#include "overdrive.h"
#include <math.h>
#include "delay.h"
#include "distortion.h"
#include "noise_gate.h"
#include "reverb.h"
#include "tuner.h"

extern SAI_HandleTypeDef hsai_BlockA1;
extern SAI_HandleTypeDef hsai_BlockB1;

#define BUF_SIZE 128
#define HALF_SIZE (BUF_SIZE / 2)

#define INPUT_CHANNEL 1

__attribute__((aligned(32))) static int32_t rx_buf[BUF_SIZE];
__attribute__((aligned(32))) static int32_t tx_buf[BUF_SIZE];

volatile uint32_t audio_error_code = 0;

static Preset_t active_preset;
static Preset_t pending_preset;
static volatile bool preset_pending = false;
static bool preset_initialized = false;
volatile int32_t rx_peak = 0;
void Audio_RequestPresetUpdate(const Preset_t *preset) {
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	pending_preset = *preset;
	preset_pending = true;
	__DMB();
	__set_PRIMASK(primask);
}

static void ApplyPendingPreset(void) {
	if (!preset_pending)
		return;

	preset_pending = false;

	for (int i = 0; i < 3; i++) {
		if (!preset_initialized
				|| pending_preset.eq_db[i] != active_preset.eq_db[i])
			EQ_SetGain(i, pending_preset.eq_db[i]);
	}

	Overdrive_SetGain(pending_preset.overdrive_gain);
	Overdrive_SetLevel(pending_preset.overdrive_level / 100.0f);

	Distortion_SetGain(pending_preset.distortion_gain);
	Distortion_SetLevel(pending_preset.distortion_level / 100.0f);
	if (!preset_initialized
			|| pending_preset.distortion_tone != active_preset.distortion_tone)
		Distortion_SetTone(pending_preset.distortion_tone);

	Delay_SetTime(pending_preset.delay_time);
	Delay_SetFeedback(pending_preset.delay_feedback / 100.0f);
	Delay_SetMix(pending_preset.delay_mix / 100.0f);

	if (!preset_initialized
			|| pending_preset.reverb_decay != active_preset.reverb_decay)
		Reverb_SetDecay(pending_preset.reverb_decay);

	Reverb_SetMix(pending_preset.reverb_mix / 100.0f);

	active_preset = pending_preset;
	preset_initialized = true;
}

static void ProcessHalf(int start) {
	ApplyPendingPreset();
	bool tuning = Tuner_IsEnabled();
	for (int i = start; i < start + HALF_SIZE; i += 2) {

		int32_t s = rx_buf[i + INPUT_CHANNEL] & 0x00FFFFFF;
		if (s & 0x00800000)
			s -= 0x01000000;
		float x = s / 8388608.0f;
		if (tuning) {
			Tuner_AddSample(x);
			Delay_Process(0.0f);
			Reverb_Process(0.0f);
			tx_buf[i] = 0;
			tx_buf[i + 1] = 0;
			continue;
		}
		float y = x;

		if (active_preset.enabled[EFFECT_NOISE_GATE])
			y = Gate(y);

		if (active_preset.enabled[EFFECT_OVERDRIVE])
			y = Overdrive_Process(y);
		else if (active_preset.enabled[EFFECT_DISTORTION])
			y = Distortion_Process(y);

		if (active_preset.enabled[EFFECT_EQ])
			y = EQ_Process(y);

		if (active_preset.enabled[EFFECT_DELAY])
			y = Delay_Process(y);
		else
			Delay_Process(0.0f);

		if (active_preset.enabled[EFFECT_REVERB])
			y = Reverb_Process(y);
		else
			Reverb_Process(0.0f);

		if (y > 0.999999f)
			y = 0.999999f;
		if (y < -1.0f)
			y = -1.0f;

		int32_t out = (int32_t) (y * 8388608.0f) & 0x00FFFFFF;

		tx_buf[i] = out;
		tx_buf[i + 1] = out;
	}
}

HAL_StatusTypeDef Audio_Start(void) {
	for (int i = 0; i < BUF_SIZE; i++) {
		rx_buf[i] = 0;
		tx_buf[i] = 0;
	}

	if (HAL_SAI_Transmit_DMA(&hsai_BlockB1, (uint8_t*) tx_buf, BUF_SIZE)
			!= HAL_OK)
		return HAL_ERROR;

	return HAL_SAI_Receive_DMA(&hsai_BlockA1, (uint8_t*) rx_buf, BUF_SIZE);
}

HAL_StatusTypeDef Audio_Stop(void) {
	HAL_StatusTypeDef rx = HAL_SAI_DMAStop(&hsai_BlockA1);
	HAL_StatusTypeDef tx = HAL_SAI_DMAStop(&hsai_BlockB1);
	if (rx != HAL_OK || tx != HAL_OK)
		return HAL_ERROR;
	return HAL_OK;
}

void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai) {
	if (hsai->Instance == SAI1_Block_A)
		ProcessHalf(0);
}

void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai) {
	if (hsai->Instance == SAI1_Block_A)
		ProcessHalf(HALF_SIZE);
}

void HAL_SAI_ErrorCallback(SAI_HandleTypeDef *hsai) {
	audio_error_code = hsai->ErrorCode;
}
