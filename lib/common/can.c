/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2025-2026 Kevin Heusdain */

/* Includes */
#include "can.h"

/* Defines */
#define CAN_PORT (GPIOG)
#define CAN_RX_PIN (GPIO_PIN_1)
#define CAN_TX_PIN (GPIO_PIN_0)
#define SILENT_PORT (GPIOC)
#define SILENT_PIN (GPIO_PIN_5)

/* Functions */
void Can_Config(void)
{
    /* Initialize I/O in Input/Output Mode for CAN */
    GPIO_Init(CAN_PORT, CAN_RX_PIN, GPIO_MODE_IN_PU_NO_IT);
    GPIO_Init(CAN_PORT, CAN_TX_PIN, GPIO_MODE_OUT_PP_HIGH_FAST);

    /* Initialize I/O in Output Mode for SILENT */
    GPIO_Init(SILENT_PORT, SILENT_PIN, GPIO_MODE_OUT_PP_HIGH_SLOW);
}

bool Can_Start(CAN_Mode_TypeDef mode)
{
    GPIO_WriteHigh(SILENT_PORT, SILENT_PIN);

    /* CAN register init */
    CAN_DeInit();

    /* CAN init */
    CAN_InitStatus_TypeDef status = CAN_Init(CAN_MasterCtrl_NoAutoReTx, mode, CAN_SynJumpWidth_3TimeQuantum, CAN_BitSeg1_12TimeQuantum, CAN_BitSeg2_3TimeQuantum, 2);

    /* CAN filter init */
    CAN_FilterInit(CAN_FilterNumber_0, ENABLE, CAN_FilterMode_IdMask, CAN_FilterScale_32Bit, 0, 0, 0, 0, 0, 0, 0, 0);

    if ((status == CAN_InitStatus_Success) && (mode == CAN_Mode_Normal))
    {
        GPIO_WriteLow(SILENT_PORT, SILENT_PIN);
    }

    return (status == CAN_InitStatus_Success);
}
