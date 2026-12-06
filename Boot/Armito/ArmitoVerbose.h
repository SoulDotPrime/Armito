#ifndef ARMITO_VERBOSE_H
#define ARMITO_VERBOSE_H

#include <stdint.h>

typedef struct {
    uint8_t armito_verbose;
    uint8_t apple_verbose;
    uint8_t initialized;
} ARMITO_VERBOSE_CONFIG;

void ArmitoVerboseInitialize(
    ARMITO_VERBOSE_CONFIG *config,
    uint8_t armito_verbose,
    uint8_t apple_verbose
);

void ArmitoVerboseSet(
    ARMITO_VERBOSE_CONFIG *config,
    uint8_t enabled
);

int ArmitoVerboseEnabled(
    const ARMITO_VERBOSE_CONFIG *config
);

int ArmitoAppleVerboseEnabled(
    const ARMITO_VERBOSE_CONFIG *config
);

#endif
