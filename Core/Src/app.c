#include "app.h"
#include "main.h"
#include "lcd.h"
#include "audio.h"
#include "controls.h"
#include "ui.h"
#include "eq.h"
#include "overdrive.h"
#include "delay.h"
#include "distortion.h"
#include "presets.h"
#include "presets_storage.h"
#include <stdint.h>
#include <stdbool.h>
#include "reverb.h"
#include "tuner.h"
#include <math.h>

static lv_obj_t *tuner_reference_label;
static lv_obj_t *knob[3];
static lv_obj_t *value_label[3];
static lv_obj_t *effect_switch[EFFECT_COUNT];
static int current_preset = 0;
static int edited_preset = 0;
static bool editing = false;
#define PLAYABLE_PRESETS 3
#if PRESETS_USE_FLASH
static bool save_requested;
#endif

static void RefreshAll(void);
static void RefreshPresetEditor(void);

// Wskaznik: 5 segmentow w kazdym kierunku, zielona nuta dla +/- 5 centow.
static void RefreshTuner(void) {
	TunerResult r = Tuner_GetResult();
	lv_obj_t *left[] = {objects.cent1_left, objects.cent2_left,
		objects.cent3_left, objects.cent4_left, objects.cent5_left};
	lv_obj_t *right[] = {objects.cent1_right, objects.cent2_right,
		objects.cent3_right, objects.cent4_right, objects.cent5_right};
	bool in_tune = r.valid && fabsf(r.cents) <= 5.0f;
	int bars = 0;
	if (r.valid && !in_tune) {
		bars = (int)ceilf(fabsf(r.cents) / 10.0f);
		if (bars > 5) bars = 5;
	}
	for (int i = 0; i < 5; i++) {
		lv_obj_set_style_bg_opa(left[i],
			(r.cents < 0 && i < bars) ? LV_OPA_COVER : LV_OPA_20, 0);
		lv_obj_set_style_bg_opa(right[i],
			(r.cents > 0 && i < bars) ? LV_OPA_COVER : LV_OPA_20, 0);
	}
	lv_obj_set_style_text_color(objects.tuner_note,
		lv_color_hex(in_tune ? 0x00FF00 : 0x000000), 0);
	lv_label_set_text(objects.tuner_note, r.valid ? r.note : "--");
	if (r.valid) {
		// Bez formatu %f: nie wymaga opcji linkera -u _printf_float.
		int hz100 = (int)roundf(r.frequency * 100.0f);
		int cents = (int)roundf(r.cents);
		lv_label_set_text_fmt(objects.tuner_freq, "%d.%02d Hz", hz100 / 100, hz100 % 100);
		lv_label_set_text_fmt(objects.tuner_cent, "%+d cent", cents);
	} else {
		lv_label_set_text(objects.tuner_freq, "-- Hz");
		lv_label_set_text(objects.tuner_cent, "-- cent");
	}
}

static void ToggleTuner(lv_event_t *e) {
	(void)e;
	if (Tuner_IsEnabled()) {
		Tuner_SetEnabled(false);
		loadScreen(SCREEN_ID_MAIN);
	} else if (!editing) {
		Tuner_SetEnabled(true);
		RefreshTuner();
		loadScreen(SCREEN_ID_TUNER);
	}
}

static void PreviewPreset(void) {
	Audio_RequestPresetUpdate(&editing_preset);
	lv_label_set_text(objects.presets_save_label, "Save");
}

static void OpenPresets(lv_event_t *e) {
	if (Tuner_IsEnabled())
		return;
	edited_preset = (int) (uintptr_t) lv_event_get_user_data(e);
	if ((unsigned) edited_preset >= PLAYABLE_PRESETS)
		return;

	editing_preset = presets[edited_preset];
	editing = true;
	RefreshAll();
	RefreshPresetEditor();
	PreviewPreset();
	loadScreen(SCREEN_ID_PRESETS);
}

static void BackToPreset(lv_event_t *e) {
	(void) e;
	RefreshPresetEditor();
	loadScreen(SCREEN_ID_PRESETS);
}

static void OpenMain(lv_event_t *e) {
	(void) e;
	editing = false;
	editing_preset = presets[current_preset];
	Audio_RequestPresetUpdate(&editing_preset);
	loadScreen(SCREEN_ID_MAIN);
}

