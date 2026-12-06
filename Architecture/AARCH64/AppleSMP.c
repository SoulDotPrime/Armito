#include "Includes/AppleSMP.h"

#define TOPO(ID,CL,IRQ,L2,P) { \
    ID, \
    ((CL) << 8) | ((ID) % 4u), \
    CL, \
    1u << (ID), \
    IRQ, \
    L2, \
    0x210050000ULL + \
        (CL) * 0x1000000ULL + \
        ((ID) % 4u) * 0x100000ULL, \
    0x210010000ULL + \
        (CL) * 0x1000000ULL + \
        ((ID) % 4u) * 0x100000ULL, \
    0x210F00000ULL + (CL) * 0x1000000ULL, \
    0x210E40000ULL + (CL) * 0x1000000ULL, \
    P \
}

static const AppleSMPTopology topology[] = {
    TOPO(0,0,65,0x400000,0),
    TOPO(1,0,68,0x400000,0),
    TOPO(2,0,71,0x400000,0),
    TOPO(3,0,74,0x400000,0),
    TOPO(4,1,92,0x1000000,1),
    TOPO(5,1,95,0x1000000,1),
    TOPO(6,1,98,0x1000000,1),
    TOPO(7,1,101,0x1000000,1)
};

const AppleSMPTopology *AppleSMPGetTopology(uint32_t id)
{
    return id < APPLE_SMP_CPU_COUNT
        ? &topology[id] : 0;
}

static int valid(const AppleSMP *smp, uint32_t id)
{
    return smp && id < APPLE_SMP_CPU_COUNT;
}

static int transition(
    AppleSMP *smp,
    uint32_t id,
    uint32_t from,
    uint32_t to
)
{
    if (!valid(smp, id))
        return 0;

    return __atomic_compare_exchange_n(
        &smp->cpu[id].phase,
        &from,
        to,
        0,
        __ATOMIC_ACQ_REL,
        __ATOMIC_ACQUIRE
    );
}

AppleSMPPhase AppleSMPGetPhase(
    const AppleSMP *smp,
    uint32_t id
)
{
    if (!valid(smp, id))
        return APPLE_SMP_OFFLINE;

    return (AppleSMPPhase)__atomic_load_n(
        &smp->cpu[id].phase,
        __ATOMIC_ACQUIRE
    );
}

int AppleSMPInit(AppleSMP *smp)
{
    uint32_t i;

    if (!smp)
        return 0;

    AppleFastIPIInit(&smp->ipi);

    for (i = 0; i < APPLE_SMP_CPU_COUNT; i++) {
        AppleSMPVCPU *v = &smp->cpu[i];

        if (AARCH64CPUStateReset(&v->architecture)
            != AARCH64_CPU_STATE_SUCCESS)
            return 0;

        if (AppleCPUStateInit(
            &v->apple, i, topology[i].affinity
        ) != APPLE_CPU_OK)
            return 0;

        if (AppleCPUStateBindIPI(
            &v->apple, &smp->ipi
        ) != APPLE_CPU_OK)
            return 0;

        v->entry = 0;

        __atomic_store_n(
            &v->irq_level, 0u, __ATOMIC_RELAXED
        );

        __atomic_store_n(
            &v->phase,
            APPLE_SMP_OFFLINE,
            __ATOMIC_RELAXED
        );
    }

    return 1;
}

/* Lifecycle operations require a serialized controller. */
int AppleSMPStart(
    AppleSMP *smp,
    uint32_t id,
    uint64_t entry
)
{
    AppleSMPVCPU *v;

    if (!valid(smp, id) || (entry & 3u))
        return 0;

    if (AppleSMPGetPhase(smp, id) != APPLE_SMP_OFFLINE)
        return 0;

    v = &smp->cpu[id];

    if (AARCH64CPUStateWritePC(
        &v->architecture, entry
    ) != AARCH64_CPU_STATE_SUCCESS)
        return 0;

    v->entry = entry;
    v->apple.exclusive = (MemoryBusReservation){0};

    return transition(
        smp, id,
        APPLE_SMP_OFFLINE,
        APPLE_SMP_STARTING
    );
}

