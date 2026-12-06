#ifndef ARMITO_MEMORY_BUS_H
#define ARMITO_MEMORY_BUS_H

#include <stdint.h>
#include <stddef.h>

#define MEMORY_BUS_MAX_REGIONS 256u

#define MEMORY_BUS_READ  1u
#define MEMORY_BUS_WRITE 2u

typedef enum {
    MEMORY_BUS_OK = 0,
    MEMORY_BUS_INVALID,
    MEMORY_BUS_UNMAPPED,
    MEMORY_BUS_DENIED,
    MEMORY_BUS_OVERLAP,
    MEMORY_BUS_CAPACITY,
    MEMORY_BUS_BOUNDARY,
    MEMORY_BUS_DEVICE_FAULT,
    MEMORY_BUS_ALIGNMENT,
    MEMORY_BUS_ATOMIC_REJECTED,
    MEMORY_BUS_DEFERRED
} MemoryBusStatus;

typedef enum {
    MEMORY_BUS_RAM = 1,
    MEMORY_BUS_ROM,
    MEMORY_BUS_MMIO
} MemoryBusType;

typedef MemoryBusStatus (*MemoryBusReadCallback)(
    void *opaque,
    uint64_t offset,
    uint32_t size,
    uint64_t *value
);

typedef MemoryBusStatus (*MemoryBusWriteCallback)(
    void *opaque,
    uint64_t offset,
    uint32_t size,
    uint64_t value
);

typedef enum {
    MEMORY_BUS_ORDER_OUTER = 1,
    MEMORY_BUS_ORDER_NONSHAREABLE,
    MEMORY_BUS_ORDER_INNER,
    MEMORY_BUS_ORDER_SYSTEM
} MemoryBusOrderDomain;

/*
 * Access uses MEMORY_BUS_READ / MEMORY_BUS_WRITE.
 * Successful callbacks establish ordering, not completion.
 * Callbacks must tolerate repeated barrier requests.
 */
typedef MemoryBusStatus (*MemoryBusOrderCallback)(
    void *opaque,
    MemoryBusOrderDomain domain,
    uint8_t access
);

/*
 * Completion includes ordering and completion of relevant
 * prior operations. Callbacks must tolerate retries.
 *
 * No RAM lock is held during callback execution.
 */
typedef MemoryBusStatus (*MemoryBusCompleteCallback)(
    void *opaque,
    MemoryBusOrderDomain domain,
    uint8_t access
);

typedef struct {
    uint64_t base;
    uint64_t size;

    MemoryBusType type;
    uint8_t permissions;

    const uint8_t *read_backing;
    uint8_t *write_backing;

    MemoryBusReadCallback read;
    MemoryBusWriteCallback write;

    void *opaque;
    const char *name;
    MemoryBusOrderCallback order;
    MemoryBusCompleteCallback complete;
} MemoryBusRegion;

typedef struct {
    MemoryBusRegion regions[MEMORY_BUS_MAX_REGIONS];
    uint32_t count;
    uint8_t sealed;
} MemoryBus;


/*
 * Transform runs inside the shared RAM critical section.
 * It must not recursively access the MemoryBus.
 *
 * Return nonzero to accept the transaction.
 * Set write to zero to suppress the store.
 */
typedef int (*MemoryBusAtomicTransform)(
    void *opaque,
    uint64_t previous,
    uint64_t *next,
    uint8_t *write
);

MemoryBusStatus MemoryBusAtomicRMW(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    MemoryBusAtomicTransform transform,
    void *opaque,
    uint64_t *previous,
    uint8_t *written
);

void MemoryBusInit(MemoryBus *bus);

MemoryBusStatus MemoryBusRegister(
    MemoryBus *bus,
    const MemoryBusRegion *region
);

int MemoryBusSeal(MemoryBus *bus);

const MemoryBusRegion *MemoryBusFind(
    const MemoryBus *bus,
    uint64_t address
);

MemoryBusStatus MemoryBusRead(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t *value
);

MemoryBusStatus MemoryBusWrite(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t value
);


typedef struct {
    uint64_t low;
    uint64_t high;
} MemoryBusPair;

typedef struct {
    MemoryBusPair previous;
    uint8_t exchanged;
} MemoryBusPairResult;

/*
 * element_size: 4 or 8 bytes.
 * Total transaction: 8 or 16 bytes.
 * Uses the shared RAM serialization mechanism.
 */
MemoryBusStatus MemoryBusAtomicCompareExchangePair(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusPair expected,
    MemoryBusPair desired,
    MemoryBusPairResult *result
);


/* M3-0005D4A: conservative global RAM write generation. */
uint64_t MemoryBusWriteGeneration(void);


/* M3-0005D4B: local exclusive reservation token. */

typedef struct {
    const MemoryBus *bus;
    const uint8_t *backing;
    uint64_t address;
    uint64_t generation;
    uint32_t size;
    uint8_t valid;
    uint8_t pair;
} MemoryBusReservation;

void MemoryBusReservationClear(
    MemoryBusReservation *reservation
);

MemoryBusStatus MemoryBusExclusiveLoad(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    MemoryBusReservation *reservation,
    uint64_t *value
);


/*
 * M3-0005D4C: conditional exclusive RAM store.
 *
 * MEMORY_BUS_OK with status 0: store succeeded.
 * MEMORY_BUS_OK with status 1: reservation failed.
 * Other return values describe memory access errors.
 *
 * Reservation is consumed on every attempted store.
 */
MemoryBusStatus MemoryBusExclusiveStore(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t value,
    MemoryBusReservation *reservation,
    uint32_t *status
);


/* M3-0005D4D: paired exclusive RAM transactions.
 * element_size is 4 or 8 bytes.
 * Reservation size records the complete pair.
 */

MemoryBusStatus MemoryBusExclusiveLoadPair(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusReservation *reservation,
    MemoryBusPair *value
);

MemoryBusStatus MemoryBusExclusiveStorePair(
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusPair value,
    MemoryBusReservation *reservation,
    uint32_t *status
);

/*
 * Conservatively orders all relevant MMIO regions.
 * Topology must be sealed and immutable.
 * No RAM lock is held during device callbacks.
 */
MemoryBusStatus MemoryBusOrderDevices(
    const MemoryBus *bus,
    MemoryBusOrderDomain domain,
    uint8_t access
);

/*
 * Conservative completion of synchronous backing-store
 * operations and relevant registered MMIO devices.
 */
MemoryBusStatus MemoryBusCompleteDevices(
    const MemoryBus *bus,
    MemoryBusOrderDomain domain,
    uint8_t access
);

#endif
