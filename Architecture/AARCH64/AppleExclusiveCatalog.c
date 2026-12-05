#include "Includes/AppleExclusiveCatalog.h"
#include <string.h>

AppleExclusiveStatus AppleExclusiveDecodeWithProfile(
    uint32_t encoding,
    const AARCH64CatalogGuestProfile *profile,
    AppleExclusiveInstruction *instruction
)
{
    AARCH64CatalogMatch match;
    AARCH64CatalogResult result;
    AppleExclusiveInstruction decoded;
    const AARCH64CatalogGroup *group;
    const char *expected;

    if (!instruction)
        return APPLE_EXCLUSIVE_INVALID;

    *instruction = (AppleExclusiveInstruction){0};

    if (!profile)
        return APPLE_EXCLUSIVE_INVALID;

    if (AppleExclusiveDecode(encoding, &decoded)
        != APPLE_EXCLUSIVE_OK)
        return APPLE_EXCLUSIVE_INVALID;

    result = AARCH64CatalogLookupWithProfile(
        encoding, profile, &match
    );

    if (result != AARCH64_CATALOG_VALID_ENCODING ||
        !match.form ||
        match.form->group_count == 0)
        return APPLE_EXCLUSIVE_INVALID;

    group = AARCH64CatalogGetGroup(
        match.form->group_indices[
            match.form->group_count - 1u
        ]
    );

    if (!group || !group->name)
        return APPLE_EXCLUSIVE_INVALID;

    switch (decoded.operation) {
    case APPLE_EXCLUSIVE_LOAD:
    case APPLE_EXCLUSIVE_STORE:
        expected = "ldstexclr";
        break;

    case APPLE_EXCLUSIVE_LOAD_PAIR:
    case APPLE_EXCLUSIVE_STORE_PAIR:
        expected = "ldstexclp";
        break;

    case APPLE_EXCLUSIVE_CLEAR:
        expected = "barriers";
        break;

    default:
        return APPLE_EXCLUSIVE_INVALID;
    }

    if (decoded.operation != APPLE_EXCLUSIVE_CLEAR &&
        match.form->family !=
            AARCH64_CATALOG_FAMILY_LOAD_STORE)
        return APPLE_EXCLUSIVE_INVALID;

    if (strcmp(group->name, expected) != 0)
        return APPLE_EXCLUSIVE_INVALID;

    *instruction = decoded;

    return APPLE_EXCLUSIVE_OK;
}
