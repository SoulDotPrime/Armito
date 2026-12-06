#ifndef APPLE_M3_SYSREG_CANDIDATES_H
#define APPLE_M3_SYSREG_CANDIDATES_H

#include <stdint.h>
#include <stddef.h>

typedef enum {
    APPLE_M3_SYSREG_EVIDENCE_CENSUS_AND_BINARY = 1,
    APPLE_M3_SYSREG_EVIDENCE_CENSUS_ONLY = 2,
    APPLE_M3_SYSREG_EVIDENCE_FIRMWARE_ONLY = 3
} AppleM3SysRegEvidence;

typedef struct {
    uint16_t selector;
    const char *name;
    uint32_t mrs_occurrences;
    uint32_t msr_occurrences;
    uint8_t evidence_class;
} AppleM3SysRegCandidate;

size_t AppleM3SysRegCandidateCount(void);

const AppleM3SysRegCandidate *
AppleM3SysRegCandidateAt(size_t index);

const AppleM3SysRegCandidate *
AppleM3SysRegCandidateResolve(uint16_t selector);

const AppleM3SysRegCandidate *
AppleM3SysRegCandidateResolveFields(
    unsigned op0,
    unsigned op1,
    unsigned crn,
    unsigned crm,
    unsigned op2
);

#endif
