#ifndef ARMITO_REFERENCE_DISPATCH_H
#define ARMITO_REFERENCE_DISPATCH_H

#include "CPUToCPU.h"
#include "ReferenceExecution.h"

typedef struct {
    AARCH64CPUState *states[ARMITO_C2C_MAX_CPUS];
    ArmitoReferenceMemory *memory[ARMITO_C2C_MAX_CPUS];
    uint32_t count;
} ArmitoReferenceDispatch;

ArmitoC2CStatus ArmitoReferenceDispatchControlled(
    void *opaque,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response
);

#endif
