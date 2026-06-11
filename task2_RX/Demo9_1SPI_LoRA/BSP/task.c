#include "task.h"

Interface State = STATE_LIGHT_RX;
Interface Old_State = STATE_MAIN;
Task_Time_Adj Task_Time;
KEY_State KEY;

uint8_t LoRa_TX_Buf[LORA_LIGHT_FRAME_SIZE];
uint8_t LoRa_RX_Buf[LORA_LIGHT_FRAME_SIZE];
uint16_t Time_Num;
uint8_t Key_Flag;

static uint16_t Rx_Light_Value = 0;
static uint8_t Rx_Human_Detected = 0;
static uint8_t Rx_Seq = 0;
static uint16_t Rx_Count = 0;
static uint16_t Rx_Bad_Count = 0;
static uint8_t Rx_Has_Data = 0;

void BSP_Init(void)
{
    OLED_Init();
    HAL_GPIO_WritePin(AL3_GPIO_Port, AL3_Pin, GPIO_PIN_SET);
    BSP_RADIO_Init();
    LORA_Init();
}

void OLED_Proc(void)
{
    uint8_t oled_buf_Line1[20] = {0};
    uint8_t oled_buf_Line2[20] = {0};

    if(Task_Time.Oled_Time < OLED_TIME) return;
    Task_Time.Oled_Time = 0;

    if(Old_State != State)
    {
        Old_State = State;
        OLED_Clear();
    }

    if(Rx_Has_Data != 0U)
    {
        sprintf((char *)oled_buf_Line1, "Frame:%05u", (unsigned int)Rx_Count);
        sprintf((char *)oled_buf_Line2, "Light:%04u", (unsigned int)Rx_Light_Value);
    }
    else
    {
        sprintf((char *)oled_buf_Line1, "Frame:WAIT");
        sprintf((char *)oled_buf_Line2, "Light:---- B%03u", (unsigned int)Rx_Bad_Count);
    }

    OLED_ShowString(0, 0, oled_buf_Line1, 16);
    OLED_ShowString(0, 2, oled_buf_Line2, 16);
}

void KEY_Proc(void)
{
    /* Receiver runs automatically. Keep this hook for the shared main loop. */
}

void LoRa_Proc(void)
{
    uint8_t lora_rx[LORA_LIGHT_FRAME_SIZE] = {0};
    uint8_t lora_size = 0;
    uint16_t light_value = 0;
    uint8_t human_detected = 0;
    uint8_t seq = 0;

    if(LORA_Rx(lora_rx, &lora_size) == 0U) return;

    HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_RESET);

    if(LORA_LIGHT_ParseFrame(lora_rx, lora_size, &light_value, &human_detected, &seq) != 0U)
    {
        Rx_Light_Value = light_value;
        Rx_Human_Detected = human_detected;
        Rx_Seq = seq;
        Rx_Count++;
        Rx_Has_Data = 1;

        if(Rx_Human_Detected != 0U)
        {
            HAL_GPIO_WritePin(AL3_GPIO_Port, AL3_Pin, GPIO_PIN_RESET);
        }
        else
        {
            HAL_GPIO_WritePin(AL3_GPIO_Port, AL3_Pin, GPIO_PIN_SET);
        }
    }
    else
    {
        Rx_Bad_Count++;
    }

    HAL_Delay(20);
    HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_SET);
}
