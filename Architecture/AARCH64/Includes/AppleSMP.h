#ifndef ARMITO_APPLE_SMP_H
#define ARMITO_APPLE_SMP_H

#include <stdint.h>
#include "AppleCPUState.h"
#include "AARCH64CPUState.h"

#define APPLE_SMP_CPU_COUNT 8u
#define APPLE_SMP_CLUSTER_COUNT 2u

typedef enum {
    APPLE_SMP_OFFLINE = 0,
    APPLE_SMP_STARTING,
    APPLE_SMP_RUNNING,
    APPLE_SMP_WAITING,
    APPLE_SMP_STOPPED
} AppleSMPPhase;

typedef struct {
    uint32_t id;
    uint32_t affinity;
    uint32_t cluster;
    uint32_t enable_mask;
    uint32_t irq;
    uint32_t l2_size;
    uint64_t impl_base;
    uint64_t private_base;
    uint64_t acc_base;
    uint64_t cpm_base;
    uint8_t performance;
} AppleSMPTopology;

typedef struct {
    AARCH64CPUState architecture;
    AppleCPUState apple;
    uint64_t entry;
    uint32_t phase;
    uint32_t irq_level;
} AppleSMPVCPU;

typedef struct {
    AppleFastIPI ipi;
    AppleSMPVCPU cpu[APPLE_SMP_CPU_COUNT];
} AppleSMP;

const AppleSMPTopology *AppleSMPGetTopology(uint32_t id);

int AppleSMPInit(AppleSMP *smp);

int AppleSMPStart(
    AppleSMP *smp,
    uint32_t id,
    uint64_t entry
);

int AppleSMPActivate(AppleSMP *smp, uint32_t id);
int AppleSMPWait(AppleSMP *smp, uint32_t id);
int AppleSMPWake(AppleSMP *smp, uint32_t id);
int AppleSMPStop(AppleSMP *smp, uint32_t id);

AppleSMPPhase AppleSMPGetPhase(
    const AppleSMP *smp,
    uint32_t id
);


#define APPLE_SMP_IRQ_AIC             (1u << 0)
#define APPLE_SMP_IRQ_TIMER_PHYSICAL  (1u << 1)
#define APPLE_SMP_IRQ_TIMER_VIRTUAL   (1u << 2)

#define APPLE_SMP_IRQ_VALID_MASK \
    (APPLE_SMP_IRQ_AIC | \
     APPLE_SMP_IRQ_TIMER_PHYSICAL | \
     APPLE_SMP_IRQ_TIMER_VIRTUAL)

int AppleSMPSetIRQSource(
    AppleSMP *smp,
    uint32_t id,
    uint32_t source,
    uint8_t level
);

uint32_t AppleSMPIRQSources(
    const AppleSMP *smp,
    uint32_t id
);

int AppleSMPSetIRQ(
    AppleSMP *smp, uint32_t id, uint8_t level
);

int AppleSMPIRQLevel(
    const AppleSMP *smp, uint32_t id
);

uint32_t AppleSMPRunnableMask(const AppleSMP *smp);
uint32_t AppleSMPPollInterrupts(AppleSMP *smp);

#endif