static void OpenEffect(lv_event_t *e) {
	if (!editing)
		return;
	enum ScreensEnum screen =
			(enum ScreensEnum) (uintptr_t) lv_event_get_user_data(e);
	loadScreen(screen);
}

static void ToggleEffect(lv_event_t *e) {
	unsigned effect = (unsigned) (uintptr_t) lv_event_get_user_data(e);
	if (!editing || effect >= EFFECT_COUNT)
		return;
	lv_obj_t *sw = lv_event_get_target(e);
	bool enabled = lv_obj_has_state(sw, LV_STATE_CHECKED);

	if (effect == EFFECT_OVERDRIVE && editing_preset.enabled[EFFECT_DISTORTION])
		enabled = false;
	if (effect == EFFECT_DISTORTION && editing_preset.enabled[EFFECT_OVERDRIVE])
		enabled = false;

	editing_preset.enabled[effect] = enabled;
	RefreshPresetEditor();
	PreviewPreset();
}

static void SavePreset(lv_event_t *e) {
	(void) e;
	if (!editing)
		return;
	presets[edited_preset] = editing_preset;
	current_preset = edited_preset;
	lv_label_set_text_fmt(objects.main_label, "FS%d", current_preset + 1);
#if PRESETS_USE_FLASH
	save_requested = true;
#else
	lv_label_set_text(objects.presets_save_label, "RAM OK");
#endif
}

static void RefreshBand(int band) {
	lv_arc_set_value(knob[band], editing_preset.eq_db[band]);
	lv_label_set_text_fmt(value_label[band], "%+d dB",
			editing_preset.eq_db[band]);
}

static void RefreshOverdriveGain(int gain) {
	lv_arc_set_value(objects.overdrive_gain_knob, gain);

	lv_label_set_text_fmt(objects.overdrive_gain_value, "%d", gain);
}
static void RefreshOverdriveLevel(int level) {
	lv_arc_set_value(objects.overdrive_level_knob, level);

	lv_label_set_text_fmt(objects.overdrive_level_value, "%d", level);
}

static void RefreshDelayTime(int time) {
	lv_arc_set_value(objects.delay_time_knob, time);

	lv_label_set_text_fmt(objects.delay_time_value, "%d ms", time);
}
static void RefreshDelayFeedback(int feedback) {
	lv_arc_set_value(objects.delay_feedback_knob, feedback);

	lv_label_set_text_fmt(objects.delay_feedback_value, "%d", feedback);
}
static void RefreshDelayMix(int mix) {
	lv_arc_set_value(objects.delay_mix_knob, mix);

	lv_label_set_text_fmt(objects.delay_mix_value, "%d", mix);
}

static void RefreshDistortionGain(int gain) {
	lv_arc_set_value(objects.distortion_gain_knob, gain);

	lv_label_set_text_fmt(objects.distortion_gain_value, "%d", gain);
}
static void RefreshDistortionTone(int tone) {
	lv_arc_set_value(objects.distortion_tone_knob, tone);

	lv_label_set_text_fmt(objects.distortion_tone_value, "%d", tone);
}
static void RefreshDistortionLevel(int level) {
	lv_arc_set_value(objects.distortion_level_knob, level);

	lv_label_set_text_fmt(objects.distortion_level_value, "%d", level);
}
static void RefreshReverbDecay(int decay) {
	lv_arc_set_value(objects.reverb_decay_knob, decay);
	lv_label_set_text_fmt(objects.reverb_decay_value, "%d ms", decay);
}

static void RefreshReverbMix(int mix) {
	lv_arc_set_value(objects.reverb_mix_knob, mix);
	lv_label_set_text_fmt(objects.reverb_mix_value, "%d%%", mix);
}
static void RefreshAll(void) {
	for (int i = 0; i < 3; i++)
		RefreshBand(i);
	RefreshOverdriveGain(editing_preset.overdrive_gain);
	RefreshOverdriveLevel(editing_preset.overdrive_level);
	RefreshDelayTime(editing_preset.delay_time);
	RefreshDelayFeedback(editing_preset.delay_feedback);
	RefreshDelayMix(editing_preset.delay_mix);
	RefreshDistortionGain(editing_preset.distortion_gain);
	RefreshDistortionTone(editing_preset.distortion_tone);
	RefreshDistortionLevel(editing_preset.distortion_level);
	RefreshReverbDecay(editing_preset.reverb_decay);
	RefreshReverbMix(editing_preset.reverb_mix);
}

