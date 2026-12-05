#ifndef ARMITO_APPLE_EXCLUSIVE_H
#define ARMITO_APPLE_EXCLUSIVE_H

#include <stdint.h>

#define APPLE_EXCLUSIVE_NO_REGISTER 0xffu

typedef enum {
    APPLE_EXCLUSIVE_LOAD = 0,
    APPLE_EXCLUSIVE_STORE,
    APPLE_EXCLUSIVE_LOAD_PAIR,
    APPLE_EXCLUSIVE_STORE_PAIR,
    APPLE_EXCLUSIVE_CLEAR
} AppleExclusiveOperation;

typedef enum {
    APPLE_EXCLUSIVE_OK = 0,
    APPLE_EXCLUSIVE_INVALID
} AppleExclusiveStatus;

typedef struct {
    AppleExclusiveOperation operation;

    uint8_t element_bits;
    uint8_t total_bytes;
    uint8_t element_count;

    uint8_t base_register;
    uint8_t base_is_sp;

    uint8_t data_register;
    uint8_t pair_register;
    uint8_t status_register;

    uint8_t acquire;
    uint8_t release;

    uint8_t data_is_zero;
    uint8_t pair_is_zero;
    uint8_t status_is_zero;

    uint8_t constrained_overlap;
    uint8_t clear_immediate;
} AppleExclusiveInstruction;

AppleExclusiveStatus AppleExclusiveDecode(
    uint32_t encoding,
    AppleExclusiveInstruction *instruction
);

#endif
