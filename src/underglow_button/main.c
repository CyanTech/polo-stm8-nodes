/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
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
    RECORD_WAIT,
    CHANGE_MODE,
    RECORD_MODE,
    RECORD_SUCCESS,
    RECORD_FAILURE,
} UnderglowState;

/* Defines */
#define BRIDGES_PORT (GPIOC)
#define BRIDGE1_PIN (GPIO_PIN_1)
#define BRIDGE2_PIN (GPIO_PIN_2)
#define LEDS_PORT (GPIOC)
#define LED1_PIN (GPIO_PIN_3)
#define LED2_PIN (GPIO_PIN_4)
#define MOSFET_PORT (GPIOD)
#define MOSFET_PIN (GPIO_PIN_0)

/* Function prototypes */
static void GPIO_Config(void);
static void Set_Leds(uint8_t mode);
static void Set_Underglow(uint8_t mode);
static void Blink(uint8_t mode);

/* Functions */
void main(void)
{
    /* Local variables */
    uint16_t eeprom_mode = Eeprom_Read();
    uint8_t mode = (uint8_t)eeprom_mode;
    uint16_t operate_time = 0;
    UnderglowState state = IDLE;

    /* Configurations */
    Timer_Config();
    GPIO_Config();
    Button_Config();
    Watchdog_Config();

    Set_Underglow(mode);

    /* Infinite loop */
    while (1)
    {
        Watchdog_Reload();
        Button_Update();

        switch (state)
        {
        case IDLE:
            if (Button_WasPressed())
            {
                operate_time = Millis();
                state = RECORD_WAIT;
            }
            break;

        case RECORD_WAIT:
            if (Button_IsDown())
            {
                if ((uint16_t)(Millis() - operate_time) >= 3000)
                {
                    state = RECORD_MODE;
                }
            }
            else
            {
                state = CHANGE_MODE;
            }
            break;

        case CHANGE_MODE:
            if (mode < 2)
            {
                mode++;
            }
            else
            {
                mode = 0;
            }
            Set_Underglow(mode);
            state = IDLE;
            break;

        case RECORD_MODE:
            if ((mode <= 2) && ((eeprom_mode == (uint16_t)mode) || (Eeprom_Write(mode))))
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
                Blink(mode);
            }
            else
            {
                Set_Leds(mode);
                eeprom_mode = (uint16_t)mode;
                state = IDLE;
            }
            break;

        case RECORD_FAILURE:
            if ((uint16_t)(Millis() - operate_time) < 1000)
            {
                Blink((uint8_t)EEPROM_INVALID);
            }
            else
            {
                Set_Leds(mode);
                eeprom_mode = EEPROM_INVALID;
                state = IDLE;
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
    GPIO_Init(LEDS_PORT, LED1_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(LEDS_PORT, LED2_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Output Mode for MOSFET */
    GPIO_Init(MOSFET_PORT, MOSFET_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Output Mode for H-bridge */
    GPIO_Init(BRIDGES_PORT, BRIDGE1_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(BRIDGES_PORT, BRIDGE2_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
}

static void Set_Leds(uint8_t mode)
{
    switch (mode)
    {
    case 0:
        GPIO_WriteLow(LEDS_PORT, LED1_PIN);
        GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        break;

    case 1:
        GPIO_WriteHigh(LEDS_PORT, LED1_PIN);
        GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        break;

    case 2:
        GPIO_WriteHigh(LEDS_PORT, LED1_PIN);
        GPIO_WriteHigh(LEDS_PORT, LED2_PIN);
        break;

    default:
        GPIO_WriteLow(LEDS_PORT, LED1_PIN);
        GPIO_WriteHigh(LEDS_PORT, LED2_PIN);
        break;
    }
}

static void Set_Underglow(uint8_t mode)
{
    Set_Leds(mode);

    switch (mode)
    {
    case 1:
        GPIO_WriteHigh(MOSFET_PORT, MOSFET_PIN);
        Delay_Ms(10);
        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(50);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(10);

        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
        Delay_Ms(10);
        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(50);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(10);
        break;

    case 2:
        GPIO_WriteHigh(MOSFET_PORT, MOSFET_PIN);
        Delay_Ms(10);
        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE2_PIN);
        Delay_Ms(50);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE2_PIN);
        Delay_Ms(10);

        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
        Delay_Ms(10);
        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(50);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE1_PIN);
        Delay_Ms(10);
        break;

    default:
        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
        Delay_Ms(10);
        GPIO_WriteHigh(BRIDGES_PORT, BRIDGE2_PIN);
        Delay_Ms(50);
        GPIO_WriteLow(BRIDGES_PORT, BRIDGE2_PIN);
        Delay_Ms(10);
        break;
    }
}

static void Blink(uint8_t mode)
{
    static uint16_t last_blink_time = 0;
    static bool on = false;

    if ((uint16_t)(Millis() - last_blink_time) < 125)
    {
        return;
    }
    last_blink_time = Millis();
    on = !on;

    switch (mode)
    {
    case 0:
        if (on)
        {
            GPIO_WriteHigh(LEDS_PORT, LED1_PIN);
            GPIO_WriteHigh(LEDS_PORT, LED2_PIN);
        }
        else
        {
            GPIO_WriteLow(LEDS_PORT, LED1_PIN);
            GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        }
        break;

    case 1:
        if (on)
        {
            GPIO_WriteHigh(LEDS_PORT, LED1_PIN);
            GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        }
        else
        {
            GPIO_WriteLow(LEDS_PORT, LED1_PIN);
            GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        }
        break;

    case 2:
        if (on)
        {
            GPIO_WriteLow(LEDS_PORT, LED1_PIN);
            GPIO_WriteHigh(LEDS_PORT, LED2_PIN);
        }
        else
        {
            GPIO_WriteLow(LEDS_PORT, LED1_PIN);
            GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        }
        break;

    default:
        if (on)
        {
            GPIO_WriteHigh(LEDS_PORT, LED1_PIN);
            GPIO_WriteLow(LEDS_PORT, LED2_PIN);
        }
        else
        {
            GPIO_WriteLow(LEDS_PORT, LED1_PIN);
            GPIO_WriteHigh(LEDS_PORT, LED2_PIN);
        }
        break;
    }
}
