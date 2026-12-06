#ifndef ARMITO_REFERENCE_MEMORY_H
#define ARMITO_REFERENCE_MEMORY_H

#include "../../Architecture/AARCH64/Includes/AppleMMU.h"
#include "../../Core/Includes/MemoryBus.h"

typedef enum {
    ARMITO_REFMEM_OK = 0,
    ARMITO_REFMEM_INVALID,
    ARMITO_REFMEM_TRANSLATION_FAULT,
    ARMITO_REFMEM_ACCESS_FAULT,
    ARMITO_REFMEM_UNSUPPORTED
} ArmitoReferenceMemoryStatus;

typedef struct {
    AppleMMU *mmu;
    const MemoryBus *bus;
    uint8_t el;
    AppleMMUStatus translation_status;
    MemoryBusStatus bus_status;
    uint64_t fault_address;
} ArmitoReferenceMemory;

ArmitoReferenceMemoryStatus ArmitoReferenceMemoryRead(
    ArmitoReferenceMemory *memory,
    uint64_t address,
    uint32_t size,
    uint64_t *value
);

ArmitoReferenceMemoryStatus ArmitoReferenceMemoryWrite(
    ArmitoReferenceMemory *memory,
    uint64_t address,
    uint32_t size,
    uint64_t value
);

#endif
