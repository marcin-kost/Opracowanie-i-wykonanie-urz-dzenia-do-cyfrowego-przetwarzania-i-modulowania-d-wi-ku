/*
 * presets.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Marcin
 */

#include "presets.h"

Preset_t presets[PRESET_COUNT];
Preset_t editing_preset;

void Presets_Init(void) {
	// Wartosci poczatkowe, gdy nie ma jeszcze zapisu we Flash.
	Preset_t defaults = { 0 };
	defaults.overdrive_gain = 5;
	defaults.overdrive_level = 50;
	defaults.distortion_gain = 5;
	defaults.distortion_tone = 50;
	defaults.distortion_level = 50;
	defaults.delay_time = 300;
	defaults.delay_feedback = 40;
	defaults.delay_mix = 30;
	defaults.reverb_decay = 1500;
	defaults.reverb_mix = 30;
	for (int i = 0; i < PRESET_COUNT; i++)
		presets[i] = defaults;
}

