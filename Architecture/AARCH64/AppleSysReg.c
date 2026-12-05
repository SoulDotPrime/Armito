#include "Includes/AppleSysReg.h"
#include "Includes/AARCH64SysReg.h"

static const AppleSysRegDescriptor catalog[] = {
#include "AppleSysRegCatalog.inc"
};

uint32_t AppleSysRegCount(void)
{
    return (uint32_t)(
        sizeof(catalog) / sizeof(catalog[0])
    );
}

const AppleSysRegDescriptor *AppleSysRegAt(
    uint32_t index
)
{
    if (index >= AppleSysRegCount())
        return 0;

    return &catalog[index];
}

const AppleSysRegDescriptor *AppleSysRegResolve(
    uint16_t encoding
)
{
    uint32_t low = 0;
    uint32_t high = AppleSysRegCount();

    while (low < high) {
        uint32_t mid = low + (high - low) / 2u;

        if (catalog[mid].encoding < encoding)
            low = mid + 1u;
        else
            high = mid;
    }

    if (low < AppleSysRegCount() &&
        catalog[low].encoding == encoding)
        return &catalog[low];

    return 0;
}

const AppleSysRegDescriptor *AppleSysRegResolveFields(
    uint8_t op0,
    uint8_t op1,
    uint8_t crn,
    uint8_t crm,
    uint8_t op2
)
{
    if (op0 > 3u || op1 > 7u ||
        crn > 15u || crm > 15u || op2 > 7u)
        return 0;

    return AppleSysRegResolve(
        AARCH64SysRegEncode(
            op0, op1, crn, crm, op2
        )
    );
}
