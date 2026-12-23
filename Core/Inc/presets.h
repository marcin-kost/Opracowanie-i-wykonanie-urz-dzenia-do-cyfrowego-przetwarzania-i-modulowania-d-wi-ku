/*
 * presets.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Marcin
 */

#ifndef PRESETS_H
#define PRESETS_H

#include <stdint.h>
#include <stdbool.h>

#define PRESET_COUNT 4

typedef enum {
	EFFECT_EQ,
	EFFECT_OVERDRIVE,
	EFFECT_DISTORTION,
	EFFECT_DELAY,
	EFFECT_NOISE_GATE,
	EFFECT_REVERB,
	EFFECT_COUNT
} Effect_t;

typedef struct {
	bool enabled[EFFECT_COUNT];

	int eq_db[3];

	int overdrive_gain;
	int overdrive_level;

	int distortion_gain;
	int distortion_tone;
	int distortion_level;

	int delay_time;
	int delay_feedback;
	int delay_mix;

	int reverb_decay;
	int reverb_mix;

} Preset_t;

extern Preset_t presets[PRESET_COUNT];
extern Preset_t editing_preset;

void Presets_Init(void);


#endif /* INC_PRESETS_H_ */
