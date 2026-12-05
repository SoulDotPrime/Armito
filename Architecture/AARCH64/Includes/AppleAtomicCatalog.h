#ifndef ARMITO_APPLE_ATOMIC_CATALOG_H
#define ARMITO_APPLE_ATOMIC_CATALOG_H

#include "AppleAtomic.h"
#include "../../../Decoder/AARCH64/Catalog/AARCH64Catalog.h"

AppleAtomicStatus AppleAtomicDecodeWithProfile(
    uint32_t encoding,
    const AARCH64CatalogGuestProfile *profile,
    AppleAtomicInstruction *instruction
);


/*
 * CASP descriptor validated against the active
 * architectural catalog and guest feature profile.
 */
AppleAtomicStatus AppleAtomicDecodePairWithProfile(
    uint32_t encoding,
    const AARCH64CatalogGuestProfile *profile,
    AppleAtomicPairInstruction *instruction
);

#endif
