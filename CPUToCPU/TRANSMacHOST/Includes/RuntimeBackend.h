#ifndef ARMITO_TRANSMACHOST_RUNTIME_BACKEND_H
#define ARMITO_TRANSMACHOST_RUNTIME_BACKEND_H

#include "../../Includes/CPUToCPU.h"
#include "../../Includes/ReferenceExecution.h"

#include "../../../Architecture/AARCH64/Includes/AARCH64ScalarControl.h"
#include "../../../Architecture/AARCH64/Includes/AARCH64BitfieldExecution.h"
#include "../../../Architecture/AARCH64/Includes/AARCH64SystemExecution.h"
#include "../../../Architecture/AARCH64/Includes/AARCH64PrivilegedExecution.h"

typedef struct {
    AARCH64CPUState cpu;
    AARCH64SystemContext system;
    AARCH64PrivContext privileged;
    ArmitoReferenceMemory memory;
    uint64_t completed;
    uint8_t initialized;
} TRANSMacHOSTRuntimeCPU;

typedef struct {
    TRANSMacHOSTRuntimeCPU cpu[ARMITO_C2C_MAX_CPUS];
    uint32_t cpu_count;
    uint8_t initialized;
} TRANSMacHOSTRuntime;

ArmitoC2CStatus TRANSMacHOSTRuntimeInitialize(
    TRANSMacHOSTRuntime *runtime,
    uint32_t cpu_count
);

ArmitoC2CStatus TRANSMacHOSTRuntimeConfigureCPU(
    TRANSMacHOSTRuntime *runtime,
    uint32_t cpu_id,
    const AARCH64CPUState *initial,
    uint8_t el,
    AppleMMU *mmu,
    const MemoryBus *bus
);

ArmitoC2CStatus TRANSMacHOSTRuntimeDispatch(
    void *opaque,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response
);

#endif
