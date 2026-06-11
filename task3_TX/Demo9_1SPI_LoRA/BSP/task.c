#include "task.h"

#define STS30_DEFAULT_ADDR 0x94U
#define LORA_SEND_PERIOD_MS 1000U

Interface State = STATE_TASK3_TX;
Interface Old_State = STATE_MAIN;
Task_Time_Adj Task_Time;
KEY_State KEY;
I2C_HandleTypeDef hi2c2;

uint8_t LoRa_TX_Buf[LORA_TASK3_MAX_FRAME_SIZE];
uint8_t LoRa_RX_Buf[LORA_TASK3_MAX_FRAME_SIZE];
uint16_t Time_Num;
uint8_t Key_Flag;

static int16_t Tx_Temp_Centi = 0;
static uint16_t Rx_Light_Value = 0;
static uint8_t Tx_Temp_Seq = 0;
static uint8_t Rx_Light_Seq = 0;
static uint16_t Rx_Bad_Count = 0;
static uint16_t Temp_Error_Count = 0;
static uint8_t Sts30_Addr = STS30_DEFAULT_ADDR;
static uint8_t Temp_Valid = 0;
static uint8_t Rx_Has_Light = 0;

static HAL_StatusTypeDef STS30_StartConversion(void);
static void STS30_Init(void);
static uint8_t STS30_SelectAddress(void);
static int16_t STS30_ReadTemperatureCenti(void);
static void FormatTemperature(char *buf, int16_t temp_centi, uint8_t valid);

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

    FormatTemperature((char *)oled_buf_Line1, Tx_Temp_Centi, Temp_Valid);
    if(Rx_Has_Light != 0U)
    {
        sprintf((char *)oled_buf_Line2, "L:%04u #%03u  ", (unsigned int)Rx_Light_Value,
                (unsigned int)Rx_Light_Seq);
    }
    else
    {
        sprintf((char *)oled_buf_Line2, "L:---- B%03u  ", (unsigned int)Rx_Bad_Count);
    }

    OLED_ShowString(0, 0, oled_buf_Line1, 16);
    OLED_ShowString(0, 2, oled_buf_Line2, 16);
}

void KEY_Proc(void)
{
    /* Task3 TX runs automatically. Keep this hook for the shared main loop. */
}

void LoRa_Proc(void)
{
    static uint32_t last_send_tick = 0;
    uint32_t now = HAL_GetTick();
    uint8_t lora_rx[LORA_TASK3_MAX_FRAME_SIZE] = {0};
    uint8_t lora_size = 0;
    uint16_t light_value = 0;
    uint8_t seq = 0;
    uint8_t frame_size;

    if(LORA_Rx(lora_rx, &lora_size) != 0U)
    {
        HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_RESET);

        if(LORA_LIGHT_ParseFrame(lora_rx, lora_size, &light_value, &seq) != 0U)
        {
            Rx_Light_Value = light_value;
            Rx_Light_Seq = seq;
            Rx_Has_Light = 1;
        }
        else
        {
            Rx_Bad_Count++;
        }

        HAL_Delay(20);
        HAL_GPIO_WritePin(AL2_GPIO_Port, AL2_Pin, GPIO_PIN_SET);
    }

    if((now - last_send_tick) < LORA_SEND_PERIOD_MS) return;
    last_send_tick = now;

    Tx_Temp_Centi = STS30_ReadTemperatureCenti();
    if(Temp_Valid == 0U) return;

    frame_size = LORA_TEMP_BuildFrame(LoRa_TX_Buf, Tx_Temp_Centi, Tx_Temp_Seq);

    HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_RESET);
    LORA_Tx(LoRa_TX_Buf, frame_size);
    HAL_GPIO_WritePin(AL1_GPIO_Port, AL1_Pin, GPIO_PIN_SET);

    Tx_Temp_Seq++;
}

static HAL_StatusTypeDef STS30_StartConversion(void)
{
    uint8_t cmd[2] = {0x24, 0x0B};
    return HAL_I2C_Master_Transmit(&hi2c2, Sts30_Addr, cmd, 2, 20);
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

    if(STS30_SelectAddress() != 0U)
    {
        (void)STS30_StartConversion();
    }
    else
    {
        Temp_Error_Count++;
    }
    HAL_Delay(20);
}

static uint8_t STS30_SelectAddress(void)
{
    static const uint8_t addr_list[] = {0x94U, 0x88U, 0x8AU};
    uint8_t i;

    for(i = 0; i < (uint8_t)(sizeof(addr_list) / sizeof(addr_list[0])); i++)
    {
        if(HAL_I2C_IsDeviceReady(&hi2c2, addr_list[i], 2, 20) == HAL_OK)
        {
            Sts30_Addr = addr_list[i];
            return 1;
        }
    }

    Sts30_Addr = STS30_DEFAULT_ADDR;
    return 0;
}

static int16_t STS30_ReadTemperatureCenti(void)
{
    uint8_t data_R[2] = {0x00, 0x00};
    uint16_t raw;
    int32_t temp;

    if(HAL_I2C_Master_Receive(&hi2c2, Sts30_Addr, data_R, 2, 20) != HAL_OK)
    {
        Temp_Valid = 0;
        Temp_Error_Count++;
        if(STS30_SelectAddress() != 0U)
        {
            (void)STS30_StartConversion();
        }
        return Tx_Temp_Centi;
    }

    if(STS30_StartConversion() != HAL_OK)
    {
        Temp_Valid = 0;
        Temp_Error_Count++;
        return Tx_Temp_Centi;
    }

    raw = (uint16_t)(((uint16_t)data_R[0] << 8) | data_R[1]);
    temp = ((int32_t)raw * 17500L) / 65535L - 4500L;
    Temp_Valid = 1;
    return (int16_t)temp;
}

static void FormatTemperature(char *buf, int16_t temp_centi, uint8_t valid)
{
    int16_t whole = temp_centi / 100;
    int16_t frac = temp_centi % 100;

    if(valid == 0U)
    {
        sprintf(buf, "T:ERR E%03u    ", (unsigned int)(Temp_Error_Count % 1000U));
        return;
    }

    if(frac < 0) frac = (int16_t)-frac;
    sprintf(buf, "T:%d.%02dC       ", (int)whole, (int)frac);
}
