#ifndef ARMITO_AARCH64_PRIVILEGED_EXECUTION_H
#define ARMITO_AARCH64_PRIVILEGED_EXECUTION_H

#include "AARCH64CPUState.h"
#include "../../../Core/Includes/MemoryBus.h"

typedef enum {
    AARCH64_PRIV_OK=0,
    AARCH64_PRIV_INVALID,
    AARCH64_PRIV_UNSUPPORTED,
    AARCH64_PRIV_DENIED,
    AARCH64_PRIV_MEMORY_FAULT
} AARCH64PrivStatus;

typedef struct {
    uint64_t tpidr_el0;
    uint64_t tpidr_el1;
    uint64_t tpidrro_el0;
    uint64_t fault_address;
    uint8_t exception_level;
    uint8_t daif;
    uint8_t os_lock;
    uint8_t initialized;
    uint8_t direct_entry;
} AARCH64PrivContext;

AARCH64PrivStatus AARCH64PrivInitialize(
    AARCH64PrivContext *context,
    uint8_t el);

AARCH64PrivStatus AARCH64PrivExecute(
    AARCH64PrivContext *context,
    AARCH64CPUState *cpu,
    const MemoryBus *bus,
    uint32_t encoding);

#endif
