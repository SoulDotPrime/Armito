#ifndef ARMITO_AARCH64_SCALAR_CONTROL_H
#define ARMITO_AARCH64_SCALAR_CONTROL_H

#include "AARCH64CPUState.h"

typedef enum {
    AARCH64_SCALAR_OK=0,
    AARCH64_SCALAR_INVALID,
    AARCH64_SCALAR_UNSUPPORTED
} AARCH64ScalarStatus;

AARCH64ScalarStatus AARCH64ScalarControlExecute(
    AARCH64CPUState *cpu,uint32_t encoding);

#endif
