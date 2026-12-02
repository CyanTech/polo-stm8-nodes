/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "adc.h"
#include "button.h"
#include "eeprom.h"
#include "stm8s.h"
#include "timer.h"
#include "watchdog.h"
#include <stdbool.h>

/* Typedefs */
typedef enum
{
    IDLE,
    NUKE_WAIT,
    NUKE_MANU,
    NUKE_AUTO,
    RESTORE_WAIT,
    RECORD_NUKE,
    RECORD_SUCCESS,
    RECORD_FAILURE,
} NukeState;

/* Defines */
#define BRIDGES_PORT (GPIOC)
#define BRIDGE1_PIN (GPIO_PIN_1)
#define BRIDGE2_PIN (GPIO_PIN_2)
#define LED_PORT (GPIOC)
#define LED_PIN (GPIO_PIN_3)

#define NUKE_DELAY 30000
#define RESTORE_DELAY 10000
#define VOLTAGE_MIN 617     /* 12 V */
#define VOLTAGE_RESTORE 694 /* 13.5 V */

/* Function prototypes */
static void GPIO_Config(void);
static void Set_Nuke(bool nuke);
static void Blink(uint16_t delay);

/* Functions */
void main(void)
{
    /* Local variables */
    uint16_t eeprom_nuke = Eeprom_Read();
    bool nuke = (eeprom_nuke != 0);
    uint16_t operate_time = 0;
    NukeState state = IDLE;
    NukeState next_state = IDLE;
    uint16_t voltage = 0;

    /* Configurations */
    Timer_Config();
    GPIO_Config();
    Button_Config();
    Adc_Config();
    Watchdog_Config();

    voltage = Adc_Update();
    if (nuke)
    {
        Set_Nuke(true);
        state = NUKE_MANU;
    }
    else if (voltage < VOLTAGE_MIN)
    {
        Set_Nuke(true);
        state = NUKE_AUTO;
    }
    else
    {
        Set_Nuke(false);
        state = IDLE;
    }

    while (1)
    {
        Watchdog_Reload();
        Button_Update();
        voltage = Adc_Update();

        switch (state)
        {
        case IDLE:
            if (Button_WasPressed())
            {
                Set_Nuke(true);
                next_state = NUKE_MANU;

                nuke = true;
                state = RECORD_NUKE;
            }
            else if (voltage < VOLTAGE_MIN)
            {
                operate_time = Millis();
                state = NUKE_WAIT;
            }
            break;

        case NUKE_WAIT:
            if (Button_WasPressed())
            {
                Set_Nuke(true);
                next_state = NUKE_MANU;

                nuke = true;
                state = RECORD_NUKE;
            }
            else if (voltage < VOLTAGE_MIN)
            {
                if ((uint16_t)(Millis() - operate_time) >= NUKE_DELAY)
                {
                    Set_Nuke(true);
                    state = NUKE_AUTO;
                }
            }
            else
            {
                state = IDLE;
            }
            break;

        case NUKE_MANU:
            Blink(500);

            if (Button_WasPressed())
            {
                if (voltage >= VOLTAGE_MIN)
                {
                    Set_Nuke(false);
                    next_state = IDLE;
                }
                else
                {
                    next_state = NUKE_AUTO;
                }

                nuke = false;
                state = RECORD_NUKE;
            }
            break;

        case NUKE_AUTO:
            Blink(250);

            if (Button_WasPressed() && (voltage >= VOLTAGE_MIN))
            {
                Set_Nuke(false);
                next_state = IDLE;

                nuke = false;
                state = RECORD_NUKE;
            }
            else if (voltage >= VOLTAGE_RESTORE)
            {
                operate_time = Millis();
                state = RESTORE_WAIT;
            }
            break;

        case RESTORE_WAIT:
            Blink(250);

            if (Button_WasPressed() && (voltage >= VOLTAGE_MIN))
            {
                Set_Nuke(false);
                next_state = IDLE;

                nuke = false;
                state = RECORD_NUKE;
            }
            else if (voltage >= VOLTAGE_RESTORE)
            {
                if ((uint16_t)(Millis() - operate_time) >= RESTORE_DELAY)
                {
                    Set_Nuke(false);
                    state = IDLE;
                }
            }
            else
            {
                state = NUKE_AUTO;
            }
            break;

        case RECORD_NUKE:
            if ((eeprom_nuke == (uint16_t)nuke) || (Eeprom_Write(nuke)))
            {
                state = RECORD_SUCCESS;
            }
            else
            {
                state = RECORD_FAILURE;
            }
            operate_time = Millis();
            break;

        case RECORD_SUCCESS:
            if ((uint16_t)(Millis() - operate_time) < 1000)
            {
                Blink(125);
            }
            else
            {
                GPIO_WriteLow(LED_PORT, LED_PIN);
                eeprom_nuke = (uint16_t)nuke;
                state = next_state;
            }
            break;

        case RECORD_FAILURE:
            if ((uint16_t)(Millis() - operate_time) < 1000)
            {
                GPIO_WriteHigh(LED_PORT, LED_PIN);
            }
            else
            {
                GPIO_WriteLow(LED_PORT, LED_PIN);
                eeprom_nuke = EEPROM_INVALID;
                state = next_state;
            }
            break;
        }
    }
}

static void GPIO_Config(void)
{
    /* Initialize I/O in Output Mode for unused pins */
    GPIO_Init(GPIOA, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOB, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOC, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOD, (GPIO_Pin_TypeDef)(GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_7), GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOE, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOF, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOG, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Input Mode for UART */
    GPIO_Init(GPIOD, (GPIO_Pin_TypeDef)(GPIO_PIN_5 | GPIO_PIN_6), GPIO_MODE_IN_PU_NO_IT);

    /* Initialize I/O in Output Mode for LED */
    GPIO_Init(LED_PORT, LED_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Output Mode for H-bridge */
    GPIO_Init(BRIDGES_PORT, BRIDGE1_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(BRIDGES_PORT, BRIDGE2_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
}

static void Set_Nuke(bool nuke)
{
    if (nuke)
    {
        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(110);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(10);
    }
    else
    {
        GPIO_WriteLow(LED_PORT, LED_PIN);

        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE2_PIN);
        Delay_Ms(110);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE2_PIN);
        Delay_Ms(10);
    }
}

static void Blink(uint16_t delay)
{
    static uint16_t last_blink_time = 0;

    if ((uint16_t)(Millis() - last_blink_time) < delay)
    {
        return;
    }
    last_blink_time = Millis();

    GPIO_WriteReverse(LED_PORT, LED_PIN);
}
