#include "ArmitoVerbose.h"

void ArmitoVerboseInitialize(
    ARMITO_VERBOSE_CONFIG *config,
    uint8_t armito_verbose,
    uint8_t apple_verbose
)
{
    if (!config)
        return;

    config->armito_verbose = !!armito_verbose;
    config->apple_verbose =
        !!apple_verbose && !armito_verbose;

    config->initialized = 1;
}

void ArmitoVerboseSet(
    ARMITO_VERBOSE_CONFIG *config,
    uint8_t enabled
)
{
    if (!config || !config->initialized)
        return;

    config->armito_verbose = !!enabled;

    if (enabled)
        config->apple_verbose = 0;
}

int ArmitoVerboseEnabled(
    const ARMITO_VERBOSE_CONFIG *config
)
{
    return config &&
           config->initialized &&
           config->armito_verbose;
}

int ArmitoAppleVerboseEnabled(
    const ARMITO_VERBOSE_CONFIG *config
)
{
    return config &&
           config->initialized &&
           config->apple_verbose &&
           !config->armito_verbose;
}
