#ifndef ARMITO_PLATFORM_T8122_H
#define ARMITO_PLATFORM_T8122_H

#include <stdint.h>

#define ARMITO_T8122_CHIP_ID       0x8122u
#define ARMITO_T8122_CPU_COUNT     8u
#define ARMITO_T8122_PCORE_COUNT   4u
#define ARMITO_T8122_ECORE_COUNT   4u
#define ARMITO_T8122_ANE_CORES     16u

typedef enum {
    T8122_CORE_EFFICIENCY = 0,
    T8122_CORE_PERFORMANCE = 1
} T8122CoreClass;

typedef enum {
    T8122_COMPONENT_CPU = 0,
    T8122_COMPONENT_GPU,
    T8122_COMPONENT_ANE,
    T8122_COMPONENT_AIC,
    T8122_COMPONENT_PMGR,
    T8122_COMPONENT_DART,
    T8122_COMPONENT_ANS,
    T8122_COMPONENT_PCIE,
    T8122_COMPONENT_SPTM,
    T8122_COMPONENT_DCP,
    T8122_COMPONENT_COUNT
} T8122Component;

typedef struct {
    uint32_t chip_id;
    const char *soc_name;
    const char *board;
    const char *kernel_target;

    uint32_t cpu_count;
    uint32_t performance_cores;
    uint32_t efficiency_cores;
    uint32_t ane_cores;

    uint32_t guest_page_size;
    uint32_t component_mask;

    uint8_t arm64e;
    uint8_t pointer_auth;
    uint8_t heterogeneous_cpu;
    uint8_t unified_memory;
} T8122PlatformProfile;

const T8122PlatformProfile *T8122GetProfile(void);

int T8122ValidateProfile(
    const T8122PlatformProfile *profile
);

int T8122HasComponent(
    const T8122PlatformProfile *profile,
    T8122Component component
);

#endif
