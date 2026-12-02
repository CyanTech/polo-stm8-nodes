/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "button.h"
#include "eeprom.h"
#include "stm8s.h"
#include "timer.h"
#include "watchdog.h"

/* Typedefs */
typedef enum
{
    IDLE,
    HORN_MANU,
    HORN_AUTO,
    RECORD_IDLE,
    RECORD_HORN,
    RECORD_SUCCESS,
    RECORD_FAILURE
} HornState;

/* Defines */
#define LED_PORT (GPIOC)
#define LED_PIN (GPIO_PIN_2)
#define MOSFET_PORT (GPIOC)
#define MOSFET_PIN (GPIO_PIN_1)

#define HORN_TIME_MIN 500
#define HORN_TIME_MAX 5000

/* Function prototypes */
static void GPIO_Config(void);
static void Horn_On(void);
static void Horn_Off(void);
static void Blink(uint16_t delay);

/* Functions */
void main(void)
{
    /* Local variables */
    uint16_t eeprom_horn_time = Eeprom_Read();
    uint16_t horn_time = eeprom_horn_time;
    uint16_t operate_time = 0;
    HornState state = IDLE;

    /* Configurations */
    Timer_Config();
    GPIO_Config();
    Button_Config();
    Watchdog_Config();

    if (Button_IsDown() || (horn_time < HORN_TIME_MIN) || (horn_time > HORN_TIME_MAX))
    {
        state = RECORD_IDLE;
    }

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
                Horn_On();
                operate_time = Millis();
                state = HORN_MANU;
            }
            break;

        case HORN_MANU:
            if ((uint16_t)(Millis() - operate_time) < HORN_TIME_MIN)
            {
                if (!Button_IsDown())
                {
                    state = HORN_AUTO;
                }
            }
            else if (!Button_IsDown())
            {
                Horn_Off();
                state = IDLE;
            }
            break;

        case HORN_AUTO:
            if (Button_WasPressed())
            {
                Horn_Off();
                state = IDLE;
            }
            else if ((uint16_t)(Millis() - operate_time) >= horn_time)
            {
                Horn_Off();
                state = IDLE;
            }
            break;

        case RECORD_IDLE:
            Blink(500);

            if (Button_WasPressed())
            {
                Horn_On();
                operate_time = Millis();
                state = RECORD_HORN;
            }
            break;

        case RECORD_HORN:
            horn_time = Millis() - operate_time;

            if (!Button_IsDown() || (horn_time > HORN_TIME_MAX))
            {
                Horn_Off();

                if ((horn_time >= HORN_TIME_MIN) && (horn_time <= HORN_TIME_MAX) && ((eeprom_horn_time == horn_time) || (Eeprom_Write(horn_time))))
                {
                    state = RECORD_SUCCESS;
                }
                else
                {
                    state = RECORD_FAILURE;
                }
                operate_time = Millis();
            }
            break;

        case RECORD_SUCCESS:
            if ((uint16_t)(Millis() - operate_time) < 1000)
            {
                Blink(125);
            }
            else
            {
                GPIO_WriteLow(LED_PORT, LED_PIN);
                eeprom_horn_time = horn_time;
                state = IDLE;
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
                if ((horn_time < HORN_TIME_MIN) || (horn_time > HORN_TIME_MAX))
                {
                    if ((eeprom_horn_time >= HORN_TIME_MIN) && (eeprom_horn_time <= HORN_TIME_MAX))
                    {
                        horn_time = eeprom_horn_time;
                    }
                    else
                    {
                        horn_time = 0;
                    }
                }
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
    GPIO_Init(LED_PORT, LED_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Output Mode for MOSFET */
    GPIO_Init(MOSFET_PORT, MOSFET_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
}

static void Horn_On(void)
{
    GPIO_WriteHigh(LED_PORT, LED_PIN);
    GPIO_WriteHigh(MOSFET_PORT, MOSFET_PIN);
}

static void Horn_Off(void)
{
    GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
    GPIO_WriteLow(LED_PORT, LED_PIN);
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
