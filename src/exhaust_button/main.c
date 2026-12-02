/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "button.h"
#include "can.h"
#include "eeprom.h"
#include "obd.h"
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
} ExhaustState;

/* Defines */
#define LEDS_PORT (GPIOC)
#define LED1_PIN (GPIO_PIN_2)
#define LED2_PIN (GPIO_PIN_3)
#define MOSFET_PORT (GPIOC)
#define MOSFET_PIN (GPIO_PIN_1)

/* HSI trim, measured for this particular chip only: the bit rate seen by a CAN logger
   (CL2000, 2026-10-25) moved from -1.03 % to +0.27 % of 500 kbit/s. Measure again for another board. */
#define HSI_TRIM (CLK_HSITRIMVALUE_7)

#define CLOSE_DELAY 3000
#define PEDAL_OPEN 141  /* 65% -> (51.55 + (188.68 - 51.55) * 65 / 100 ) = 140.6845 */
#define PEDAL_CLOSE 120 /* 50% -> (51.55 + (188.68 - 51.55) * 50 / 100 ) = 120.115 */
#define RPM_OPEN 7200   /* 1800 -> 1800 * 4 = 7200 */
#define RPM_CLOSE 6000  /* 1500 -> 1500 * 4 = 6000 */
#define SPEED_OPEN 10   /* 10 -> 10 * 1 = 10 */
#define SPEED_CLOSE 5   /* 5 -> 5 * 1 = 5 */
#define TEMP_OPEN 100   /* 60 -> 60 + 40 = 100 */
#define TEMP_CLOSE 95   /* 55 -> 55 + 40 = 95 */

/* Function prototypes */
static void GPIO_Config(void);
static void Set_Leds(uint8_t mode);
static bool Set_Exhaust(uint8_t mode);
static void Update_Exhaust(void);
static void Blink(uint8_t mode);

/* Functions */
void main(void)
{
    /* Local variables */
    uint16_t eeprom_mode = Eeprom_Read();
    uint8_t mode = (uint8_t)eeprom_mode;
    uint16_t operate_time = 0;
    ExhaustState state = IDLE;

    /* Configurations */
    Timer_Config();
    CLK_AdjustHSICalibrationValue(HSI_TRIM);
    GPIO_Config();
    Button_Config();
    Can_Config();
    Watchdog_Config();

    if (!Set_Exhaust(mode) && (mode == 1))
    {
        mode = 0;
        Set_Exhaust(mode);
    }

    /* Infinite loop */
    while (1)
    {
        Watchdog_Reload();
        Button_Update();

        if (mode == 1)
        {
            Obd_Update();
            Update_Exhaust();
        }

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

            if (!Set_Exhaust(mode) && (mode == 1))
            {
                mode = 2;
                Set_Exhaust(mode);
            }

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
    GPIO_Init(GPIOC, (GPIO_Pin_TypeDef)(GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_6 | GPIO_PIN_7), GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOD, (GPIO_Pin_TypeDef)(GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_7), GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOE, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOF, GPIO_PIN_ALL, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(GPIOG, (GPIO_Pin_TypeDef)(GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7), GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Input Mode for UART */
    GPIO_Init(GPIOD, (GPIO_Pin_TypeDef)(GPIO_PIN_5 | GPIO_PIN_6), GPIO_MODE_IN_PU_NO_IT);

    /* Initialize I/O in Output Mode for LED */
    GPIO_Init(LEDS_PORT, LED1_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
    GPIO_Init(LEDS_PORT, LED2_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);

    /* Initialize I/O in Output Mode for MOSFET */
    GPIO_Init(MOSFET_PORT, MOSFET_PIN, GPIO_MODE_OUT_PP_LOW_SLOW);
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

static bool Set_Exhaust(uint8_t mode)
{
    bool can_ok;

    Set_Leds(mode);

    switch (mode)
    {
    case 1:
        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
        can_ok = Obd_Start();
        break;

    case 2:
        GPIO_WriteHigh(MOSFET_PORT, MOSFET_PIN);
        can_ok = Can_Start(CAN_Mode_Silent);
        break;

    default:
        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
        can_ok = Can_Start(CAN_Mode_Silent);
        break;
    }

    return can_ok;
}

static void Update_Exhaust(void)
{
    static uint16_t close_time = 0;

    uint16_t coolant_temperature = Obd_GetCoolantTemperature();
    uint16_t engine_speed = Obd_GetEngineSpeed();
    uint16_t pedal_position = Obd_GetPedalPosition();
    uint16_t vehicle_speed = Obd_GetVehicleSpeed();

    if ((coolant_temperature == OBD_INVALID) || (engine_speed == OBD_INVALID) || (pedal_position == OBD_INVALID) || (vehicle_speed == OBD_INVALID))
    {
        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
    }
    else if ((coolant_temperature < TEMP_CLOSE) || (vehicle_speed < SPEED_CLOSE))
    {
        GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
    }
    else if ((coolant_temperature >= TEMP_OPEN) && (engine_speed >= RPM_OPEN) && (pedal_position >= PEDAL_OPEN) && (vehicle_speed >= SPEED_OPEN))
    {
        GPIO_WriteHigh(MOSFET_PORT, MOSFET_PIN);
        close_time = Millis();
    }
    else if ((engine_speed < RPM_CLOSE) || (pedal_position < PEDAL_CLOSE))
    {
        if ((uint16_t)(Millis() - close_time) >= CLOSE_DELAY)
        {
            GPIO_WriteLow(MOSFET_PORT, MOSFET_PIN);
        }
    }
    else
    {
        close_time = Millis();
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
