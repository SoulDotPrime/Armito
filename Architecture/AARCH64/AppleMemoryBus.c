#include "Includes/AppleMemoryBus.h"

int AppleMemoryBusRead64(
    void *opaque,
    uint64_t address,
    uint64_t *value
)
{
    MemoryBus *bus = opaque;

    const MemoryBusRegion *region =
        MemoryBusFind(bus, address);

    /*
     * Page table descriptors must not trigger
     * MMIO side effects.
     */
    if (!region ||
        region->type == MEMORY_BUS_MMIO ||
        (address & 7u))
        return 0;

    return MemoryBusRead(
        bus, address, 8u, value
    ) == MEMORY_BUS_OK;
}

int AppleMemoryBusSyncIRQ(
    AppleMemoryBus *bridge
)
{
    if (!bridge || !bridge->aic || !bridge->smp)
        return 0;

    if (!AppleSMPSetIRQ(
        bridge->smp,
        bridge->irq_cpu,
        AppleAICIRQLevel(bridge->aic)
    ))
        return 0;

    AppleSMPPollInterrupts(bridge->smp);

    return 1;
}

static MemoryBusStatus aic_read(
    void *opaque,
    uint64_t offset,
    uint32_t size,
    uint64_t *value
)
{
    AppleMemoryBus *bridge = opaque;
    uint32_t data = 0;

    if (AppleAICRead(
        bridge->aic, offset, size, &data
    ) != APPLE_AIC_OK)
        return MEMORY_BUS_DEVICE_FAULT;

    if (!AppleMemoryBusSyncIRQ(bridge))
        return MEMORY_BUS_DEVICE_FAULT;

    *value = data;

    return MEMORY_BUS_OK;
}

static MemoryBusStatus aic_write(
    void *opaque,
    uint64_t offset,
    uint32_t size,
    uint64_t value
)
{
    AppleMemoryBus *bridge = opaque;

    if (AppleAICWrite(
        bridge->aic, offset, size,
        (uint32_t)value
    ) != APPLE_AIC_OK)
        return MEMORY_BUS_DEVICE_FAULT;

    return AppleMemoryBusSyncIRQ(bridge)
        ? MEMORY_BUS_OK
        : MEMORY_BUS_DEVICE_FAULT;
}

MemoryBusStatus AppleMemoryBusAttachAIC(
    AppleMemoryBus *bridge,
    MemoryBus *bus,
    AppleAIC *aic,
    AppleSMP *smp,
    uint32_t irq_cpu
)
{
    MemoryBusStatus status;

    MemoryBusRegion region = {
        .base = APPLE_AIC_BASE,
        .size = APPLE_AIC_MMIO_SIZE,
        .type = MEMORY_BUS_MMIO,
        .permissions =
            MEMORY_BUS_READ | MEMORY_BUS_WRITE,
        .read = aic_read,
        .write = aic_write,
        .opaque = bridge,
        .name = "AppleAICv3"
    };

    if (!bridge || !bus || !aic || !smp ||
        irq_cpu >= APPLE_SMP_CPU_COUNT)
        return MEMORY_BUS_INVALID;

    status = MemoryBusRegister(bus, &region);

    if (status != MEMORY_BUS_OK)
        return status;

    bridge->bus = bus;
    bridge->aic = aic;
    bridge->smp = smp;
    bridge->irq_cpu = irq_cpu;

    return MEMORY_BUS_OK;
}

MemoryBusStatus AppleMemoryBusSetIRQ(
    AppleMemoryBus *bridge,
    uint32_t irq,
    uint8_t level
)
{
    if (!bridge || !bridge->aic)
        return MEMORY_BUS_INVALID;

    if (AppleAICSetIRQ(
        bridge->aic, irq, level
    ) != APPLE_AIC_OK)
        return MEMORY_BUS_DEVICE_FAULT;

    return AppleMemoryBusSyncIRQ(bridge)
        ? MEMORY_BUS_OK
        : MEMORY_BUS_DEVICE_FAULT;
}
