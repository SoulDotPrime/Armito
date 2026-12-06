#ifndef ARMITO_APPLE_MEMORY_BUS_H
#define ARMITO_APPLE_MEMORY_BUS_H

#include "../../../Core/Includes/MemoryBus.h"
#include "AppleMMU.h"
#include "AppleAIC.h"
#include "AppleSMP.h"

typedef struct {
    MemoryBus *bus;
    AppleAIC *aic;
    AppleSMP *smp;
    uint32_t irq_cpu;
    uint32_t controller_lock;
} AppleMemoryBus;

int AppleMemoryBusRead64(
    void *opaque,
    uint64_t address,
    uint64_t *value
);

int AppleMemoryBusSyncIRQ(
    AppleMemoryBus *bridge
);

MemoryBusStatus AppleMemoryBusAttachAIC(
    AppleMemoryBus *bridge,
    MemoryBus *bus,
    AppleAIC *aic,
    AppleSMP *smp,
    uint32_t irq_cpu
);

MemoryBusStatus AppleMemoryBusSetIRQ(
    AppleMemoryBus *bridge,
    uint32_t irq,
    uint8_t level
);

#endif
