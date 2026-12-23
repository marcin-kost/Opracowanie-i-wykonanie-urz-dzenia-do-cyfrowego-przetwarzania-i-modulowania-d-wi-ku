/*
 * presets_storage.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Marcin
 */

#ifndef INC_PRESETS_STORAGE_H_
#define INC_PRESETS_STORAGE_H_

#include <stdbool.h>
//Wlacz dopiero po rezerwacji sektora w linkerze.
#ifndef PRESETS_USE_FLASH
#define PRESETS_USE_FLASH 1
#endif

bool Presets_LoadFromFlash(void);
bool Presets_SaveToFlash(void);

#endif /* INC_PRESETS_STORAGE_H_ */
