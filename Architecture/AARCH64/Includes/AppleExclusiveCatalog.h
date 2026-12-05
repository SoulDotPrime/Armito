#ifndef ARMITO_APPLE_EXCLUSIVE_CATALOG_H
#define ARMITO_APPLE_EXCLUSIVE_CATALOG_H

#include "AppleExclusive.h"
#include "../../../Decoder/AARCH64/Catalog/AARCH64Catalog.h"

AppleExclusiveStatus AppleExclusiveDecodeWithProfile(
    uint32_t encoding,
    const AARCH64CatalogGuestProfile *profile,
    AppleExclusiveInstruction *instruction
);

#endif
