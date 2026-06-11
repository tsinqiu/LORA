#include "task.h"

Interface State = STATE_TASK3_RX;
Interface Old_State = STATE_MAIN;
Task_Time_Adj Task_Time;
KEY_State KEY;

uint8_t LoRa_TX_Buf[LORA_TASK3_MAX_FRAME_SIZE];
uint8_t LoRa_RX_Buf[LORA_TASK3_MAX_FRAME_SIZE];
uint16_t Time_Num;
uint8_t Key_Flag;

static int16_t Rx_Temp_Centi = 0;
static uint16_t Tx_Light_Value = 0;
static uint8_t Tx_Light_Seq = 0;
static uint8_t Last_Tx_Light_Seq = 0;
static uint16_t Rx_Bad_Count = 0;
static uint8_t Rx_Has_Temp = 0;

static void Sensor_Init(void);
static uint16_t ADC_ReadChannel(uint32_t adc_channel);
static void FormatTemperature(char *buf, int16_t temp_centi);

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

    if(Rx_Has_Temp != 0U)
    {
        FormatTemperature((char *)oled_buf_Line1, Rx_Temp_Centi);
        sprintf((char *)oled_buf_Line2, "L:%04u #%03u  ", (unsigned int)Tx_Light_Value,
                (unsigned int)Last_Tx_Light_Seq);
    }
    else
    {
        sprintf((char *)oled_buf_Line1, "T:---- WAIT   ");
        sprintf((char *)oled_buf_Line2, "L:%04u B%03u  ", (unsigned int)Tx_Light_Value,
                (unsigned int)Rx_Bad_Count);
    }

    OLED_ShowString(0, 0, oled_buf_Line1, 16);
    OLED_ShowString(0, 2, oled_buf_Line2, 16);
}

void KEY_Proc(void)
{
    /* Task3 RX runs automatically. Keep this hook for the shared main loop. */
}

void LoRa_Proc(void)
{
    uint8_t lora_rx[LORA_TASK3_MAX_FRAME_SIZE] = {0};
    uint8_t lora_size = 0;
    int16_t temp_centi = 0;
    uint8_t seq = 0;
    uint8_t frame_size;

    if(LORA_Rx(lora_rx, &lora_size) == 0U) return;

    HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_RESET);

    if(LORA_TEMP_ParseFrame(lora_rx, lora_size, &temp_centi, &seq) != 0U)
    {
        Rx_Temp_Centi = temp_centi;
        Rx_Has_Temp = 1;

        Tx_Light_Value = ADC_ReadChannel(ADC_CHANNEL_2);
        frame_size = LORA_LIGHT_BuildFrame(LoRa_TX_Buf, Tx_Light_Value, Tx_Light_Seq);
        Last_Tx_Light_Seq = Tx_Light_Seq;

        HAL_Delay(30);
        HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_RESET);
        LORA_Tx(LoRa_TX_Buf, frame_size);
        HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_SET);

        Tx_Light_Seq++;
    }
    else
    {
        Rx_Bad_Count++;
    }

    HAL_Delay(20);
    HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_SET);
}

static void Sensor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

static uint16_t ADC_ReadChannel(uint32_t adc_channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint32_t adc_sum = 0;
    uint8_t i;

    HAL_ADC_Stop(&hadc);
    sConfig.Channel = adc_channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
    if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    HAL_ADC_Start(&hadc);
    while(HAL_ADC_PollForConversion(&hadc, 200) != HAL_OK);
    (void)HAL_ADC_GetValue(&hadc);
    HAL_ADC_Stop(&hadc);

    for(i = 0; i < 4U; i++)
    {
        HAL_ADC_Start(&hadc);
        while(HAL_ADC_PollForConversion(&hadc, 200) != HAL_OK);
        adc_sum += HAL_ADC_GetValue(&hadc);
        HAL_ADC_Stop(&hadc);
    }

    return (uint16_t)(adc_sum / 4U);
}

static void FormatTemperature(char *buf, int16_t temp_centi)
{
    int16_t whole = temp_centi / 100;
    int16_t frac = temp_centi % 100;

    if(frac < 0) frac = (int16_t)-frac;
    sprintf(buf, "T:%d.%02dC       ", (int)whole, (int)frac);
}
