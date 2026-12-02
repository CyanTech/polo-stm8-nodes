/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "watchdog.h"

/* Functions */
void Watchdog_Config(void)
{
    /* Enable IWDG (the LSI oscillator will be enabled by hardware) */
    IWDG_Enable();

    /* Enable write access to IWDG_PR and IWDG_RLR registers */
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

    /* IWDG counter clock: LSI/128 */
    IWDG_SetPrescaler(IWDG_Prescaler_128);

    /* Set counter reload value to obtain 500ms IWDG Timeout */
    IWDG_SetReload(250);

    /* Reload IWDG counter */
    IWDG_ReloadCounter();
}

void Watchdog_Reload(void)
{
    IWDG_ReloadCounter();
}