int AppleSMPActivate(AppleSMP *smp, uint32_t id)
{
    return transition(
        smp, id,
        APPLE_SMP_STARTING,
        APPLE_SMP_RUNNING
    );
}

int AppleSMPWait(AppleSMP *smp, uint32_t id)
{
    if (!transition(
        smp, id,
        APPLE_SMP_RUNNING,
        APPLE_SMP_WAITING
    ))
        return 0;

    if (AppleFastIPIFIQ(&smp->ipi, id) ||
        AppleSMPIRQLevel(smp, id))
        AppleSMPWake(smp, id);

    return 1;
}

int AppleSMPWake(AppleSMP *smp, uint32_t id)
{
    if (!valid(smp, id))
        return 0;

    if (!AppleFastIPIFIQ(&smp->ipi, id) &&
        !AppleSMPIRQLevel(smp, id))
        return 0;

    return transition(
        smp, id,
        APPLE_SMP_WAITING,
        APPLE_SMP_RUNNING
    );
}

/*
 * The lifecycle controller must quiesce the target vCPU
 * before stopping it. Reservation tokens are owner-local.
 */
int AppleSMPStop(AppleSMP *smp, uint32_t id)
{
    if (!valid(smp, id))
        return 0;

    if (!transition(
        smp, id,
        APPLE_SMP_RUNNING,
        APPLE_SMP_STOPPED
    ) && !transition(
        smp, id,
        APPLE_SMP_WAITING,
        APPLE_SMP_STOPPED
    ))
        return 0;

    smp->cpu[id].apple.exclusive =
        (MemoryBusReservation){0};

    return 1;
}


int AppleSMPSetIRQSource(
    AppleSMP *smp,
    uint32_t id,
    uint32_t source,
    uint8_t level
)
{
    if (!valid(smp, id) ||
        !source ||
        (source & ~APPLE_SMP_IRQ_VALID_MASK) ||
        (source & (source - 1u)))
        return 0;

    if (level)
        __atomic_fetch_or(
            &smp->cpu[id].irq_level,
            source,
            __ATOMIC_ACQ_REL
        );
    else
        __atomic_fetch_and(
            &smp->cpu[id].irq_level,
            ~source,
            __ATOMIC_ACQ_REL
        );

    return 1;
}

uint32_t AppleSMPIRQSources(
    const AppleSMP *smp,
    uint32_t id
)
{
    if (!valid(smp, id))
        return 0;

    return __atomic_load_n(
        &smp->cpu[id].irq_level,
        __ATOMIC_ACQUIRE
    );
}

int AppleSMPSetIRQ(
    AppleSMP *smp,
    uint32_t id,
    uint8_t level
)
{
    return AppleSMPSetIRQSource(
        smp, id, APPLE_SMP_IRQ_AIC, level);
}

int AppleSMPIRQLevel(
    const AppleSMP *smp,
    uint32_t id
)
{
    return AppleSMPIRQSources(smp, id) != 0u;
}

uint32_t AppleSMPRunnableMask(const AppleSMP *smp)
{
    uint32_t i;
    uint32_t mask = 0;

    if (!smp)
        return 0;

    for (i = 0; i < APPLE_SMP_CPU_COUNT; i++)
        if (AppleSMPGetPhase(smp, i) == APPLE_SMP_RUNNING)
            mask |= 1u << i;

    return mask;
}

uint32_t AppleSMPPollInterrupts(AppleSMP *smp)
{
    uint32_t i;
    uint32_t mask = 0;

    if (!smp)
        return 0;

    for (i = 0; i < APPLE_SMP_CPU_COUNT; i++)
        if (AppleSMPWake(smp, i))
            mask |= 1u << i;

    return mask;
}
