/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef BUTTON_H
#define BUTTON_H

/* Includes */
#include "stm8s.h"
#include <stdbool.h>

/* Function prototypes */
void Button_Config(void);
void Button_Update(void);
bool Button_IsDown(void);
bool Button_WasPressed(void);

#endif /* BUTTON_H */