static void RefreshPresetEditor(void) {
	lv_label_set_text_fmt(objects.presets_footswitch_label, "FS%d",
			edited_preset + 1);
	for (int i = 0; i < EFFECT_COUNT; i++) {
		if (editing_preset.enabled[i])
			lv_obj_add_state(effect_switch[i], LV_STATE_CHECKED);
		else
			lv_obj_remove_state(effect_switch[i], LV_STATE_CHECKED);
	}

	if (editing_preset.enabled[EFFECT_DISTORTION])
		lv_obj_add_state(objects.overdrive_switch, LV_STATE_DISABLED);
	else
		lv_obj_remove_state(objects.overdrive_switch, LV_STATE_DISABLED);

	if (editing_preset.enabled[EFFECT_OVERDRIVE])
		lv_obj_add_state(objects.distortion_switch, LV_STATE_DISABLED);
	else
		lv_obj_remove_state(objects.distortion_switch, LV_STATE_DISABLED);
}

static void BindPresetEditor(void) {
	effect_switch[EFFECT_EQ] = objects.eq_switch;
	effect_switch[EFFECT_OVERDRIVE] = objects.overdrive_switch;
	effect_switch[EFFECT_DISTORTION] = objects.distortion_switch;
	effect_switch[EFFECT_DELAY] = objects.delay_switch;
	effect_switch[EFFECT_NOISE_GATE] = objects.ng_switch;
	effect_switch[EFFECT_REVERB] = objects.reverb_switch;

	for (int i = 0; i < EFFECT_COUNT; i++) {
		lv_obj_add_event_cb(effect_switch[i], ToggleEffect,
				LV_EVENT_VALUE_CHANGED, (void*) (uintptr_t) i);
	}

	lv_obj_add_event_cb(objects.presets__eq_button, OpenEffect,
			LV_EVENT_CLICKED, (void*) (uintptr_t) SCREEN_ID_EQ);
	lv_obj_add_event_cb(objects.presets_ovedrive_button, OpenEffect,
			LV_EVENT_CLICKED, (void*) (uintptr_t) SCREEN_ID_OVERDRIVE);
	lv_obj_add_event_cb(objects.presets_distortion_button, OpenEffect,
			LV_EVENT_CLICKED, (void*) (uintptr_t) SCREEN_ID_DISTORTION);
	lv_obj_add_event_cb(objects.presets_delay_button, OpenEffect,
			LV_EVENT_CLICKED, (void*) (uintptr_t) SCREEN_ID_DELAY);

	lv_obj_add_event_cb(objects.presets_ng_button, OpenEffect, LV_EVENT_CLICKED,
			(void*) (uintptr_t) SCREEN_ID_NOISE_GATE);
	lv_obj_add_event_cb(objects.presets_reverb_button, OpenEffect,
			LV_EVENT_CLICKED, (void*) (uintptr_t) SCREEN_ID_REVERB);
	lv_obj_add_event_cb(objects.presets_save_button, SavePreset,
			LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.presets_back_button_1, OpenMain,
			LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.presets_back_button_3, OpenMain,
			LV_EVENT_CLICKED, NULL);
}

