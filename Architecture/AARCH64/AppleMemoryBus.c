#include "Includes/AppleMemoryBus.h"

/*
 * Serialize bridge-mediated AIC transactions.
 * Initialization and attachment require a quiescent controller.
 * Direct AppleAIC access requires external serialization.
 */

static void controller_lock(AppleMemoryBus *bridge)
{
    while (__atomic_exchange_n(
        &bridge->controller_lock, 1u, __ATOMIC_ACQUIRE)) {

        while (__atomic_load_n(
            &bridge->controller_lock, __ATOMIC_RELAXED)) {

#if defined(__i386__) || defined(__x86_64__)
            __asm__ __volatile__("pause");
#endif
        }
    }
}

static void controller_unlock(AppleMemoryBus *bridge)
{
    __atomic_store_n(
        &bridge->controller_lock, 0u, __ATOMIC_RELEASE);
}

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

static int sync_irq_locked(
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

int AppleMemoryBusSyncIRQ(AppleMemoryBus *bridge)
{
    if (!bridge || !bridge->aic || !bridge->smp)
        return 0;

    controller_lock(bridge);
    int result = sync_irq_locked(bridge);
    controller_unlock(bridge);

    return result;
}

static MemoryBusStatus aic_order(
    void *opaque,
    MemoryBusOrderDomain domain,
    uint8_t access
)
{
    AppleMemoryBus *bridge = opaque;

    if (!bridge || !bridge->aic || !bridge->smp)
        return MEMORY_BUS_INVALID;

    if (domain < MEMORY_BUS_ORDER_OUTER ||
        domain > MEMORY_BUS_ORDER_SYSTEM)
        return MEMORY_BUS_INVALID;

    if (!access ||
        (access & ~(MEMORY_BUS_READ | MEMORY_BUS_WRITE)))
        return MEMORY_BUS_INVALID;

    /*
     * AIC MMIO transactions are synchronous.
     * Serialize against bridge-mediated reads, writes and IRQ updates.
     * Conservatively strengthen every domain to a full host fence.
     * Do not acknowledge IRQs or modify architectural AIC state.
     */

    controller_lock(bridge);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    controller_unlock(bridge);

    return MEMORY_BUS_OK;
}

/*
 * AIC bridge operations complete synchronously while
 * holding the controller lock.
 *
 * Acquiring the same lock establishes completion of
 * preceding bridge-mediated operations.
 *
 * This does not establish completion of external DMA
 * or asynchronous work outside the AIC bridge.
 */
static MemoryBusStatus aic_complete(
    void *opaque,
    MemoryBusOrderDomain domain,
    uint8_t access
)
{
    return aic_order(opaque, domain, access);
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

    if (!bridge || !bridge->aic ||
        !bridge->smp || !value)
        return MEMORY_BUS_INVALID;

    controller_lock(bridge);

    MemoryBusStatus status = MEMORY_BUS_DEVICE_FAULT;

    if (AppleAICRead(
        bridge->aic, offset, size, &data
    ) == APPLE_AIC_OK &&
        sync_irq_locked(bridge)) {

        *value = data;
        status = MEMORY_BUS_OK;
    }

    controller_unlock(bridge);

    return status;
}

static MemoryBusStatus aic_write(
    void *opaque,
    uint64_t offset,
    uint32_t size,
    uint64_t value
)
{
    AppleMemoryBus *bridge = opaque;

    if (!bridge || !bridge->aic || !bridge->smp)
        return MEMORY_BUS_INVALID;

    controller_lock(bridge);

    MemoryBusStatus status = MEMORY_BUS_DEVICE_FAULT;

    if (AppleAICWrite(
        bridge->aic, offset, size,
        (uint32_t)value
    ) == APPLE_AIC_OK &&
        sync_irq_locked(bridge))
        status = MEMORY_BUS_OK;

    controller_unlock(bridge);

    return status;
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
        .name = "AppleAICv3",
        .order = aic_order,
        .complete = aic_complete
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
    bridge->controller_lock = 0u;

    return MEMORY_BUS_OK;
}

MemoryBusStatus AppleMemoryBusSetIRQ(
    AppleMemoryBus *bridge,
    uint32_t irq,
    uint8_t level
)
{
    if (!bridge || !bridge->aic || !bridge->smp)
        return MEMORY_BUS_INVALID;

    controller_lock(bridge);

    MemoryBusStatus status = MEMORY_BUS_DEVICE_FAULT;

    if (AppleAICSetIRQ(
        bridge->aic, irq, level
    ) == APPLE_AIC_OK &&
        sync_irq_locked(bridge))
        status = MEMORY_BUS_OK;

    controller_unlock(bridge);

    return status;
}
