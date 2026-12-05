#include "Includes/AppleMMU.h"

#define BIT(N) (1ULL << (N))

static uint64_t mask64(unsigned bits)
{
    return bits >= 64u
        ? UINT64_MAX
        : ((1ULL << bits) - 1ULL);
}

void AppleMMUInvalidateAll(AppleMMU *mmu)
{
    unsigned i;

    if (!mmu)
        return;

    for (i = 0; i < APPLE_TLB_ENTRIES; i++)
        mmu->tlb[i].valid = 0;
}

void AppleMMUInvalidateVA(
    AppleMMU *mmu,
    uint64_t va
)
{
    unsigned i;

    if (!mmu)
        return;

    /*
     * Conservative invalidation of every cached
     * fragment belonging to the same mapping.
     */
    for (i = 0; i < APPLE_TLB_ENTRIES; i++) {
        AppleTLBEntry *e = &mmu->tlb[i];

        if (e->valid && e->mapping_size) {
            uint64_t mask = ~(e->mapping_size - 1);

            if ((e->virtual_page & mask) ==
                (va & mask))
                e->valid = 0;
        }
    }
}

int AppleMMUInit(
    AppleMMU *mmu,
    AppleMMUReadPhysical64 read64,
    void *opaque
)
{
    if (!mmu || !read64)
        return 0;

    mmu->regs = (AppleMMURegisters){0};
    mmu->read64 = read64;
    mmu->opaque = opaque;

    mmu->hits = 0;
    mmu->misses = 0;
    mmu->walks = 0;
    mmu->faults = 0;

    AppleMMUInvalidateAll(mmu);

    return 1;
}

int AppleMMUConfigure(
    AppleMMU *mmu,
    const AppleMMURegisters *regs
)
{
    if (!mmu || !regs)
        return 0;

    mmu->regs = *regs;

    AppleMMUInvalidateAll(mmu);

    return 1;
}

static unsigned physical_bits(uint64_t tcr)
{
    static const uint8_t widths[] = {
        32, 36, 40, 42, 44, 48, 0, 0
    };

    return widths[(tcr >> 32) & 7u];
}

static AppleMMUStatus walk(
    AppleMMU *mmu,
    uint64_t va,
    uint8_t el,
    AppleMMUResult *r
)
{
    uint64_t tcr = mmu->regs.tcr;
    uint64_t sctlr = mmu->regs.sctlr;

    uint64_t ttbr;
    uint64_t table;
    uint64_t pa_mask;
    uint64_t desc;
    uint64_t size;

    unsigned upper;
    unsigned tsz;
    unsigned bits;
    unsigned pabits;
    unsigned level;
    unsigned first;
    unsigned rootbits;
    unsigned shift;
    unsigned index;
    unsigned ap;
    unsigned attr;

    unsigned deny_user = 0;
    unsigned deny_write = 0;
    unsigned pxn_table = 0;
    unsigned uxn_table = 0;
    unsigned user_access;
    unsigned writable;

    uint8_t permissions;

    /*
     * Initial EL1 stage-1 subset:
     * 16 KiB, little-endian, <=48-bit PA/VA.
     * Unsupported modes are rejected explicitly.
     */
    if ((sctlr & (BIT(25) | BIT(24))) ||
        (tcr & (BIT(59) | BIT(39) | BIT(40) |
                BIT(41) | BIT(42) | BIT(43) |
                BIT(51) | BIT(52))))
        return APPLE_MMU_UNSUPPORTED;

    upper = (unsigned)(va >> 63);

    if (upper) {
        tsz = (tcr >> 16) & 63u;
        ttbr = mmu->regs.ttbr1;

        if (((tcr >> 30) & 3u) != 1u)
            return APPLE_MMU_UNSUPPORTED;

        if (tcr & BIT(23))
            return APPLE_MMU_TRANSLATION_FAULT;
    } else {
        tsz = tcr & 63u;
        ttbr = mmu->regs.ttbr0;

        if (((tcr >> 14) & 3u) != 2u)
            return APPLE_MMU_UNSUPPORTED;

        if (tcr & BIT(7))
            return APPLE_MMU_TRANSLATION_FAULT;
    }

    bits = 64u - tsz;

    if (bits < 25u || bits > 48u)
        return APPLE_MMU_UNSUPPORTED;

    if (upper) {
        if ((va & ~mask64(bits)) != ~mask64(bits))
            return APPLE_MMU_ADDRESS_FAULT;
    } else {
        if (va & ~mask64(bits))
            return APPLE_MMU_ADDRESS_FAULT;
    }

    pabits = physical_bits(tcr);

    if (!pabits)
        return APPLE_MMU_UNSUPPORTED;

    pa_mask = mask64(pabits);

    first = 4u - ((bits - 14u + 10u) / 11u);

    rootbits = bits - (14u + 11u * (3u - first));

    if (ttbr & (mask64(48u) & ~pa_mask))
        return APPLE_MMU_ADDRESS_FAULT;

    table = ttbr & pa_mask &
            ~mask64(rootbits + 3u);

    mmu->walks++;

    for (level = first; level <= 3u; level++) {
        shift = 14u + 11u * (3u - level);

        index = (unsigned)(
            (va >> shift) &
            mask64(level == first ? rootbits : 11u)
        );

        if (!mmu->read64(
            mmu->opaque,
            table + (uint64_t)index * 8u,
            &desc
        ))
            return APPLE_MMU_EXTERNAL_FAULT;

        if (!(desc & 1u))
            return APPLE_MMU_TRANSLATION_FAULT;

        if (level < 3u && (desc & 3u) == 3u) {
            if (desc & (mask64(48u) &
                        ~pa_mask &
                        ~mask64(14u)))
                return APPLE_MMU_ADDRESS_FAULT;

            /*
             * Hierarchical permissions.
             * HPD0/HPD1 disable table restrictions.
             */
            if (!(tcr & BIT(upper ? 42 : 41))) {
                pxn_table |= !!(desc & BIT(59));
                uxn_table |= !!(desc & BIT(60));
                deny_user |= !!(desc & BIT(61));
                deny_write |= !!(desc & BIT(62));
            }

            table = desc & pa_mask & ~mask64(14u);
            continue;
        }

        if (level == 3u) {
            if ((desc & 3u) != 3u)
                return APPLE_MMU_TRANSLATION_FAULT;
        } else {
            /*
             * Initial 16 KiB subset supports L2 blocks.
             * Other block levels are not assumed valid.
             */
            if (level != 2u || (desc & 3u) != 1u)
                return APPLE_MMU_UNSUPPORTED;
        }

        if (!(desc & BIT(10)))
            return APPLE_MMU_ACCESS_FAULT;

        size = 1ULL << shift;

        if (desc & (mask64(48u) &
                    ~pa_mask &
                    ~mask64(14u)))
            return APPLE_MMU_ADDRESS_FAULT;

        if (desc & (mask64(shift) & ~mask64(14u)))
            return APPLE_MMU_TRANSLATION_FAULT;

        ap = (desc >> 6) & 3u;

        user_access = (ap & 1u) && !deny_user;
        writable = !(ap & 2u) && !deny_write;

        permissions = 0;

        if (el == 1u || user_access) {
            permissions |= APPLE_MMU_READ;

            if (writable)
                permissions |= APPLE_MMU_WRITE;

            if (el == 0u) {
                if (!(desc & BIT(54)) && !uxn_table)
                    permissions |= APPLE_MMU_EXECUTE;
            } else {
                if (!(desc & BIT(53)) && !pxn_table)
                    permissions |= APPLE_MMU_EXECUTE;
            }
        }

        /* SCTLR_EL1.WXN */
        if ((sctlr & BIT(19)) && writable)
            permissions &= ~APPLE_MMU_EXECUTE;

        attr = (desc >> 2) & 7u;

        r->physical =
            (desc & pa_mask & ~(size - 1)) |
            (va & (size - 1));

        r->mapping_size = size;
        r->permissions = permissions;
        r->attribute =
            (uint8_t)(mmu->regs.mair >> (attr * 8u));

        r->level = (uint8_t)level;

        return APPLE_MMU_OK;
    }

    return APPLE_MMU_TRANSLATION_FAULT;
}

