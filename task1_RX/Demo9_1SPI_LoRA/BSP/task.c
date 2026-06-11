#include "task.h"

Interface State = STATE_TEMP_RX;
Interface Old_State = STATE_MAIN;
Task_Time_Adj Task_Time;
KEY_State KEY;

uint8_t LoRa_TX_Buf[LORA_TEMP_FRAME_SIZE];
uint8_t LoRa_RX_Buf[LORA_TEMP_FRAME_SIZE];
uint16_t Time_Num;
uint8_t Key_Flag;

static int16_t Rx_Temp_Centi = 0;
static uint8_t Rx_Seq = 0;
static uint16_t Rx_Count = 0;
static uint16_t Rx_Bad_Count = 0;
static uint8_t Rx_Has_Data = 0;

static void FormatTemperature(char *buf, const char *prefix, int16_t temp_centi, uint8_t seq);

void BSP_Init(void)
{
    OLED_Init();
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
        sprintf((char *)oled_buf_Line1, "Temp RX %05u", (unsigned int)Rx_Count);
        FormatTemperature((char *)oled_buf_Line2, "T:", Rx_Temp_Centi, Rx_Seq);
    }
    else
    {
        sprintf((char *)oled_buf_Line1, "Temp RX Wait");
        sprintf((char *)oled_buf_Line2, "Bad:%05u", (unsigned int)Rx_Bad_Count);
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
    uint8_t lora_rx[LORA_TEMP_FRAME_SIZE] = {0};
    uint8_t lora_size = 0;
    int16_t temp_centi = 0;
    uint8_t seq = 0;

    if(LORA_Rx(lora_rx, &lora_size) == 0U) return;

    HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_RESET);

    if(LORA_TEMP_ParseFrame(lora_rx, lora_size, &temp_centi, &seq) != 0U)
    {
        Rx_Temp_Centi = temp_centi;
        Rx_Seq = seq;
        Rx_Count++;
        Rx_Has_Data = 1;
    }
    else
    {
        Rx_Bad_Count++;
    }

    HAL_Delay(20);
    HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_SET);
}

static void FormatTemperature(char *buf, const char *prefix, int16_t temp_centi, uint8_t seq)
{
    int16_t whole = temp_centi / 100;
    int16_t frac = temp_centi % 100;

    if(frac < 0) frac = (int16_t)-frac;
    sprintf(buf, "%s%d.%02dC #%03u", prefix, (int)whole, (int)frac, (unsigned int)seq);
}