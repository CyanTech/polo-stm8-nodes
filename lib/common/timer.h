/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef TIMER_H
#define TIMER_H

/* Includes */
#include "stm8s.h"

/* Function prototypes */
void Timer_Config(void);
/* Millis() wraps every 65.536 s. Compare elapsed times as (uint16_t)(Millis() - start):
   the cast keeps the wrap-around correct on any compiler, including those where int is
   32 bits and the subtraction would otherwise be done on signed int. */
uint16_t Millis(void);
void Delay_Ms(uint16_t delay);

#endif /* TIMER_H */
