/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef EEPROM_H
#define EEPROM_H

/* Includes */
#include "stm8s.h"
#include <stdbool.h>

/* Defines */
#define EEPROM_INVALID (0xFFFF)

/* Function prototypes */
uint16_t Eeprom_Read(void);
bool Eeprom_Write(uint16_t value);

#endif /* EEPROM_H */
