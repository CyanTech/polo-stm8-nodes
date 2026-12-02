/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef WATCHDOG_H
#define WATCHDOG_H

/* Includes */
#include "stm8s.h"

/* Function prototypes */
void Watchdog_Config(void);
void Watchdog_Reload(void);

#endif /* WATCHDOG_H */