AppleMMUStatus AppleMMUTranslate(
    AppleMMU *mmu,
    uint64_t va,
    uint8_t el,
    uint8_t access,
    AppleMMUResult *result
)
{
    AppleMMUStatus status;
    AppleTLBEntry *entry;

    uint64_t page;
    unsigned slot;

    if (!mmu || !result || el > 1u ||
        (access != APPLE_MMU_READ &&
         access != APPLE_MMU_WRITE &&
         access != APPLE_MMU_EXECUTE))
        return APPLE_MMU_INVALID;

    *result = (AppleMMUResult){0};

    if (!(mmu->regs.sctlr & 1u)) {
        if (va >> 48) {
            mmu->faults++;
            return APPLE_MMU_ADDRESS_FAULT;
        }

        result->physical = va;
        result->mapping_size = APPLE_MMU_PAGE_SIZE;
        result->permissions = 7u;
        return APPLE_MMU_OK;
    }

    page = va & ~mask64(14u);

    slot = (unsigned)(
        ((page >> 14) ^ (page >> 32) ^ el) &
        (APPLE_TLB_ENTRIES - 1u)
    );

    entry = &mmu->tlb[slot];

    if (entry->valid &&
        entry->virtual_page == page &&
        entry->el == el) {

        mmu->hits++;

        result->physical =
            entry->physical_page | (va & mask64(14u));

        result->mapping_size = entry->mapping_size;
        result->permissions = entry->permissions;
        result->attribute = entry->attribute;
        result->level = entry->level;

    } else {
        mmu->misses++;

        status = walk(mmu, va, el, result);

        if (status != APPLE_MMU_OK) {
            mmu->faults++;
            return status;
        }

        entry->virtual_page = page;
        entry->physical_page =
            result->physical & ~mask64(14u);

        entry->mapping_size = result->mapping_size;
        entry->permissions = result->permissions;
        entry->attribute = result->attribute;
        entry->level = result->level;
        entry->el = el;
        entry->valid = 1;
    }

    if (!(result->permissions & access)) {
        mmu->faults++;
        return APPLE_MMU_PERMISSION_FAULT;
    }

    return APPLE_MMU_OK;
}
