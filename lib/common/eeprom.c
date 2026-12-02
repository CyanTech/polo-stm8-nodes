/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "eeprom.h"
#include "timer.h"

/* Functions */
uint16_t Eeprom_Read(void)
{
    /* Read word at address 0x4000 */
    uint16_t value = ((uint16_t)FLASH_ReadByte(0x4000) << 8) | ((uint16_t)FLASH_ReadByte(0x4001));
    uint16_t complement = ((uint16_t)FLASH_ReadByte(0x4002) << 8) | ((uint16_t)FLASH_ReadByte(0x4003));

    if (value != (uint16_t)~complement)
    {
        return EEPROM_INVALID;
    }

    return value;
}

bool Eeprom_Write(uint16_t value)
{
    /* Define FLASH programming time */
    FLASH_SetProgrammingTime(FLASH_PROGRAMTIME_STANDARD);

    /* Unlock Data memory */
    FLASH_Unlock(FLASH_MEMTYPE_DATA);

    /* Program word at address 0x4000 */
    FLASH_ProgramWord(0x4000, ((uint32_t)value << 16) | (uint16_t)~value);

    /* Wait until end of programming flag is set */
    uint16_t start_time = Millis();
    while ((FLASH_GetFlagStatus(FLASH_FLAG_EOP) == RESET) && ((uint16_t)(Millis() - start_time) < 10))
    {
    }

    /* Lock Data memory */
    FLASH_Lock(FLASH_MEMTYPE_DATA);

    /* Check program action */
    return (Eeprom_Read() == value);
}
