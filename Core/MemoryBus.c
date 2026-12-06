#include "Includes/MemoryBus.h"

/*
 * M3-0005C: shared backing-store serialization.
 *
 * Global lock also protects aliases registered through
 * different MemoryBus instances.
 *
 * MMIO callbacks must execute outside this lock.
 */
static uint32_t memory_bus_ram_lock;

/* Protected by the shared RAM lock. */
static uint64_t memory_bus_write_generation;

static void memory_bus_record_write(void)
{
    ++memory_bus_write_generation;
}


static void memory_bus_lock(void)
{
    while (__atomic_exchange_n(
        &memory_bus_ram_lock, 1u, __ATOMIC_ACQUIRE)) {

        while (__atomic_load_n(
            &memory_bus_ram_lock, __ATOMIC_RELAXED)) {

#if defined(__i386__) || defined(__x86_64__)
            __asm__ __volatile__("pause");
#endif
        }
    }
}

static void memory_bus_unlock(void)
{
    __atomic_store_n(
        &memory_bus_ram_lock, 0u, __ATOMIC_RELEASE
    );
}


void MemoryBusInit(MemoryBus *bus)
{
    if (!bus)
        return;

    bus->count = 0;
    bus->sealed = 0;
}

static int valid_size(uint32_t size)
{
    return size == 1u ||
           size == 2u ||
           size == 4u ||
           size == 8u;
}

MemoryBusStatus MemoryBusRegister(
    MemoryBus *bus,
    const MemoryBusRegion *region
)
{
    uint32_t i;
    uint32_t position;
    uint64_t last;

    if (!bus || !region || bus->sealed ||
        !region->size ||
        region->size - 1u >
            UINT64_MAX - region->base)
        return MEMORY_BUS_INVALID;

    if (region->permissions &
        ~(MEMORY_BUS_READ | MEMORY_BUS_WRITE))
        return MEMORY_BUS_INVALID;

    if (region->type == MEMORY_BUS_RAM) {
        if (!region->read_backing ||
            !region->write_backing ||
            region->size > SIZE_MAX)
            return MEMORY_BUS_INVALID;

    } else if (region->type == MEMORY_BUS_ROM) {
        if (!region->read_backing ||
            region->size > SIZE_MAX ||
            (region->permissions & MEMORY_BUS_WRITE))
            return MEMORY_BUS_INVALID;

    } else if (region->type == MEMORY_BUS_MMIO) {
        if ((region->permissions & MEMORY_BUS_READ) &&
            !region->read)
            return MEMORY_BUS_INVALID;

        if ((region->permissions & MEMORY_BUS_WRITE) &&
            !region->write)
            return MEMORY_BUS_INVALID;

    } else {
        return MEMORY_BUS_INVALID;
    }

    if (bus->count >= MEMORY_BUS_MAX_REGIONS)
        return MEMORY_BUS_CAPACITY;

    last = region->base + region->size - 1u;
    position = bus->count;

    for (i = 0; i < bus->count; i++) {
        const MemoryBusRegion *r = &bus->regions[i];

        uint64_t rlast = r->base + r->size - 1u;

        if (region->base <= rlast &&
            r->base <= last)
            return MEMORY_BUS_OVERLAP;

        if (position == bus->count &&
            region->base < r->base)
            position = i;
    }

    for (i = bus->count; i > position; i--)
        bus->regions[i] = bus->regions[i - 1u];

    bus->regions[position] = *region;
    bus->count++;

    return MEMORY_BUS_OK;
}

int MemoryBusSeal(MemoryBus *bus)
{
    if (!bus)
        return 0;

    bus->sealed = 1;
    return 1;
}

const MemoryBusRegion *MemoryBusFind(
    const MemoryBus *bus,
    uint64_t address
)
{
    uint32_t lo = 0;
    uint32_t hi;

    if (!bus)
        return NULL;

    hi = bus->count;

    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2u;

        const MemoryBusRegion *r =
            &bus->regions[mid];

        if (address < r->base) {
            hi = mid;
        } else if (address - r->base >= r->size) {
            lo = mid + 1u;
        } else {
            return r;
        }
    }

    return NULL;
}

