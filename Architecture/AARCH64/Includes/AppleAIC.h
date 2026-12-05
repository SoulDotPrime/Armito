#ifndef ARMITO_APPLE_AIC_H
#define ARMITO_APPLE_AIC_H

#include <stdint.h>

#define APPLE_AIC_BASE       0x2D1000000ULL
#define APPLE_AIC_EVENT_BASE 0x2D1040000ULL
#define APPLE_AIC_MMIO_SIZE  0x184000u

#define APPLE_AIC_IRQS       4096u
#define APPLE_AIC_WORDS      128u

#define APPLE_AIC_REVISION   0x0000u
#define APPLE_AIC_CAPABILITY 0x0004u
#define APPLE_AIC_MAX_IRQ    0x000Cu
#define APPLE_AIC_CONFIG     0x0014u
#define APPLE_AIC_IACK       0x1000u

#define APPLE_AIC_IRQ_CFG    0x10000u
#define APPLE_AIC_SW_SET     0x14000u
#define APPLE_AIC_SW_CLEAR   0x14200u
#define APPLE_AIC_MASK_SET   0x14400u
#define APPLE_AIC_MASK_CLEAR 0x14600u
#define APPLE_AIC_HW_STATE   0x14800u

#define APPLE_AIC_EVENT_IRQ  0x10000u
#define APPLE_AIC_ENABLE     1u

typedef enum {
    APPLE_AIC_OK = 0,
    APPLE_AIC_INVALID,
    APPLE_AIC_UNIMPLEMENTED
} AppleAICStatus;

typedef struct {
    uint32_t config;
    uint32_t irq_config[APPLE_AIC_IRQS];
    uint32_t hardware[APPLE_AIC_WORDS];
    uint32_t software[APPLE_AIC_WORDS];
    uint32_t mask[APPLE_AIC_WORDS];
    uint32_t active_words[4];
} AppleAIC;

void AppleAICInit(AppleAIC *aic);

AppleAICStatus AppleAICSetIRQ(
    AppleAIC *aic,
    uint32_t irq,
    uint8_t level
);

int32_t AppleAICPending(const AppleAIC *aic);
int AppleAICIRQLevel(const AppleAIC *aic);

AppleAICStatus AppleAICRead(
    AppleAIC *aic,
    uint64_t offset,
    uint32_t size,
    uint32_t *value
);

AppleAICStatus AppleAICWrite(
    AppleAIC *aic,
    uint64_t offset,
    uint32_t size,
    uint32_t value
);

#endif
