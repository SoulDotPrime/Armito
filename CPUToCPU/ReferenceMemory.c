#include "Includes/ReferenceMemory.h"

static ArmitoReferenceMemoryStatus Resolve(
    ArmitoReferenceMemory *memory,
    uint64_t address,
    uint32_t size,
    uint8_t access,
    uint64_t *physical
)
{
    if (!memory || !memory->mmu || !memory->bus ||
        !physical || memory->el > 3)
        return ARMITO_REFMEM_INVALID;

    memory->fault_address = address;
    memory->translation_status = APPLE_MMU_OK;
    memory->bus_status = MEMORY_BUS_OK;

    if (!memory->bus->sealed)
        return ARMITO_REFMEM_INVALID;

    if (size != 1 && size != 2 &&
        size != 4 && size != 8)
        return ARMITO_REFMEM_INVALID;

    if (address > UINT64_MAX - (size - 1u))
        return ARMITO_REFMEM_INVALID;

    if (address & (size - 1u))
        return ARMITO_REFMEM_UNSUPPORTED;

    AppleMMUResult first, last;

    memory->translation_status = AppleMMUTranslate(
        memory->mmu, address,
        memory->el, access, &first
    );

    if (memory->translation_status != APPLE_MMU_OK)
        return ARMITO_REFMEM_TRANSLATION_FAULT;

    memory->translation_status = AppleMMUTranslate(
        memory->mmu, address + size - 1u,
        memory->el, access, &last
    );

    if (memory->translation_status != APPLE_MMU_OK)
        return ARMITO_REFMEM_TRANSLATION_FAULT;

    if (first.physical > UINT64_MAX - (size - 1u))
        return ARMITO_REFMEM_INVALID;

    if (last.physical != first.physical + size - 1u)
        return ARMITO_REFMEM_UNSUPPORTED;

    const MemoryBusRegion *region =
        MemoryBusFind(memory->bus, first.physical);

    if (!region)
        return ARMITO_REFMEM_ACCESS_FAULT;

    if (region != MemoryBusFind(
            memory->bus, last.physical))
        return ARMITO_REFMEM_UNSUPPORTED;

    if (region->type != MEMORY_BUS_RAM)
        return ARMITO_REFMEM_UNSUPPORTED;

    uint8_t required = access == APPLE_MMU_WRITE
        ? MEMORY_BUS_WRITE : MEMORY_BUS_READ;

    if (!(region->permissions & required))
        return ARMITO_REFMEM_ACCESS_FAULT;

    *physical = first.physical;

    return ARMITO_REFMEM_OK;
}

ArmitoReferenceMemoryStatus ArmitoReferenceMemoryRead(
    ArmitoReferenceMemory *memory,
    uint64_t address,
    uint32_t size,
    uint64_t *value
)
{
    if (!value)
        return ARMITO_REFMEM_INVALID;

    uint64_t physical;
    uint64_t temporary;

    ArmitoReferenceMemoryStatus status = Resolve(
        memory, address, size,
        APPLE_MMU_READ, &physical
    );

    if (status != ARMITO_REFMEM_OK)
        return status;

    memory->bus_status = MemoryBusRead(
        memory->bus, physical, size, &temporary
    );

    if (memory->bus_status != MEMORY_BUS_OK)
        return ARMITO_REFMEM_ACCESS_FAULT;

    *value = temporary;

    return ARMITO_REFMEM_OK;
}

ArmitoReferenceMemoryStatus ArmitoReferenceMemoryWrite(
    ArmitoReferenceMemory *memory,
    uint64_t address,
    uint32_t size,
    uint64_t value
)
{
    uint64_t physical;

    ArmitoReferenceMemoryStatus status = Resolve(
        memory, address, size,
        APPLE_MMU_WRITE, &physical
    );

    if (status != ARMITO_REFMEM_OK)
        return status;

    memory->bus_status = MemoryBusWrite(
        memory->bus, physical, size, value
    );

    return memory->bus_status == MEMORY_BUS_OK
        ? ARMITO_REFMEM_OK
        : ARMITO_REFMEM_ACCESS_FAULT;
}
