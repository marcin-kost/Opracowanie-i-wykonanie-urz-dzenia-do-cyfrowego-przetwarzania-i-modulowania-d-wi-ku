#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_EQ = 1,
    SCREEN_ID_OVERDRIVE = 2,
    SCREEN_ID_NOISE_GATE = 3,
    SCREEN_ID_MAIN = 4,
    SCREEN_ID_TUNER = 5,
    SCREEN_ID_DELAY = 6,
    SCREEN_ID_DISTORTION = 7,
    SCREEN_ID_PRESETS = 8,
    SCREEN_ID_REVERB = 9,
    _SCREEN_ID_LAST = 9
};

typedef struct _objects_t {
    lv_obj_t *eq;
    lv_obj_t *overdrive;
    lv_obj_t *noise_gate;
    lv_obj_t *main;
    lv_obj_t *tuner;
    lv_obj_t *delay;
    lv_obj_t *distortion;
    lv_obj_t *presets;
    lv_obj_t *reverb;
    lv_obj_t *eq_bass_knob;
    lv_obj_t *eq_middle_knob;
    lv_obj_t *eq_treble_knob;
    lv_obj_t *eq_bass_label;
    lv_obj_t *eq_middle_label;
    lv_obj_t *eq_treble_label;
    lv_obj_t *eq_label;
    lv_obj_t *eq_bass_value;
    lv_obj_t *eq_middle_value;
    lv_obj_t *eq_treble_value;
    lv_obj_t *eq_back_button;
    lv_obj_t *obj0;
    lv_obj_t *eq_switch;
    lv_obj_t *overdrive_gain_knob;
    lv_obj_t *overdrive_level_knob;
    lv_obj_t *overdrive_gain_label;
    lv_obj_t *overdrive_level_label;
    lv_obj_t *overdrive_label;
    lv_obj_t *overdrive_gain_value;
    lv_obj_t *overdrive_level_value;
    lv_obj_t *overdrive_back_button;
    lv_obj_t *obj1;
    lv_obj_t *overdrive_switch;
    lv_obj_t *noise_gate_label;
    lv_obj_t *noise_gate_back_button;
    lv_obj_t *obj2;
    lv_obj_t *ng_switch;
    lv_obj_t *main_label;
    lv_obj_t *ftsw1;
    lv_obj_t *obj3;
    lv_obj_t *ftsw2;
    lv_obj_t *obj4;
    lv_obj_t *ftsw3;
    lv_obj_t *obj5;
    lv_obj_t *ftsw4;
    lv_obj_t *obj6;
    lv_obj_t *preset_name_1;
    lv_obj_t *noise_gate_back_button_2;
    lv_obj_t *obj7;
    lv_obj_t *tuner_note;
    lv_obj_t *tuner_freq;
    lv_obj_t *cent5_right;
    lv_obj_t *cent4_right;
    lv_obj_t *cent3_right;
    lv_obj_t *cent2_right;
    lv_obj_t *cent1_right;
    lv_obj_t *cent5_left;
    lv_obj_t *cent4_left;
    lv_obj_t *cent3_left;
    lv_obj_t *cent2_left;
    lv_obj_t *cent1_left;
    lv_obj_t *tuner_cent;
    lv_obj_t *delay_time_knob;
    lv_obj_t *delay_feedback_knob;
    lv_obj_t *delay_mix_knob;
    lv_obj_t *dela_time_label;
    lv_obj_t *delay_feedback_label;
    lv_obj_t *delay_mix_label;
    lv_obj_t *delay_label;
    lv_obj_t *delay_time_value;
    lv_obj_t *delay_feedback_value;
    lv_obj_t *delay_mix_value;
    lv_obj_t *delay_back_button;
    lv_obj_t *obj8;
    lv_obj_t *delay_switch;
    lv_obj_t *distortion_gain_knob;
    lv_obj_t *distortion_tone_knob;
    lv_obj_t *distortion_level_knob;
    lv_obj_t *distortion_gain_label;
    lv_obj_t *distortion_tone_label;
    lv_obj_t *distortion_level_label;
    lv_obj_t *distortion_gain_value;
    lv_obj_t *distortion_tone_value;
    lv_obj_t *distortion_level_value;
    lv_obj_t *distortion_back_button;
    lv_obj_t *obj9;
    lv_obj_t *distortion_switch;
    lv_obj_t *presets_label;
    lv_obj_t *presets_back_button_1;
    lv_obj_t *obj10;
    lv_obj_t *presets__eq_button;
    lv_obj_t *obj11;
    lv_obj_t *presets_back_button_3;
    lv_obj_t *obj12;
    lv_obj_t *presets_ng_button;
    lv_obj_t *obj13;
    lv_obj_t *presets_delay_button;
    lv_obj_t *obj14;
    lv_obj_t *presets_reverb_button;
    lv_obj_t *obj15;
    lv_obj_t *presets_distortion_button;
    lv_obj_t *obj16;
    lv_obj_t *presets_ovedrive_button;
    lv_obj_t *obj17;
    lv_obj_t *presets_save_button;
    lv_obj_t *presets_save_label;
    lv_obj_t *presets_footswitch_label;
    lv_obj_t *reverb_decay_knob;
    lv_obj_t *reverb_mix_knob;
    lv_obj_t *distortion_gain_label_1;
    lv_obj_t *distortion_level_label_1;
    lv_obj_t *reverb_decay_value;
    lv_obj_t *reverb_mix_value;
    lv_obj_t *reverb_back_button;
    lv_obj_t *obj18;
    lv_obj_t *reverb_switch;
} objects_t;

extern objects_t objects;

void create_screen_eq();
void tick_screen_eq();

void create_screen_overdrive();
void tick_screen_overdrive();

void create_screen_noise_gate();
void tick_screen_noise_gate();

void create_screen_main();
void tick_screen_main();

void create_screen_tuner();
void tick_screen_tuner();

void create_screen_delay();
void tick_screen_delay();

void create_screen_distortion();
void tick_screen_distortion();

void create_screen_presets();
void tick_screen_presets();

void create_screen_reverb();
void tick_screen_reverb();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/