#include <stdint.h>
#include <stdio.h>

#include "../task2_TX/Demo9_1SPI_LoRA/BSP/lora_temp_protocol.h"

static int expect(int condition, const char *message)
{
    if (!condition)
    {
        printf("FAIL: %s\n", message);
        return 1;
    }
    return 0;
}

int main(void)
{
    uint8_t frame[LORA_LIGHT_FRAME_SIZE] = {0};
    uint16_t light = 0;
    uint8_t human = 0;
    uint8_t seq = 0;
    int failures = 0;

    failures += expect(LORA_LIGHT_BuildFrame(frame, 2345, 1, 7) == LORA_LIGHT_FRAME_SIZE,
                       "build returns frame size");
    failures += expect(frame[0] == 0xAA && frame[1] == 0x32 && frame[7] == 0x55,
                       "frame markers are correct");
    failures += expect(LORA_LIGHT_ParseFrame(frame, LORA_LIGHT_FRAME_SIZE, &light, &human, &seq) == 1,
                       "valid frame parses");
    failures += expect(light == 2345, "parsed light value matches");
    failures += expect(human == 1, "parsed human flag matches");
    failures += expect(seq == 7, "parsed sequence matches");

    frame[6] ^= 0x01;
    failures += expect(LORA_LIGHT_ParseFrame(frame, LORA_LIGHT_FRAME_SIZE, &light, &human, &seq) == 0,
                       "bad checksum is rejected");

    return failures;
}
