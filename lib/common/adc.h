/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Define to prevent recursive inclusion */
#ifndef ADC_H
#define ADC_H

/* Includes */
#include "stm8s.h"

/* Function prototypes */
void Adc_Config(void);
uint16_t Adc_Update(void);

#endif /* ADC_H */