void App_Init(void) {
	Lcd_Init();
	ui_init();
	Controls_Init();

	Presets_Init();
	(void) Presets_LoadFromFlash();
	editing_preset = presets[0];

	EQ_Init();
	Overdrive_Init();
	Overdrive_SetInputGain(1.0f);
	Delay_Init();
	Distortion_Init();
	Distortion_SetInputGain(1.0f);
	Reverb_Init();
	Tuner_Init();

	knob[0] = objects.eq_bass_knob;
	knob[1] = objects.eq_middle_knob;
	knob[2] = objects.eq_treble_knob;
	value_label[0] = objects.eq_bass_value;
	value_label[1] = objects.eq_middle_value;
	value_label[2] = objects.eq_treble_value;

	for (int i = 0; i < 3; i++)
		lv_arc_set_range(knob[i], -12, 12);
	lv_arc_set_range(objects.overdrive_gain_knob, 1, 100);
	lv_arc_set_range(objects.overdrive_level_knob, 0, 100);
	lv_arc_set_range(objects.delay_time_knob, 20, 600);
	lv_arc_set_range(objects.delay_feedback_knob, 0, 90);
	lv_arc_set_range(objects.delay_mix_knob, 0, 100);
	lv_arc_set_range(objects.distortion_gain_knob, 1, 100);
	lv_arc_set_range(objects.distortion_tone_knob, 0, 100);
	lv_arc_set_range(objects.distortion_level_knob, 0, 100);
	lv_arc_set_range(objects.reverb_decay_knob, 100, 1800);
	lv_arc_set_range(objects.reverb_mix_knob, 0, 100);
	lv_obj_add_event_cb(objects.reverb_back_button, BackToPreset,
			LV_EVENT_CLICKED, NULL);
	RefreshAll();

	BindPresetEditor();

	lv_obj_add_event_cb(objects.eq_back_button, BackToPreset, LV_EVENT_CLICKED,
	NULL);
	lv_obj_add_event_cb(objects.overdrive_back_button, BackToPreset,
			LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.distortion_back_button, BackToPreset,
			LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.delay_back_button, BackToPreset,
			LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.noise_gate_back_button, BackToPreset,
			LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.ftsw1, OpenPresets, LV_EVENT_CLICKED,
			(void*) (uintptr_t) 0);
	lv_obj_add_event_cb(objects.ftsw2, OpenPresets, LV_EVENT_CLICKED,
			(void*) (uintptr_t) 1);
	lv_obj_add_event_cb(objects.ftsw3, OpenPresets, LV_EVENT_CLICKED,
			(void*) (uintptr_t) 2);
	// FS4 jest zarezerwowany dla stroika, takze przycisk na ekranie.
	lv_label_set_text(objects.obj6, "TUNER");
	lv_obj_add_event_cb(objects.ftsw4, ToggleTuner, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(objects.noise_gate_back_button_2, ToggleTuner,
			LV_EVENT_CLICKED, NULL);
	lv_obj_align(objects.tuner_freq, LV_ALIGN_BOTTOM_MID, 0, -30);
	lv_obj_align(objects.tuner_cent, LV_ALIGN_CENTER, 0, 52);
	// Etykieta A4 nad lewym enkoderem; poza kodem generowanym przez EEZ.
	tuner_reference_label = lv_label_create(objects.tuner);
	lv_obj_set_width(tuner_reference_label, 170);
	lv_obj_set_style_text_align(tuner_reference_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(tuner_reference_label, &lv_font_montserrat_24, 0);
	lv_label_set_text_fmt(tuner_reference_label, "A4: %d Hz", Tuner_GetReference());
	lv_obj_align(tuner_reference_label, LV_ALIGN_BOTTOM_LEFT, 10, -30);
	RefreshTuner();

	lv_label_set_text_fmt(objects.main_label, "FS%d", current_preset + 1);
	loadScreen(SCREEN_ID_MAIN);
	Audio_RequestPresetUpdate(&editing_preset);
	if (Audio_Start() != HAL_OK)
		Error_Handler();
}

static int HandleEncoder(int encoder, int value, int min, int max, int step) {
	value += Controls_GetEncoderDelta(encoder) * step;
	if (value < min)
		value = min;
	if (value > max)
		value = max;
	return value;
}

static void HandleEncoders(void) {
	lv_obj_t *screen = lv_screen_active();
	bool changed = false;

	if (Tuner_IsEnabled() && screen == objects.tuner) {
		int reference = HandleEncoder(0, Tuner_GetReference(), 420, 460, 1);
		if (reference != Tuner_GetReference()) {
			Tuner_SetReference(reference);
			lv_label_set_text_fmt(tuner_reference_label, "A4: %d Hz", reference);
			RefreshTuner();
		}
		(void) Controls_GetEncoderDelta(1);
		(void) Controls_GetEncoderDelta(2);
	} else if (editing && screen == objects.eq) {
		for (int i = 0; i < 3; i++) {
			int new_db = HandleEncoder(i, editing_preset.eq_db[i], -12, 12, 1);
			if (new_db != editing_preset.eq_db[i]) {
				editing_preset.eq_db[i] = new_db;
				RefreshBand(i);
				changed = true;
			}
		}
	} else if (editing && screen == objects.overdrive) {
		int new_gain = HandleEncoder(0, editing_preset.overdrive_gain, 1, 100,
				1);
		if (new_gain != editing_preset.overdrive_gain) {
			editing_preset.overdrive_gain = new_gain;
			RefreshOverdriveGain(new_gain);
			changed = true;
		}

		int new_level = HandleEncoder(2, editing_preset.overdrive_level, 0, 100,
				1);
		if (new_level != editing_preset.overdrive_level) {
			editing_preset.overdrive_level = new_level;
			RefreshOverdriveLevel(new_level);
			changed = true;
		}

		(void) Controls_GetEncoderDelta(1);
	} else if (editing && screen == objects.delay) {
		int new_time = HandleEncoder(0, editing_preset.delay_time, 20, 600, 10);
		if (new_time != editing_preset.delay_time) {
			editing_preset.delay_time = new_time;
			RefreshDelayTime(new_time);
			changed = true;
		}

		int new_feedback = HandleEncoder(1, editing_preset.delay_feedback, 0,
				90, 1);
		if (new_feedback != editing_preset.delay_feedback) {
			editing_preset.delay_feedback = new_feedback;
			RefreshDelayFeedback(new_feedback);
			changed = true;
		}

		int new_mix = HandleEncoder(2, editing_preset.delay_mix, 0, 100, 1);
		if (new_mix != editing_preset.delay_mix) {
			editing_preset.delay_mix = new_mix;
			RefreshDelayMix(new_mix);
			changed = true;
		}

	} else if (editing && screen == objects.distortion) {
		int new_gain = HandleEncoder(0, editing_preset.distortion_gain, 1, 100,
				1);
		if (new_gain != editing_preset.distortion_gain) {
			editing_preset.distortion_gain = new_gain;
			RefreshDistortionGain(new_gain);
			changed = true;
		}

		int new_tone = HandleEncoder(1, editing_preset.distortion_tone, 0, 100,
				1);
		if (new_tone != editing_preset.distortion_tone) {
			editing_preset.distortion_tone = new_tone;
			RefreshDistortionTone(new_tone);
			changed = true;
		}

		int new_level = HandleEncoder(2, editing_preset.distortion_level, 0,
				100, 1);
		if (new_level != editing_preset.distortion_level) {
			editing_preset.distortion_level = new_level;
			RefreshDistortionLevel(new_level);
			changed = true;
		}

	} else if (editing && screen == objects.reverb) {

		int new_decay = HandleEncoder(0, editing_preset.reverb_decay, 100, 1800,
				100);

		if (new_decay != editing_preset.reverb_decay) {
			editing_preset.reverb_decay = new_decay;
			RefreshReverbDecay(new_decay);
			changed = true;
		}

		int new_mix = HandleEncoder(2, editing_preset.reverb_mix, 0, 100, 1);

		if (new_mix != editing_preset.reverb_mix) {
			editing_preset.reverb_mix = new_mix;
			RefreshReverbMix(new_mix);
			changed = true;
		}

		(void) Controls_GetEncoderDelta(1);
	} else {
		for (int i = 0; i < 3; i++)
			(void) Controls_GetEncoderDelta(i);
	}

	if (changed)
		PreviewPreset();
}

static void HandleFootswitches(void) {
	// 3PDT: Controls_Task generuje zdarzenie przy obu zmianach stanu.
	if (Controls_WasFootswitchPressed(3))
		ToggleTuner(NULL);

	for (int i = 0; i < PLAYABLE_PRESETS; i++) {
		if (Controls_WasFootswitchPressed(i) && !editing && !Tuner_IsEnabled()) {
			current_preset = i;
			Audio_RequestPresetUpdate(&presets[i]);
			lv_label_set_text_fmt(objects.main_label, "FS%d", i + 1);
		}
	}
}

void App_Task(void) {
	Controls_Task();
	HandleEncoders();
	HandleFootswitches();
	if (Tuner_Task())
		RefreshTuner();
#if PRESETS_USE_FLASH
	if (save_requested) {
		save_requested = false;
		if (Audio_Stop() != HAL_OK)
			Error_Handler();
		bool ok = Presets_SaveToFlash();
		if (Audio_Start() != HAL_OK)
			Error_Handler();
		lv_label_set_text(objects.presets_save_label, ok ? "Saved" : "Error");
	}
#endif
	Lcd_Task();
}
