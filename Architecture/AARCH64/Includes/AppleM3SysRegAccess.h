#ifndef APPLE_M3_SYSREG_ACCESS_H
#define APPLE_M3_SYSREG_ACCESS_H

#include "AppleSysReg.h"
#include "AppleM3SysRegCandidates.h"

typedef enum {
    APPLE_M3_SYSREG_UNKNOWN_SELECTOR = 0,
    APPLE_M3_SYSREG_METADATA_ONLY,
    APPLE_M3_SYSREG_LEGACY_DESCRIPTOR
} AppleM3SysRegAccessClass;

typedef struct {
    AppleM3SysRegAccessClass classification;

    const AppleSysRegDescriptor *legacy;
    const AppleM3SysRegCandidate *candidate;

    uint8_t semantic_execution_verified;
} AppleM3SysRegAccessInfo;

AppleM3SysRegAccessInfo
AppleM3SysRegClassify(uint16_t selector);

#endif
