#ifndef AUDIO_H
#define AUDIO_H

#include "main.h"
#include "presets.h"

// Uruchamia SAI + DMA (uchwyty hsai_BlockA1 i hsai_BlockB1 z main.c)
HAL_StatusTypeDef Audio_Start(void);
HAL_StatusTypeDef Audio_Stop(void);
void Audio_RequestPresetUpdate(const Preset_t *preset);

#endif
