#include "Includes/AppleM3SysRegCandidates.h"

static const AppleM3SysRegCandidate candidates[] = {
#include "AppleM3SysRegCandidates.inc"
};

size_t AppleM3SysRegCandidateCount(void)
{
    return sizeof(candidates) / sizeof(candidates[0]);
}

const AppleM3SysRegCandidate *
AppleM3SysRegCandidateAt(size_t index)
{
    if (index >= AppleM3SysRegCandidateCount())
        return NULL;

    return &candidates[index];
}

const AppleM3SysRegCandidate *
AppleM3SysRegCandidateResolve(uint16_t selector)
{
    size_t low = 0;
    size_t high = AppleM3SysRegCandidateCount();

    while (low < high) {
        size_t mid = low + (high - low) / 2;

        if (candidates[mid].selector < selector)
            low = mid + 1;
        else
            high = mid;
    }

    if (low < AppleM3SysRegCandidateCount() &&
        candidates[low].selector == selector)
        return &candidates[low];

    return NULL;
}

const AppleM3SysRegCandidate *
AppleM3SysRegCandidateResolveFields(
    unsigned op0,
    unsigned op1,
    unsigned crn,
    unsigned crm,
    unsigned op2)
{
    if (op0 > 3 || op1 > 7 ||
        crn > 15 || crm > 15 || op2 > 7)
        return NULL;

    uint16_t selector = (uint16_t)(
        (op0 << 14) |
        (op1 << 11) |
        (crn << 7) |
        (crm << 3) |
        op2
    );

    return AppleM3SysRegCandidateResolve(selector);
}
