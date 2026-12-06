#ifndef APPLE_DSB_MEMORY_BUS_H
#define APPLE_DSB_MEMORY_BUS_H

#include "../../../Core/Includes/MemoryBus.h"
#include "AppleDSBExecution.h"

static inline AppleOrderExecutionStatus
AppleDSBMemoryBusComplete(
    void *opaque,
    AppleBarrierDomain domain,
    AppleBarrierAccess access
)
{
    const MemoryBus *bus = opaque;
    MemoryBusOrderDomain bus_domain;
    uint8_t bus_access;

    switch (domain) {

    case APPLE_BARRIER_DOMAIN_OUTER:
        bus_domain = MEMORY_BUS_ORDER_OUTER;
        break;

    case APPLE_BARRIER_DOMAIN_NONSHAREABLE:
        bus_domain = MEMORY_BUS_ORDER_NONSHAREABLE;
        break;

    case APPLE_BARRIER_DOMAIN_INNER:
        bus_domain = MEMORY_BUS_ORDER_INNER;
        break;

    case APPLE_BARRIER_DOMAIN_SYSTEM:
        bus_domain = MEMORY_BUS_ORDER_SYSTEM;
        break;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }

    switch (access) {

    case APPLE_BARRIER_ACCESS_LOAD:
        bus_access = MEMORY_BUS_READ;
        break;

    case APPLE_BARRIER_ACCESS_STORE:
        bus_access = MEMORY_BUS_WRITE;
        break;

    case APPLE_BARRIER_ACCESS_ALL:
        bus_access = MEMORY_BUS_READ | MEMORY_BUS_WRITE;
        break;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }

    MemoryBusStatus status =
        MemoryBusCompleteDevices(
            bus, bus_domain, bus_access);

    switch (status) {

    case MEMORY_BUS_OK:
        return APPLE_ORDER_EXECUTION_OK;

    case MEMORY_BUS_DEFERRED:
        return APPLE_ORDER_EXECUTION_DEFERRED;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }
}

static inline AppleOrderExecutionStatus
AppleDSBExecuteOnMemoryBus(
    const AppleMemoryBarrier *barrier,
    MemoryBus *bus
)
{
    if (!bus || !bus->sealed)
        return APPLE_ORDER_EXECUTION_INVALID;

    AppleDSBExecutionContext context = {
        .complete = AppleDSBMemoryBusComplete,
        .opaque = bus
    };

    return AppleDSBExecute(barrier, &context);
}

#endif
