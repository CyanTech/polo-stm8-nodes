/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "timer.h"

/* Functions */
void Timer_Config(void)
{
    /* Clock divider to HSI/1 */
    CLK_HSIPrescalerConfig(CLK_PRESCALER_HSIDIV1);

    /* Time Base configuration */
    TIM1_TimeBaseInit(16000 - 1, TIM1_COUNTERMODE_UP, 65535, 0);

    /* Generate TIM1 UPDATE event by software */
    TIM1_GenerateEvent(TIM1_EVENTSOURCE_UPDATE);

    /* TIM1 counter enable */
    TIM1_Cmd(ENABLE);
}

uint16_t Millis(void)
{
    return TIM1_GetCounter();
}

void Delay_Ms(uint16_t delay)
{
    uint16_t start_time = Millis();

    while ((uint16_t)(Millis() - start_time) < delay)
    {
    }
}