MemoryBusStatus MemoryBusRead(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t *value
)
{
    const MemoryBusRegion *r;
    uint64_t offset;
    uint64_t data = 0;
    uint32_t i;

    if (!bus || !value || !valid_size(size))
        return MEMORY_BUS_INVALID;

    r = MemoryBusFind(bus, address);

    if (!r)
        return MEMORY_BUS_UNMAPPED;

    offset = address - r->base;

    if (size > r->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (!(r->permissions & MEMORY_BUS_READ))
        return MEMORY_BUS_DENIED;

    if (r->type == MEMORY_BUS_MMIO)
        return r->read(
            r->opaque, offset, size, value
        );

    memory_bus_lock();

    for (i = 0; i < size; i++)
        data |=
            (uint64_t)r->read_backing[offset + i]
            << (i * 8u);

    memory_bus_unlock();

    *value = data;

    return MEMORY_BUS_OK;
}

MemoryBusStatus MemoryBusWrite(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t value
)
{
    const MemoryBusRegion *r;
    uint64_t offset;
    uint32_t i;

    if (!bus || !valid_size(size))
        return MEMORY_BUS_INVALID;

    r = MemoryBusFind(bus, address);

    if (!r)
        return MEMORY_BUS_UNMAPPED;

    offset = address - r->base;

    if (size > r->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (!(r->permissions & MEMORY_BUS_WRITE))
        return MEMORY_BUS_DENIED;

    if (r->type == MEMORY_BUS_MMIO)
        return r->write(
            r->opaque, offset, size, value
        );

    if (r->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_DENIED;

    memory_bus_lock();

    for (i = 0; i < size; i++)
        {
            r->write_backing[offset + i] =
            (uint8_t)(value >> (i * 8u));
            memory_bus_record_write();
        }

    memory_bus_unlock();

    return MEMORY_BUS_OK;
}


MemoryBusStatus MemoryBusAtomicRMW(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    MemoryBusAtomicTransform transform,
    void *opaque,
    uint64_t *previous,
    uint8_t *written
)
{
    const MemoryBusRegion *r;
    uint64_t offset;
    uint64_t old = 0;
    uint64_t next = 0;
    uint8_t write = 0;
    uint32_t i;

    if (!bus || !transform || !previous ||
        !written || !valid_size(size))
        return MEMORY_BUS_INVALID;

    *previous = 0;
    *written = 0;

    if (!bus->sealed)
        return MEMORY_BUS_INVALID;

    if (address & (size - 1u))
        return MEMORY_BUS_ALIGNMENT;

    r = MemoryBusFind(bus, address);

    if (!r)
        return MEMORY_BUS_UNMAPPED;

    offset = address - r->base;

    if (size > r->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (r->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_DENIED;

    if ((r->permissions &
        (MEMORY_BUS_READ | MEMORY_BUS_WRITE)) !=
        (MEMORY_BUS_READ | MEMORY_BUS_WRITE))
        return MEMORY_BUS_DENIED;

    /*
     * Atomic accesses require coherent read/write backing.
     */
    if (r->read_backing != r->write_backing)
        return MEMORY_BUS_ATOMIC_REJECTED;

    memory_bus_lock();

    for (i = 0; i < size; ++i)
        old |= (uint64_t)r->read_backing[offset + i]
               << (i * 8u);

    next = old;

    if (!transform(opaque, old, &next, &write)) {
        memory_bus_unlock();
        return MEMORY_BUS_ATOMIC_REJECTED;
    }

    if (write) {
        for (i = 0; i < size; ++i)
            {
                r->write_backing[offset + i] =
                (uint8_t)(next >> (i * 8u));
                memory_bus_record_write();
            }
    }

    memory_bus_unlock();

    *previous = old;
    *written = !!write;

    return MEMORY_BUS_OK;
}


/* M3-0005D1: indivisible pair compare-and-exchange. */

MemoryBusStatus MemoryBusAtomicCompareExchangePair(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusPair expected,
    MemoryBusPair desired,
    MemoryBusPairResult *result
)
{
    const MemoryBusRegion *r;
    uint64_t offset;
    uint64_t mask;
    uint32_t total;
    uint32_t i;
    MemoryBusPair old = {0};

    if (!result)
        return MEMORY_BUS_INVALID;

    *result = (MemoryBusPairResult){0};

    if (!bus || !bus->sealed ||
        (element_size != 4u && element_size != 8u))
        return MEMORY_BUS_INVALID;

    total = element_size * 2u;

    if (address & (total - 1u))
        return MEMORY_BUS_ALIGNMENT;

    r = MemoryBusFind(bus, address);

    if (!r)
        return MEMORY_BUS_UNMAPPED;

    offset = address - r->base;

    if (total > r->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (r->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_DENIED;

    if ((r->permissions &
        (MEMORY_BUS_READ | MEMORY_BUS_WRITE)) !=
        (MEMORY_BUS_READ | MEMORY_BUS_WRITE))
        return MEMORY_BUS_DENIED;

    if (r->read_backing != r->write_backing)
        return MEMORY_BUS_ATOMIC_REJECTED;

    mask = element_size == 4u
        ? UINT64_C(0xffffffff)
        : UINT64_MAX;

    expected.low &= mask;
    expected.high &= mask;
    desired.low &= mask;
    desired.high &= mask;

    memory_bus_lock();

    for (i = 0; i < element_size; ++i) {
        old.low |=
            (uint64_t)r->read_backing[offset + i]
            << (i * 8u);

        old.high |=
            (uint64_t)r->read_backing[
                offset + element_size + i
            ] << (i * 8u);
    }

    result->previous = old;

    if (old.low == expected.low &&
        old.high == expected.high) {

        for (i = 0; i < element_size; ++i) {
            {
                r->write_backing[offset + i] =
                (uint8_t)(desired.low >> (i * 8u));
                memory_bus_record_write();
            }

            r->write_backing[
                offset + element_size + i
            ] = (uint8_t)(desired.high >> (i * 8u));
        }

        result->exchanged = 1u;
    }

    memory_bus_unlock();

    return MEMORY_BUS_OK;
}


uint64_t MemoryBusWriteGeneration(void)
{
    uint64_t generation;

    memory_bus_lock();
    generation = memory_bus_write_generation;
    memory_bus_unlock();

    return generation;
}


void MemoryBusReservationClear(
    MemoryBusReservation *reservation
)
{
    if (!reservation)
        return;

    reservation->valid = 0;
    reservation->pair = 0;
    reservation->bus = 0;
    reservation->backing = 0;
    reservation->address = 0;
    reservation->generation = 0;
    reservation->size = 0;
}

MemoryBusStatus MemoryBusExclusiveLoad(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    MemoryBusReservation *reservation,
    uint64_t *value
)
{
    const MemoryBusRegion *region;
    uint64_t offset;
    uint64_t loaded = 0;
    uint32_t i;

    if (reservation)
        MemoryBusReservationClear(reservation);

    if (value)
        *value = 0;

    if (!bus || !reservation || !value)
        return MEMORY_BUS_INVALID;

    if (!bus->sealed)
        return MEMORY_BUS_INVALID;

    if (size != 1u && size != 2u &&
        size != 4u && size != 8u)
        return MEMORY_BUS_INVALID;

    if (address & (uint64_t)(size - 1u))
        return MEMORY_BUS_ALIGNMENT;

    region = MemoryBusFind(bus, address);

    if (!region)
        return MEMORY_BUS_UNMAPPED;

    offset = address - region->base;

    if ((uint64_t)size > region->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (region->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_ATOMIC_REJECTED;

    if (!(region->permissions & MEMORY_BUS_READ))
        return MEMORY_BUS_DENIED;

    if (!region->read_backing ||
        region->read_backing != region->write_backing)
        return MEMORY_BUS_ATOMIC_REJECTED;

    memory_bus_lock();

    for (i = 0; i < size; ++i)
        loaded |=
            (uint64_t)region->read_backing[offset + i]
            << (8u * i);

    reservation->bus = bus;
    reservation->backing = region->read_backing + offset;
    reservation->address = address;
    reservation->generation = memory_bus_write_generation;
    reservation->size = size;
    reservation->pair = 0;
    reservation->valid = 1;

    *value = loaded;

    memory_bus_unlock();

    return MEMORY_BUS_OK;
}


MemoryBusStatus MemoryBusExclusiveStore(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t value,
    MemoryBusReservation *reservation,
    uint32_t *status
)
{
    const MemoryBusRegion *region;
    MemoryBusReservation saved;
    uint64_t offset;
    uint32_t i;

    if (status)
        *status = 1u;

    if (!reservation)
        return MEMORY_BUS_INVALID;

    saved = *reservation;

    MemoryBusReservationClear(reservation);

    if (!bus || !status)
        return MEMORY_BUS_INVALID;

    if (!bus->sealed)
        return MEMORY_BUS_INVALID;

    if (size != 1u && size != 2u &&
        size != 4u && size != 8u)
        return MEMORY_BUS_INVALID;

    if (address & (uint64_t)(size - 1u))
        return MEMORY_BUS_ALIGNMENT;

    region = MemoryBusFind(bus, address);

    if (!region)
        return MEMORY_BUS_UNMAPPED;

    offset = address - region->base;

    if ((uint64_t)size > region->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (region->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_ATOMIC_REJECTED;

    if (!(region->permissions & MEMORY_BUS_WRITE))
        return MEMORY_BUS_DENIED;

    if (!region->write_backing ||
        region->read_backing != region->write_backing)
        return MEMORY_BUS_ATOMIC_REJECTED;

    memory_bus_lock();

    if (saved.valid &&
        !saved.pair &&
        saved.bus == bus &&
        saved.address == address &&
        saved.size == size &&
        saved.backing == region->write_backing + offset &&
        saved.generation == memory_bus_write_generation) {

        for (i = 0; i < size; ++i)
            region->write_backing[offset + i] =
                (uint8_t)(value >> (8u * i));

        memory_bus_record_write();

        *status = 0u;
    }

    memory_bus_unlock();

    return MEMORY_BUS_OK;
}


MemoryBusStatus MemoryBusExclusiveLoadPair(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusReservation *reservation,
    MemoryBusPair *value
)
{
    const MemoryBusRegion *region;
    uint64_t offset;
    uint32_t size;
    uint32_t i;

    if (reservation)
        MemoryBusReservationClear(reservation);

    if (value) {
        value->low = 0;
        value->high = 0;
    }

    if (!bus || !reservation || !value)
        return MEMORY_BUS_INVALID;

    if (!bus->sealed)
        return MEMORY_BUS_INVALID;

    if (element_size != 4u && element_size != 8u)
        return MEMORY_BUS_INVALID;

    size = element_size * 2u;

    if (address & (uint64_t)(size - 1u))
        return MEMORY_BUS_ALIGNMENT;

    region = MemoryBusFind(bus, address);

    if (!region)
        return MEMORY_BUS_UNMAPPED;

    offset = address - region->base;

    if ((uint64_t)size > region->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (region->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_ATOMIC_REJECTED;

    if (!(region->permissions & MEMORY_BUS_READ))
        return MEMORY_BUS_DENIED;

    if (!region->read_backing ||
        region->read_backing != region->write_backing)
        return MEMORY_BUS_ATOMIC_REJECTED;

    memory_bus_lock();

    for (i = 0; i < element_size; ++i) {
        value->low |=
            (uint64_t)region->read_backing[offset + i]
            << (8u * i);

        value->high |=
            (uint64_t)region->read_backing[
                offset + element_size + i
            ] << (8u * i);
    }

    reservation->bus = bus;
    reservation->backing = region->read_backing + offset;
    reservation->address = address;
    reservation->generation = memory_bus_write_generation;
    reservation->size = size;
    reservation->pair = 1;
    reservation->valid = 1;

    memory_bus_unlock();

    return MEMORY_BUS_OK;
}

MemoryBusStatus MemoryBusExclusiveStorePair(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusPair value,
    MemoryBusReservation *reservation,
    uint32_t *status
)
{
    const MemoryBusRegion *region;
    MemoryBusReservation saved;
    uint64_t offset;
    uint32_t size;
    uint32_t i;

    if (status)
        *status = 1u;

    if (!reservation)
        return MEMORY_BUS_INVALID;

    saved = *reservation;

    MemoryBusReservationClear(reservation);

    if (!bus || !status)
        return MEMORY_BUS_INVALID;

    if (!bus->sealed)
        return MEMORY_BUS_INVALID;

    if (element_size != 4u && element_size != 8u)
        return MEMORY_BUS_INVALID;

    size = element_size * 2u;

    if (address & (uint64_t)(size - 1u))
        return MEMORY_BUS_ALIGNMENT;

    region = MemoryBusFind(bus, address);

    if (!region)
        return MEMORY_BUS_UNMAPPED;

    offset = address - region->base;

    if ((uint64_t)size > region->size - offset)
        return MEMORY_BUS_BOUNDARY;

    if (region->type != MEMORY_BUS_RAM)
        return MEMORY_BUS_ATOMIC_REJECTED;

    if (!(region->permissions & MEMORY_BUS_WRITE))
        return MEMORY_BUS_DENIED;

    if (!region->write_backing ||
        region->read_backing != region->write_backing)
        return MEMORY_BUS_ATOMIC_REJECTED;

    memory_bus_lock();

    if (saved.valid &&
        saved.pair &&
        saved.bus == bus &&
        saved.address == address &&
        saved.size == size &&
        saved.backing == region->write_backing + offset &&
        saved.generation == memory_bus_write_generation) {

        for (i = 0; i < element_size; ++i) {
            region->write_backing[offset + i] =
                (uint8_t)(value.low >> (8u * i));

            region->write_backing[
                offset + element_size + i
            ] = (uint8_t)(value.high >> (8u * i));
        }

        memory_bus_record_write();

        *status = 0u;
    }

    memory_bus_unlock();

    return MEMORY_BUS_OK;
}


/* M3-0005D7D4B: conservative device ordering. */

MemoryBusStatus MemoryBusOrderDevices(
    const MemoryBus *bus,
    MemoryBusOrderDomain domain,
    uint8_t access
)
{
    uint32_t i;

    if (!bus || !bus->sealed ||
        bus->count > MEMORY_BUS_MAX_REGIONS)
        return MEMORY_BUS_INVALID;

    if (domain < MEMORY_BUS_ORDER_OUTER ||
        domain > MEMORY_BUS_ORDER_SYSTEM)
        return MEMORY_BUS_INVALID;

    if (!access ||
        (access & ~(MEMORY_BUS_READ | MEMORY_BUS_WRITE)))
        return MEMORY_BUS_INVALID;

    /*
     * Preflight: reject missing ordering support
     * before invoking any device.
     */

    for (i = 0; i < bus->count; ++i) {
        const MemoryBusRegion *r = &bus->regions[i];

        if (r->type != MEMORY_BUS_MMIO)
            continue;

        if (!(r->permissions & access))
            continue;

        if (!r->order)
            return MEMORY_BUS_DEFERRED;
    }

    /*
     * Conservative domain broadcast.
     * Devices receive the original requested access class.
     */

    for (i = 0; i < bus->count; ++i) {
        const MemoryBusRegion *r = &bus->regions[i];

        if (r->type != MEMORY_BUS_MMIO)
            continue;

        if (!(r->permissions & access))
            continue;

        MemoryBusStatus status =
            r->order(r->opaque, domain, access);

        if (status != MEMORY_BUS_OK)
            return status;
    }

    return MEMORY_BUS_OK;
}


/* M3-0005D7D5B: conservative completion contract. */

MemoryBusStatus MemoryBusCompleteDevices(
    const MemoryBus *bus,
    MemoryBusOrderDomain domain,
    uint8_t access
)
{
    uint32_t i;

    if (!bus || !bus->sealed ||
        bus->count > MEMORY_BUS_MAX_REGIONS)
        return MEMORY_BUS_INVALID;

    if (domain < MEMORY_BUS_ORDER_OUTER ||
        domain > MEMORY_BUS_ORDER_SYSTEM)
        return MEMORY_BUS_INVALID;

    if (!access ||
        (access & ~(MEMORY_BUS_READ | MEMORY_BUS_WRITE)))
        return MEMORY_BUS_INVALID;

    /*
     * Preflight before invoking any callback.
     */

    for (i = 0; i < bus->count; ++i) {

        const MemoryBusRegion *r =
            &bus->regions[i];

        if (r->type != MEMORY_BUS_MMIO)
            continue;

        if (!(r->permissions & access))
            continue;

        if (!r->complete)
            return MEMORY_BUS_DEFERRED;
    }

    /*
     * Synchronize with backing-store operations.
     * This covers synchronous accesses through the bus,
     * not unregistered DMA or direct backing accesses.
     */

    memory_bus_lock();
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    memory_bus_unlock();

    /*
     * Device callbacks run outside the RAM lock.
     * A completion callback includes device ordering.
     */

    MemoryBusStatus pending = MEMORY_BUS_OK;

    for (i = 0; i < bus->count; ++i) {

        const MemoryBusRegion *r =
            &bus->regions[i];

        if (r->type != MEMORY_BUS_MMIO)
            continue;

        if (!(r->permissions & access))
            continue;

        MemoryBusStatus status =
            r->complete(r->opaque, domain, access);

        if (status == MEMORY_BUS_DEFERRED) {
            pending = MEMORY_BUS_DEFERRED;
            continue;
        }

        if (status != MEMORY_BUS_OK)
            return status;
    }

    if (pending != MEMORY_BUS_OK)
        return pending;

    /*
     * Synchronize with backing-store activity
     * performed by completion callbacks.
     */

    memory_bus_lock();
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    memory_bus_unlock();

    return MEMORY_BUS_OK;
}
