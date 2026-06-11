#include "task.h"

#define LORA_SEND_PERIOD_MS 300U
#define HUMAN_DETECT_THRESHOLD 3800U

Interface State = STATE_LIGHT_TX;
Interface Old_State = STATE_MAIN;
Task_Time_Adj Task_Time;
KEY_State KEY;

uint8_t LoRa_TX_Buf[LORA_LIGHT_FRAME_SIZE];
uint8_t LoRa_RX_Buf[LORA_LIGHT_FRAME_SIZE];
uint16_t Time_Num;
uint8_t Key_Flag;

static uint16_t Light_Value = 0;
static uint16_t Human_Value = 0;
static uint8_t Human_Detected = 0;
static uint8_t Tx_Seq = 0;
static uint16_t Tx_Count = 0;

static void Sensor_Init(void);
static uint16_t ADC_ReadChannel(uint32_t adc_channel);

void BSP_Init(void)
{
    OLED_Init();
    Sensor_Init();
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

    sprintf((char *)oled_buf_Line1, "Frame:%05u", (unsigned int)Tx_Count);
    sprintf((char *)oled_buf_Line2, "Light:%04u", (unsigned int)Light_Value);

    OLED_ShowString(0, 0, oled_buf_Line1, 16);
    OLED_ShowString(0, 2, oled_buf_Line2, 16);
}

void KEY_Proc(void)
{
    /* Sender runs automatically. Keep this hook for the shared main loop. */
}

void LoRa_Proc(void)
{
    static uint32_t last_send_tick = 0;
    uint32_t now = HAL_GetTick();
    uint8_t frame_size;

    if((now - last_send_tick) < LORA_SEND_PERIOD_MS) return;
    last_send_tick = now;

    Light_Value = ADC_ReadChannel(ADC_CHANNEL_2);
    Human_Value = ADC_ReadChannel(ADC_CHANNEL_8);
    Human_Detected = (Human_Value >= HUMAN_DETECT_THRESHOLD) ? 1U : 0U;
    frame_size = LORA_LIGHT_BuildFrame(LoRa_TX_Buf, Light_Value, Human_Detected, Tx_Seq);

    HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_RESET);
    LORA_Tx(LoRa_TX_Buf, frame_size);
    HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_SET);

    Tx_Seq++;
    Tx_Count++;
}

static void Sensor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

static uint16_t ADC_ReadChannel(uint32_t adc_channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint16_t adc_value;

    sConfig.Channel = adc_channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
    if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    HAL_ADC_Start(&hadc);
    while(HAL_ADC_PollForConversion(&hadc, 200) != HAL_OK);
    adc_value = (uint16_t)HAL_ADC_GetValue(&hadc);
    HAL_ADC_Stop(&hadc);

    return adc_value;
}
