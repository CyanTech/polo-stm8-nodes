/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "adc.h"
#include "timer.h"

/* Defines */
#define VOLTAGE_PORT (GPIOB)
#define VOLTAGE_PIN (GPIO_PIN_1)

/* Global variables */
static uint16_t filter_sum = 0;

/* Function prototypes */
static uint16_t Adc_Read(void);

/* Functions */
static uint16_t Adc_Read(void)
{
    /* Clear end of conversion flag */
    ADC2_ClearFlag();

    /* Start Conversion */
    ADC2_StartConversion();

    /* Wait until end of conversion flag is set */
    uint16_t start_time = Millis();
    while ((ADC2_GetFlagStatus() == RESET) && ((uint16_t)(Millis() - start_time) < 10))
    {
    }

    /* Clear end of conversion flag */
    ADC2_ClearFlag();

    /* Get converted value */
    return ADC2_GetConversionValue();
}

void Adc_Config(void)
{
    /*  Initialize I/O in Input Mode for ADC2 */
    GPIO_Init(VOLTAGE_PORT, VOLTAGE_PIN, GPIO_MODE_IN_FL_NO_IT);

    /* Init ADC2 peripheral */
    ADC2_Init(ADC2_CONVERSIONMODE_SINGLE, ADC2_CHANNEL_1, ADC2_PRESSEL_FCPU_D4, ADC2_EXTTRIG_TIM, DISABLE, ADC2_ALIGN_RIGHT, ADC2_SCHMITTTRIG_CHANNEL1, DISABLE);
    Delay_Ms(2);

    filter_sum = Adc_Read() * 16;
}

uint16_t Adc_Update(void)
{
    static uint16_t last_sample_time = 0;

    if ((uint16_t)(Millis() - last_sample_time) >= 10)
    {
        last_sample_time = Millis();
        filter_sum = filter_sum - (filter_sum / 16) + Adc_Read();
    }

    return filter_sum / 16;
}
