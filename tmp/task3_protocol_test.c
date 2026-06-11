#include <stdint.h>
#include <stdio.h>

#include "../task3_TX/Demo9_1SPI_LoRA/BSP/lora_temp_protocol.h"

int main(void)
{
    uint8_t temp_frame[LORA_TEMP_FRAME_SIZE] = {0};
    uint8_t light_frame[LORA_LIGHT_FRAME_SIZE] = {0};
    int16_t temp = 0;
    uint16_t light = 0;
    uint8_t seq = 0;

    if (LORA_TEMP_BuildFrame(temp_frame, -1234, 7) != LORA_TEMP_FRAME_SIZE)
    {
        printf("temp build failed\n");
        return 1;
    }
    if (LORA_TEMP_ParseFrame(temp_frame, LORA_TEMP_FRAME_SIZE, &temp, &seq) == 0U)
    {
        printf("temp parse failed\n");
        return 1;
    }
    if ((temp != -1234) || (seq != 7U))
    {
        printf("temp mismatch: %d %u\n", (int)temp, (unsigned int)seq);
        return 1;
    }

    if (LORA_LIGHT_BuildFrame(light_frame, 3456, 9) != LORA_LIGHT_FRAME_SIZE)
    {
        printf("light build failed\n");
        return 1;
    }
    if (LORA_LIGHT_ParseFrame(light_frame, LORA_LIGHT_FRAME_SIZE, &light, &seq) == 0U)
    {
        printf("light parse failed\n");
        return 1;
    }
    if ((light != 3456U) || (seq != 9U))
    {
        printf("light mismatch: %u %u\n", (unsigned int)light, (unsigned int)seq);
        return 1;
    }

    light_frame[1] = LORA_TEMP_FRAME_TYPE;
    if (LORA_LIGHT_ParseFrame(light_frame, LORA_LIGHT_FRAME_SIZE, &light, &seq) != 0U)
    {
        printf("light parser accepted temp type\n");
        return 1;
    }

    printf("task3 protocol ok\n");
    return 0;
}
