/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef OBD_H
#define OBD_H

/* Includes */
#include "stm8s.h"
#include <stdbool.h>

/* Defines */
#define OBD_INVALID (0xFFFF)

/* Function prototypes */
bool Obd_Start(void);
void Obd_Update(void);
uint16_t Obd_GetCoolantTemperature(void);
uint16_t Obd_GetEngineSpeed(void);
uint16_t Obd_GetPedalPosition(void);
uint16_t Obd_GetVehicleSpeed(void);

#endif /* OBD_H */