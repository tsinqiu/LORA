#ifndef __TASK_H
#define __TASK_H

#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "oled.h"
#include "stdio.h"
#include "lora.h"
#include "lora_temp_protocol.h"

#define OLED_TIME 200
#define KEY_TIME 10

#define ASW_None 0x00
#define ASW1 0x01
#define ASW2 0x02

typedef enum
{
    STATE_MAIN = 0,
    STATE_LIGHT_TX
} Interface;

extern Interface State;

typedef struct
{
    uint8_t Key_Time;
    uint8_t Oled_Time;
} Task_Time_Adj;

extern Task_Time_Adj Task_Time;

typedef struct
{
    uint8_t KEY_down;
    uint8_t KEY_up;
    uint8_t KEY_old;
} KEY_State;

extern uint16_t Time_Num;

void BSP_Init(void);
void OLED_Proc(void);
void KEY_Proc(void);
void LoRa_Proc(void);

#endif
