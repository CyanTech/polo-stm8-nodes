/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "can.h"
#include "obd.h"
#include "timer.h"

/* Defines */
#define REQUEST_ID 0x7E0
#define RESPONSE_ID 0x7E8
#define COOLANT_TEMPERATURE_PID 0x05
#define ENGINE_SPEED_PID 0x0C
#define PEDAL_POSITION_PID 0x49
#define VEHICLE_SPEED_PID 0x0D

#define REQUEST_TIME 50
#define VALID_TIME 500
#define MUTE_TIME 5000

/* Global variables */
static uint16_t coolant_temperature = OBD_INVALID;
static uint16_t engine_speed = OBD_INVALID;
static uint16_t pedal_position = OBD_INVALID;
static uint16_t vehicle_speed = OBD_INVALID;
static uint16_t last_mute_time = 0;
static bool muted = false;

/* Function prototypes */
static void Obd_Mute(void);
static uint16_t Obd_Expire(uint16_t value, uint16_t time);

/* Functions */
bool Obd_Start(void)
{
    coolant_temperature = OBD_INVALID;
    engine_speed = OBD_INVALID;
    pedal_position = OBD_INVALID;
    vehicle_speed = OBD_INVALID;
    last_mute_time = Millis();
    muted = true;

    return Can_Start(CAN_Mode_Silent);
}

static void Obd_Mute(void)
{
    last_mute_time = Millis();
    if (!muted)
    {
        Can_Start(CAN_Mode_Silent);
        muted = true;
    }
}

static uint16_t Obd_Expire(uint16_t value, uint16_t time)
{
    if ((value != OBD_INVALID) && ((uint16_t)(Millis() - time) >= VALID_TIME))
    {
        return OBD_INVALID;
    }

    return value;
}

void Obd_Update(void)
{
    static uint16_t last_request_time = 0;
    static uint16_t coolant_temperature_time = 0;
    static uint16_t engine_speed_time = 0;
    static uint16_t pedal_position_time = 0;
    static uint16_t vehicle_speed_time = 0;
    static uint8_t request[8] = {0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const uint8_t pids[] = {COOLANT_TEMPERATURE_PID, ENGINE_SPEED_PID, PEDAL_POSITION_PID, VEHICLE_SPEED_PID};
    static uint8_t pid_index = 0;

    if (CAN_MessagePending() != CAN_NbrPendingMessage_0)
    {
        CAN_Receive();

        if (CAN_GetReceivedId() != RESPONSE_ID)
        {
            Obd_Mute();
        }
        else if (CAN_GetReceivedData(1) == 0x41)
        {
            switch (CAN_GetReceivedData(2))
            {
            case COOLANT_TEMPERATURE_PID:
                coolant_temperature_time = Millis();
                coolant_temperature = CAN_GetReceivedData(3);
                break;

            case ENGINE_SPEED_PID:
                engine_speed_time = Millis();
                engine_speed = ((uint16_t)CAN_GetReceivedData(3) << 8) | CAN_GetReceivedData(4);
                break;

            case PEDAL_POSITION_PID:
                pedal_position_time = Millis();
                pedal_position = CAN_GetReceivedData(3);
                break;

            case VEHICLE_SPEED_PID:
                vehicle_speed_time = Millis();
                vehicle_speed = CAN_GetReceivedData(3);
                break;

            default:
                Obd_Mute();
                break;
            }
        }
        else if ((CAN_GetReceivedData(1) != 0x7F) || (CAN_GetReceivedData(2) != 0x01))
        {
            Obd_Mute();
        }
    }

    if (muted && ((uint16_t)(Millis() - last_mute_time) >= MUTE_TIME))
    {
        if (Can_Start(CAN_Mode_Normal))
        {
            muted = false;
        }
        else
        {
            last_mute_time = Millis();
        }
    }

    if ((!muted) && ((uint16_t)(Millis() - last_request_time) >= REQUEST_TIME))
    {
        last_request_time = Millis();
        request[2] = pids[pid_index];
        CAN_Transmit(REQUEST_ID, CAN_Id_Standard, CAN_RTR_Data, 8, request);

        pid_index++;
        if (pid_index >= sizeof(pids))
        {
            pid_index = 0;
        }
    }

    coolant_temperature = Obd_Expire(coolant_temperature, coolant_temperature_time);
    engine_speed = Obd_Expire(engine_speed, engine_speed_time);
    pedal_position = Obd_Expire(pedal_position, pedal_position_time);
    vehicle_speed = Obd_Expire(vehicle_speed, vehicle_speed_time);
}

uint16_t Obd_GetCoolantTemperature(void)
{
    return coolant_temperature;
}

uint16_t Obd_GetEngineSpeed(void)
{
    return engine_speed;
}

uint16_t Obd_GetPedalPosition(void)
{
    return pedal_position;
}

uint16_t Obd_GetVehicleSpeed(void)
{
    return vehicle_speed;
}
