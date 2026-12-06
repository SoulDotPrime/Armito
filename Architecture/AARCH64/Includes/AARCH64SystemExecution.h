#ifndef ARMITO_AARCH64_SYSTEM_EXECUTION_H
#define ARMITO_AARCH64_SYSTEM_EXECUTION_H

#include "AARCH64CPUState.h"
#include "AARCH64SysReg.h"

typedef enum {
    AARCH64_SYSTEM_OK=0,
    AARCH64_SYSTEM_INVALID,
    AARCH64_SYSTEM_UNSUPPORTED,
    AARCH64_SYSTEM_ACCESS_DENIED
} AARCH64SystemStatus;

typedef struct {
    uint8_t exception_level;
    uint8_t initialized;
} AARCH64SystemContext;

AARCH64SystemStatus AARCH64SystemInitialize(
    AARCH64SystemContext *context,
    uint8_t exception_level);

AARCH64SystemStatus AARCH64SystemExecute(
    const AARCH64SystemContext *context,
    AARCH64CPUState *cpu,
    uint32_t encoding);

#endif
