#include "Includes/T8122CPU.h"

int T8122CPUCreatePlan(
    const T8122PlatformProfile *guest,
    const T8122CPUHostCapabilities *host,
    T8122CPUExecutionPlan *plan
)
{
    if (!plan)
        return 0;

    *plan = (T8122CPUExecutionPlan){0};

    if (!host || !T8122ValidateProfile(guest))
        return 0;

    if (!host->logical_cpus)
        return 0;

    plan->guest_cpus = guest->cpu_count;
    plan->host_cpus = host->logical_cpus;
    plan->guest_page_size = guest->guest_page_size;

    plan->requires_apple_sysregs = 1u;
    plan->requires_guest_mmu = 1u;
    plan->requires_pointer_auth = guest->pointer_auth;
    plan->requires_interrupt_model = 1u;
    plan->requires_smp_model = 1u;

    /*
     * A compatible ISA is necessary but not sufficient
     * for native Apple Silicon virtualization.
     *
     * Until platform virtualization is implemented,
     * select only an explicitly available translator.
     */
    if ((host->isa == T8122_HOST_ISA_X86_64 ||
         host->isa == T8122_HOST_ISA_AARCH64) &&
         host->translation_available) {
        plan->backend =
            T8122_CPU_BACKEND_BINARY_TRANSLATION;
        return 1;
    }

    plan->backend = T8122_CPU_BACKEND_UNAVAILABLE;
    return 0;
}
