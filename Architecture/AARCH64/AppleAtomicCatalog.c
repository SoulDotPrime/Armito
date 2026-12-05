#include "Includes/AppleAtomicCatalog.h"
#include <string.h>

AppleAtomicStatus AppleAtomicDecodeWithProfile(
    uint32_t encoding,
    const AARCH64CatalogGuestProfile *profile,
    AppleAtomicInstruction *instruction
)
{
    AARCH64CatalogMatch match;
    AARCH64CatalogResult result;
    AppleAtomicInstruction decoded;
    const AARCH64CatalogGroup *group;

    if (!instruction)
        return APPLE_ATOMIC_INVALID;

    *instruction = (AppleAtomicInstruction){0};

    if (!profile)
        return APPLE_ATOMIC_INVALID;

    result = AARCH64CatalogLookupWithProfile(
        encoding, profile, &match
    );

    if (result != AARCH64_CATALOG_VALID_ENCODING ||
        !match.form ||
        match.form->family != AARCH64_CATALOG_FAMILY_LOAD_STORE ||
        match.form->group_count == 0)
        return APPLE_ATOMIC_INVALID;

    group = AARCH64CatalogGetGroup(
        match.form->group_indices[
            match.form->group_count - 1u
        ]
    );

    if (!group || !group->name)
        return APPLE_ATOMIC_INVALID;

    if (AppleAtomicDecodeScalar(encoding, &decoded)
        != APPLE_ATOMIC_OK)
        return APPLE_ATOMIC_INVALID;

    if (strcmp(group->name,
               decoded.compare_exchange ? "comswap" : "memop") != 0)
        return APPLE_ATOMIC_INVALID;

    *instruction = decoded;

    return APPLE_ATOMIC_OK;
}


AppleAtomicStatus AppleAtomicDecodePairWithProfile(
    uint32_t encoding,
    const AARCH64CatalogGuestProfile *profile,
    AppleAtomicPairInstruction *instruction
)
{
    AARCH64CatalogMatch match;
    AARCH64CatalogResult result;
    AppleAtomicPairInstruction decoded;
    const AARCH64CatalogGroup *group;

    if (!instruction)
        return APPLE_ATOMIC_INVALID;

    *instruction = (AppleAtomicPairInstruction){0};

    if (!profile)
        return APPLE_ATOMIC_INVALID;

    result = AARCH64CatalogLookupWithProfile(
        encoding, profile, &match
    );

    if (result != AARCH64_CATALOG_VALID_ENCODING ||
        !match.form ||
        match.form->family != AARCH64_CATALOG_FAMILY_LOAD_STORE ||
        match.form->group_count == 0)
        return APPLE_ATOMIC_INVALID;

    group = AARCH64CatalogGetGroup(
        match.form->group_indices[
            match.form->group_count - 1u
        ]
    );

    if (!group || !group->name)
        return APPLE_ATOMIC_INVALID;

    if (AppleAtomicDecodePair(encoding, &decoded)
        != APPLE_ATOMIC_OK)
        return APPLE_ATOMIC_INVALID;

    if (strcmp(group->name,
               "comswappr") != 0)
        return APPLE_ATOMIC_INVALID;

    *instruction = decoded;

    return APPLE_ATOMIC_OK;
}
