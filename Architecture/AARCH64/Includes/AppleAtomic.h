#ifndef ARMITO_APPLE_ATOMIC_H
#define ARMITO_APPLE_ATOMIC_H

#include <stdint.h>
#include "../../../Core/Includes/MemoryBus.h"


typedef enum {
    APPLE_ATOMIC_ADD = 0,
    APPLE_ATOMIC_CLR,
    APPLE_ATOMIC_EOR,
    APPLE_ATOMIC_SET,
    APPLE_ATOMIC_SMAX,
    APPLE_ATOMIC_SMIN,
    APPLE_ATOMIC_UMAX,
    APPLE_ATOMIC_UMIN,
    APPLE_ATOMIC_SWP,
    APPLE_ATOMIC_CAS,
    APPLE_ATOMIC_OPERATION_COUNT
} AppleAtomicOperation;

typedef enum {
    APPLE_ATOMIC_OK = 0,
    APPLE_ATOMIC_INVALID
} AppleAtomicStatus;

typedef struct {
    uint64_t previous;
    uint64_t next;
    uint8_t write;
} AppleAtomicResult;

/*
 * Pure architectural value transformation.
 *
 * Does not perform memory access, locking,
 * reservation tracking or memory ordering.
 */
AppleAtomicStatus AppleAtomicEvaluate(
    AppleAtomicOperation operation,
    unsigned int bits,
    uint64_t previous,
    uint64_t operand,
    uint64_t expected,
    AppleAtomicResult *result
);


typedef struct {
    AppleAtomicOperation operation;
    uint8_t width_bits;
    uint8_t source_register;
    uint8_t result_register;
    uint8_t base_register;
    uint8_t base_is_sp;
    uint8_t acquire;
    uint8_t release;
    uint8_t discard_result;
    uint8_t compare_exchange;
} AppleAtomicInstruction;

/*
 * Scalar LSE execution descriptor.
 * Caller must first validate the instruction through
 * the architectural catalog and active guest profile.
 */
AppleAtomicStatus AppleAtomicDecodeScalar(
    uint32_t encoding,
    AppleAtomicInstruction *instruction
);


/*
 * Physical RAM transaction.
 * Virtual translation and architectural exceptions
 * are handled by the execution layer.
 */
MemoryBusStatus AppleAtomicMemory(
    const MemoryBus *bus,
    uint64_t physical,
    AppleAtomicOperation operation,
    unsigned int bits,
    uint64_t operand,
    uint64_t expected,
    AppleAtomicResult *result
);


/*
 * CASP physical-memory semantic adapter.
 * element_bits: 32 or 64.
 */
MemoryBusStatus AppleAtomicMemoryPair(
    const MemoryBus *bus,
    uint64_t physical,
    unsigned int element_bits,
    MemoryBusPair expected,
    MemoryBusPair desired,
    MemoryBusPairResult *result
);


typedef struct {
    uint8_t element_bits;
    uint8_t total_bytes;

    uint8_t expected_register_low;
    uint8_t expected_register_high;

    uint8_t desired_register_low;
    uint8_t desired_register_high;

    uint8_t base_register;
    uint8_t base_is_sp;

    uint8_t acquire;
    uint8_t release;

    uint8_t expected_high_is_zero;
    uint8_t desired_high_is_zero;
} AppleAtomicPairInstruction;

AppleAtomicStatus AppleAtomicDecodePair(
    uint32_t encoding,
    AppleAtomicPairInstruction *instruction
);

#endif
