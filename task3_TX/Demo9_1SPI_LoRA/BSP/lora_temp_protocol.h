#ifndef __LORA_TASK3_PROTOCOL_H__
#define __LORA_TASK3_PROTOCOL_H__

#include <stdint.h>

#define LORA_FRAME_HEAD 0xAAU
#define LORA_FRAME_TAIL 0x55U

#define LORA_TEMP_FRAME_TYPE 0x31U
#define LORA_TEMP_FRAME_SIZE 7U

#define LORA_LIGHT_FRAME_TYPE 0x32U
#define LORA_LIGHT_FRAME_SIZE 7U

#define LORA_TASK3_MAX_FRAME_SIZE 7U

static inline uint8_t LORA_FrameChecksum4(const uint8_t *frame)
{
    return (uint8_t)(frame[1] ^ frame[2] ^ frame[3] ^ frame[4]);
}

static inline uint8_t LORA_TEMP_BuildFrame(uint8_t *frame, int16_t temp_centi, uint8_t seq)
{
    if (frame == 0)
    {
        return 0;
    }

    frame[0] = LORA_FRAME_HEAD;
    frame[1] = LORA_TEMP_FRAME_TYPE;
    frame[2] = seq;
    frame[3] = (uint8_t)(((uint16_t)temp_centi >> 8) & 0xFFU);
    frame[4] = (uint8_t)((uint16_t)temp_centi & 0xFFU);
    frame[5] = LORA_FrameChecksum4(frame);
    frame[6] = LORA_FRAME_TAIL;

    return LORA_TEMP_FRAME_SIZE;
}

static inline uint8_t LORA_TEMP_ParseFrame(const uint8_t *frame, uint8_t size,
                                           int16_t *temp_centi, uint8_t *seq)
{
    uint16_t raw_temp;

    if ((frame == 0) || (temp_centi == 0) || (seq == 0))
    {
        return 0;
    }

    if ((size != LORA_TEMP_FRAME_SIZE) ||
        (frame[0] != LORA_FRAME_HEAD) ||
        (frame[1] != LORA_TEMP_FRAME_TYPE) ||
        (frame[6] != LORA_FRAME_TAIL) ||
        (frame[5] != LORA_FrameChecksum4(frame)))
    {
        return 0;
    }

    raw_temp = (uint16_t)(((uint16_t)frame[3] << 8) | frame[4]);
    *temp_centi = (int16_t)raw_temp;
    *seq = frame[2];

    return 1;
}

static inline uint8_t LORA_LIGHT_BuildFrame(uint8_t *frame, uint16_t light_value, uint8_t seq)
{
    if (frame == 0)
    {
        return 0;
    }

    frame[0] = LORA_FRAME_HEAD;
    frame[1] = LORA_LIGHT_FRAME_TYPE;
    frame[2] = seq;
    frame[3] = (uint8_t)((light_value >> 8) & 0xFFU);
    frame[4] = (uint8_t)(light_value & 0xFFU);
    frame[5] = LORA_FrameChecksum4(frame);
    frame[6] = LORA_FRAME_TAIL;

    return LORA_LIGHT_FRAME_SIZE;
}

static inline uint8_t LORA_LIGHT_ParseFrame(const uint8_t *frame, uint8_t size,
                                            uint16_t *light_value, uint8_t *seq)
{
    if ((frame == 0) || (light_value == 0) || (seq == 0))
    {
        return 0;
    }

    if ((size != LORA_LIGHT_FRAME_SIZE) ||
        (frame[0] != LORA_FRAME_HEAD) ||
        (frame[1] != LORA_LIGHT_FRAME_TYPE) ||
        (frame[6] != LORA_FRAME_TAIL) ||
        (frame[5] != LORA_FrameChecksum4(frame)))
    {
        return 0;
    }

    *light_value = (uint16_t)(((uint16_t)frame[3] << 8) | frame[4]);
    *seq = frame[2];

    return 1;
}

#endif
