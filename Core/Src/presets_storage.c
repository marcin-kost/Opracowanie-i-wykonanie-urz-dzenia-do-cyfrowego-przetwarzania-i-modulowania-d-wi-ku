/*
 * presets_storage.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Marcin
 */
#include "presets_storage.h"
#include "presets.h"

#if PRESETS_USE_FLASH
#include "main.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define FLASH_START 0x081E0000UL
#define FLASH_END   0x08200000UL
#define MAGIC       0x50525354UL
#define VERSION     2UL
#define FLASHWORD   32U

// Brak symboli = blad linkowania; sektor musi byc zarezerwowany.
extern uint8_t __presets_flash_start__[];
extern uint8_t __presets_flash_end__[];

typedef struct __attribute__((aligned(32))) {
	//identyfikator rekordu, wersja formatu
    uint32_t magic, version;
    //tablica presetów
    Preset_t data[PRESET_COUNT];
    //suma kontrolna
    uint32_t crc;
} PresetRecord;

// Wyrownanie struktury dopelnia jej rozmiar do wielokrotnosci 32 B.
static PresetRecord record;
_Static_assert(sizeof(PresetRecord) % FLASHWORD == 0, "Flash word alignment");

// zapobiega skasowaniu sektora przy blednej konfiguracji linkera.
static bool RegionOK(void)
{
    return (uintptr_t)__presets_flash_start__ == FLASH_START &&
           (uintptr_t)__presets_flash_end__ == FLASH_END &&
           (FLASH->OPTCR & FLASH_OPTCR_SWAP_BANK) == 0U;
}

static uint32_t CRC32(const void *data, size_t size)
{
    const uint8_t *p = data;
    uint32_t crc = 0xFFFFFFFFUL;
    while (size--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ ((crc & 1U) ? 0xEDB88320UL : 0U);
    }
    return ~crc;
}

bool Presets_LoadFromFlash(void)
{
    if (!RegionOK()) return false;
    memcpy(&record, (const void *)FLASH_START, sizeof record);
    if (record.magic != MAGIC || record.version != VERSION ||
        record.crc != CRC32(&record, offsetof(PresetRecord, crc)))
        return false;
    memcpy(presets, record.data, sizeof presets);
    // starszy zapis mogl miec oba przestery wlaczone.
    for (int i = 0; i < PRESET_COUNT; i++) {
        if (presets[i].enabled[EFFECT_DISTORTION])
            presets[i].enabled[EFFECT_OVERDRIVE] = false;
    }
    return true;
}

bool Presets_SaveToFlash(void)
{
    if (!RegionOK()) return false;
    memset(&record, 0xFF, sizeof record);
    record.magic = MAGIC;
    record.version = VERSION;
    memcpy(record.data, presets, sizeof presets);
    record.crc = CRC32(&record, offsetof(PresetRecord, crc));

    FLASH_EraseInitTypeDef erase = {
        .TypeErase = FLASH_TYPEERASE_SECTORS,
        .Banks = FLASH_BANK_2,
        .Sector = FLASH_SECTOR_7,
        .NbSectors = 1,
        .VoltageRange = FLASH_VOLTAGE_RANGE_3 // 2.7-3.6 V
    };
    uint32_t sector_error;
    if (HAL_FLASH_Unlock() != HAL_OK)
        return false;

    // kasowanie sektora, nastepnie zapis po 32 bajty.
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&erase, &sector_error);
    for (size_t i = 0; i < sizeof record && status == HAL_OK; i += FLASHWORD) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD,
                FLASH_START + (uint32_t)i,
                (uint32_t)(uintptr_t)((uint8_t *)&record + i));
    }
    if (HAL_FLASH_Lock() != HAL_OK)
        return false;
    if (SCB->CCR & SCB_CCR_DC_Msk)
        SCB_InvalidateDCache_by_Addr((uint32_t *)FLASH_START, (int32_t)sizeof record);
    return status == HAL_OK &&
           memcmp((const void *)FLASH_START, &record, sizeof record) == 0;
}
#else
bool Presets_LoadFromFlash(void) { return false; }
bool Presets_SaveToFlash(void) { return false; }
#endif

