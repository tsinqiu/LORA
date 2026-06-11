#include "task.h"

#define STS30_ADDR 0x94U
#define LORA_SEND_PERIOD_MS 1000U		//1s∑¢ÀÕ“ª¥Œ

Interface State = STATE_TEMP_TX;
Interface Old_State = STATE_MAIN;
Task_Time_Adj Task_Time;
KEY_State KEY;
I2C_HandleTypeDef hi2c2;

uint8_t LoRa_TX_Buf[LORA_TEMP_FRAME_SIZE];
uint8_t LoRa_RX_Buf[LORA_TEMP_FRAME_SIZE];
uint16_t Time_Num;
uint8_t Key_Flag;

static int16_t Temp_Centi = 0;
static uint8_t Tx_Seq = 0;
static uint16_t Tx_Count = 0;

static void STS30_StartConversion(void);
static void STS30_Init(void);
static int16_t STS30_ReadTemperatureCenti(void);
static void FormatTemperature(char *buf, const char *prefix, int16_t temp_centi, uint8_t seq);

void BSP_Init(void)
{
    OLED_Init();
    STS30_Init();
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

    sprintf((char *)oled_buf_Line1, "Temp TX %05u", (unsigned int)Tx_Count);
    FormatTemperature((char *)oled_buf_Line2, "T:", Temp_Centi, Tx_Seq);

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

    Temp_Centi = STS30_ReadTemperatureCenti();
    frame_size = LORA_TEMP_BuildFrame(LoRa_TX_Buf, Temp_Centi, Tx_Seq);

    HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_RESET);
    LORA_Tx(LoRa_TX_Buf, frame_size);
    HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_SET);

    Tx_Seq++;
    Tx_Count++;
}

static void STS30_StartConversion(void)
{
    uint8_t cmd[2] = {0x24, 0x0B};
    HAL_I2C_Master_Transmit(&hi2c2, STS30_ADDR, cmd, 2, 10);
}

static void STS30_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_I2C2;
    PeriphClkInitStruct.I2c2ClockSelection = RCC_I2C2CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_11 | GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    __HAL_RCC_I2C2_CLK_ENABLE();

    hi2c2.Instance = I2C2;
    hi2c2.Init.Timing = 0x0090194B;
    hi2c2.Init.OwnAddress1 = 0;
    hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c2.Init.OwnAddress2 = 0;
    hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c2) != HAL_OK)
    {
        Error_Handler();
    }
    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        Error_Handler();
    }
    if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
    {
        Error_Handler();
    }

    STS30_StartConversion();
    HAL_Delay(20);
}

static int16_t STS30_ReadTemperatureCenti(void)
{
    uint8_t data_R[2] = {0x00, 0x00};
    uint16_t raw;
    int32_t temp;

    if(HAL_I2C_Master_Receive(&hi2c2, STS30_ADDR, data_R, 2, 10) != HAL_OK)
    {
        STS30_StartConversion();
        return Temp_Centi;
    }

    STS30_StartConversion();

    raw = (uint16_t)(((uint16_t)data_R[0] << 8) | data_R[1]);
    temp = ((int32_t)raw * 17500L) / 65535L - 4500L;
    return (int16_t)temp;
}

static void FormatTemperature(char *buf, const char *prefix, int16_t temp_centi, uint8_t seq)
{
    int16_t whole = temp_centi / 100;
    int16_t frac = temp_centi % 100;

    if(frac < 0) frac = (int16_t)-frac;
    sprintf(buf, "%s%d.%02dC #%03u", prefix, (int)whole, (int)frac, (unsigned int)seq);
}