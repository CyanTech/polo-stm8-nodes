/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "button.h"
#include "timer.h"

/* Defines */
#define BUTTON_PORT (GPIOB)
#define BUTTON_PIN (GPIO_PIN_0)

#define DEBOUNCE_TIME 20

/* Global variables */
static bool button_pressed = false;
static bool button_down = false;

/* Functions */
void Button_Config(void)
{
    /* Initialize I/O in Input Mode for Button */
    GPIO_Init(BUTTON_PORT, BUTTON_PIN, GPIO_MODE_IN_PU_NO_IT);
    Delay_Ms(DEBOUNCE_TIME);

    button_down = (GPIO_ReadInputPin(BUTTON_PORT, BUTTON_PIN) == RESET);
}

void Button_Update(void)
{
    static uint16_t last_poll_time = 0;
    static uint8_t debounce_count = 0;

    uint16_t now = Millis();
    if (now == last_poll_time)
    {
        return;
    }
    last_poll_time = now;

    bool pressed = (GPIO_ReadInputPin(BUTTON_PORT, BUTTON_PIN) == RESET);
    if (pressed == button_down)
    {
        debounce_count = 0;
    }
    else if (++debounce_count >= DEBOUNCE_TIME)
    {
        debounce_count = 0;

        button_down = pressed;
        if (button_down)
        {
            button_pressed = true;
        }
    }
}

bool Button_IsDown(void)
{
    return button_down;
}

bool Button_WasPressed(void)
{
    bool pressed = button_pressed;

    button_pressed = false;
    return pressed;
}
