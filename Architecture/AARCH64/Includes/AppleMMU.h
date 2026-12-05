#ifndef ARMITO_APPLE_MMU_H
#define ARMITO_APPLE_MMU_H

#include <stdint.h>

#define APPLE_MMU_PAGE_SHIFT 14u
#define APPLE_MMU_PAGE_SIZE  16384u
#define APPLE_TLB_ENTRIES    256u

#define APPLE_MMU_READ       1u
#define APPLE_MMU_WRITE      2u
#define APPLE_MMU_EXECUTE    4u

typedef enum {
    APPLE_MMU_OK = 0,
    APPLE_MMU_INVALID,
    APPLE_MMU_UNSUPPORTED,
    APPLE_MMU_ADDRESS_FAULT,
    APPLE_MMU_TRANSLATION_FAULT,
    APPLE_MMU_ACCESS_FAULT,
    APPLE_MMU_PERMISSION_FAULT,
    APPLE_MMU_EXTERNAL_FAULT
} AppleMMUStatus;

typedef int (*AppleMMUReadPhysical64)(
    void *opaque,
    uint64_t address,
    uint64_t *value
);

typedef struct {
    uint64_t sctlr;
    uint64_t tcr;
    uint64_t ttbr0;
    uint64_t ttbr1;
    uint64_t mair;
} AppleMMURegisters;

typedef struct {
    uint64_t physical;
    uint64_t mapping_size;
    uint8_t permissions;
    uint8_t attribute;
    uint8_t level;
} AppleMMUResult;

typedef struct {
    uint64_t virtual_page;
    uint64_t physical_page;
    uint64_t mapping_size;
    uint8_t permissions;
    uint8_t attribute;
    uint8_t level;
    uint8_t el;
    uint8_t valid;
} AppleTLBEntry;

typedef struct {
    AppleMMURegisters regs;
    AppleMMUReadPhysical64 read64;
    void *opaque;

    AppleTLBEntry tlb[APPLE_TLB_ENTRIES];

    uint64_t hits;
    uint64_t misses;
    uint64_t walks;
    uint64_t faults;
} AppleMMU;

int AppleMMUInit(
    AppleMMU *mmu,
    AppleMMUReadPhysical64 read64,
    void *opaque
);

void AppleMMUInvalidateAll(AppleMMU *mmu);

void AppleMMUInvalidateVA(
    AppleMMU *mmu,
    uint64_t va
);

int AppleMMUConfigure(
    AppleMMU *mmu,
    const AppleMMURegisters *regs
);

AppleMMUStatus AppleMMUTranslate(
    AppleMMU *mmu,
    uint64_t va,
    uint8_t el,
    uint8_t access,
    AppleMMUResult *result
);

#endif
