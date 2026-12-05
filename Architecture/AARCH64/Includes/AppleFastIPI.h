#ifndef ARMITO_APPLE_FAST_IPI_H
#define ARMITO_APPLE_FAST_IPI_H

#include <stdint.h>

#define APPLE_IPI_CPU_COUNT 8u

#define APPLE_IPI_LOCAL  0xEF80u
#define APPLE_IPI_GLOBAL 0xEF81u
#define APPLE_IPI_STATUS 0xEF89u

#define APPLE_IPI_PENDING_BIT 1u
#define APPLE_IPI_TIMER_BIT   2u

typedef struct {
    uint32_t signals[APPLE_IPI_CPU_COUNT];
} AppleFastIPI;

void AppleFastIPIInit(AppleFastIPI *ipi);

int AppleFastIPISend(
    AppleFastIPI *ipi,
    uint32_t source,
    uint64_t value,
    uint8_t global
);

int AppleFastIPIAcknowledge(
    AppleFastIPI *ipi,
    uint32_t cpu,
    uint64_t value
);

uint64_t AppleFastIPIRead(
    const AppleFastIPI *ipi,
    uint32_t cpu
);

int AppleFastIPISetTimer(
    AppleFastIPI *ipi,
    uint32_t cpu,
    uint8_t level
);

int AppleFastIPIFIQ(
    const AppleFastIPI *ipi,
    uint32_t cpu
);

#endif
