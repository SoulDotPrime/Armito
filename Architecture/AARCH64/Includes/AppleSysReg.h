#ifndef ARMITO_APPLE_SYSREG_H
#define ARMITO_APPLE_SYSREG_H

#include <stdint.h>

#define APPLE_SYSREG_READ  1u
#define APPLE_SYSREG_WRITE 2u
#define APPLE_SYSREG_UNKNOWN_EL 255u

typedef struct {
    uint16_t encoding;
    const char *name;
    uint8_t permissions;
    uint8_t minimum_el;
} AppleSysRegDescriptor;

uint32_t AppleSysRegCount(void);

const AppleSysRegDescriptor *AppleSysRegAt(
    uint32_t index
);

const AppleSysRegDescriptor *AppleSysRegResolve(
    uint16_t encoding
);

const AppleSysRegDescriptor *AppleSysRegResolveFields(
    uint8_t op0,
    uint8_t op1,
    uint8_t crn,
    uint8_t crm,
    uint8_t op2
);

#endif
