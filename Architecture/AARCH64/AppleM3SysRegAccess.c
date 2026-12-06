#include "Includes/AppleM3SysRegAccess.h"

AppleM3SysRegAccessInfo
AppleM3SysRegClassify(uint16_t selector)
{
    AppleM3SysRegAccessInfo result = {0};

    result.legacy = AppleSysRegResolve(selector);

    if (result.legacy != NULL) {
        result.classification =
            APPLE_M3_SYSREG_LEGACY_DESCRIPTOR;

        return result;
    }

    result.candidate =
        AppleM3SysRegCandidateResolve(selector);

    if (result.candidate != NULL) {
        result.classification =
            APPLE_M3_SYSREG_METADATA_ONLY;
    }

    return result;
}
