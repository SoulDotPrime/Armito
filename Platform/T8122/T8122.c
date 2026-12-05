#include "Includes/T8122.h"

static const T8122PlatformProfile profile = {
    ARMITO_T8122_CHIP_ID,
    "Apple M3",
    "j615ap",
    "mac15g",

    ARMITO_T8122_CPU_COUNT,
    ARMITO_T8122_PCORE_COUNT,
    ARMITO_T8122_ECORE_COUNT,
    ARMITO_T8122_ANE_CORES,

    16384u,
    (1u << T8122_COMPONENT_COUNT) - 1u,

    1u,
    1u,
    1u,
    1u
};

const T8122PlatformProfile *T8122GetProfile(void)
{
    return &profile;
}

int T8122ValidateProfile(
    const T8122PlatformProfile *p
)
{
    if (!p)
        return 0;

    if (p->chip_id != ARMITO_T8122_CHIP_ID)
        return 0;

    if (!p->soc_name || !p->board || !p->kernel_target)
        return 0;

    if (p->cpu_count != ARMITO_T8122_CPU_COUNT)
        return 0;

    if (p->performance_cores != ARMITO_T8122_PCORE_COUNT ||
        p->efficiency_cores != ARMITO_T8122_ECORE_COUNT)
        return 0;

    if (p->performance_cores + p->efficiency_cores
        != p->cpu_count)
        return 0;

    if (p->ane_cores != ARMITO_T8122_ANE_CORES)
        return 0;

    if (p->guest_page_size != 16384u)
        return 0;

    if (!p->arm64e || !p->pointer_auth ||
        !p->heterogeneous_cpu || !p->unified_memory)
        return 0;

    if (p->component_mask !=
        ((1u << T8122_COMPONENT_COUNT) - 1u))
        return 0;

    return 1;
}

int T8122HasComponent(
    const T8122PlatformProfile *p,
    T8122Component component
)
{
    if (!p || (unsigned int)component >=
        T8122_COMPONENT_COUNT)
        return 0;

    return (p->component_mask &
        (1u << (unsigned int)component)) != 0u;
}
