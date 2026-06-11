#ifndef __LORA_LIGHT_PROTOCOL_H__
#define __LORA_LIGHT_PROTOCOL_H__

#include <stdint.h>

#define LORA_LIGHT_FRAME_HEAD 0xAAU
#define LORA_LIGHT_FRAME_TAIL 0x55U
#define LORA_LIGHT_FRAME_TYPE 0x32U
#define LORA_LIGHT_FRAME_SIZE 8U

static inline uint8_t LORA_LIGHT_Checksum(const uint8_t *frame)
{
    return (uint8_t)(frame[1] ^ frame[2] ^ frame[3] ^ frame[4] ^ frame[5]);
}

static inline uint8_t LORA_LIGHT_BuildFrame(uint8_t *frame, uint16_t light_value,
                                            uint8_t human_detected, uint8_t seq)
{
    if (frame == 0)
    {
        return 0;
    }

    frame[0] = LORA_LIGHT_FRAME_HEAD;
    frame[1] = LORA_LIGHT_FRAME_TYPE;
    frame[2] = seq;
    frame[3] = (uint8_t)((light_value >> 8) & 0xFFU);
    frame[4] = (uint8_t)(light_value & 0xFFU);
    frame[5] = (human_detected != 0U) ? 1U : 0U;
    frame[6] = LORA_LIGHT_Checksum(frame);
    frame[7] = LORA_LIGHT_FRAME_TAIL;

    return LORA_LIGHT_FRAME_SIZE;
}

static inline uint8_t LORA_LIGHT_ParseFrame(const uint8_t *frame, uint8_t size,
                                            uint16_t *light_value, uint8_t *human_detected,
                                            uint8_t *seq)
{
    if ((frame == 0) || (light_value == 0) || (human_detected == 0) || (seq == 0))
    {
        return 0;
    }

    if ((size != LORA_LIGHT_FRAME_SIZE) ||
        (frame[0] != LORA_LIGHT_FRAME_HEAD) ||
        (frame[1] != LORA_LIGHT_FRAME_TYPE) ||
        (frame[7] != LORA_LIGHT_FRAME_TAIL) ||
        (frame[6] != LORA_LIGHT_Checksum(frame)))
    {
        return 0;
    }

    *light_value = (uint16_t)(((uint16_t)frame[3] << 8) | frame[4]);
    *human_detected = (frame[5] != 0U) ? 1U : 0U;
    *seq = frame[2];

    return 1;
}

#endif
