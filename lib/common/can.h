/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef CAN_H
#define CAN_H

/* Includes */
#include "stm8s.h"
#include <stdbool.h>

/* Function prototypes */
void Can_Config(void);
bool Can_Start(CAN_Mode_TypeDef mode);

#endif /* CAN_H */
