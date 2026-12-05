#ifndef ARMITO_COMPATIBILITY_T8122_CPU_H
#define ARMITO_COMPATIBILITY_T8122_CPU_H

#include <stdint.h>
#include "../../../Platform/T8122/Includes/T8122.h"

typedef enum {
    T8122_CPU_BACKEND_UNAVAILABLE = 0,
    T8122_CPU_BACKEND_BINARY_TRANSLATION,
    T8122_CPU_BACKEND_NATIVE_VIRTUALIZATION
} T8122CPUBackend;

typedef enum {
    T8122_HOST_ISA_UNKNOWN = 0,
    T8122_HOST_ISA_X86_64,
    T8122_HOST_ISA_AARCH64
} T8122HostISA;

typedef struct {
    T8122HostISA isa;
    uint32_t logical_cpus;
    uint8_t virtualization_available;
    uint8_t arm64e_compatible;
    uint8_t translation_available;
} T8122CPUHostCapabilities;

typedef struct {
    T8122CPUBackend backend;
    uint32_t guest_cpus;
    uint32_t host_cpus;
    uint32_t guest_page_size;

    uint8_t requires_apple_sysregs;
    uint8_t requires_guest_mmu;
    uint8_t requires_pointer_auth;
    uint8_t requires_interrupt_model;
    uint8_t requires_smp_model;
} T8122CPUExecutionPlan;

int T8122CPUCreatePlan(
    const T8122PlatformProfile *guest,
    const T8122CPUHostCapabilities *host,
    T8122CPUExecutionPlan *plan
);

#endif
