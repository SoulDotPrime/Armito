#include "Includes/AppleAIC.h"

/*
 * Serialized device-controller contract.
 * No concurrent MMIO access without external serialization.
 */

static uint32_t pending_word(
    const AppleAIC *aic,
    uint32_t word
)
{
    return (aic->hardware[word] |
            aic->software[word]) &
            ~aic->mask[word];
}

static void refresh_word(
    AppleAIC *aic,
    uint32_t word
)
{
    uint32_t bit = 1u << (word % 32u);
    uint32_t group = word / 32u;

    if (pending_word(aic, word))
        aic->active_words[group] |= bit;
    else
        aic->active_words[group] &= ~bit;
}

void AppleAICInit(AppleAIC *aic)
{
    uint32_t i;

    if (!aic)
        return;

    aic->config = 0;

    for (i = 0; i < APPLE_AIC_IRQS; i++)
        aic->irq_config[i] = 0;

    for (i = 0; i < APPLE_AIC_WORDS; i++) {
        aic->hardware[i] = 0;
        aic->software[i] = 0;
        aic->mask[i] = UINT32_MAX;
    }

    for (i = 0; i < 4; i++)
        aic->active_words[i] = 0;
}

AppleAICStatus AppleAICSetIRQ(
    AppleAIC *aic,
    uint32_t irq,
    uint8_t level
)
{
    uint32_t word;
    uint32_t bit;

    if (!aic || irq >= APPLE_AIC_IRQS)
        return APPLE_AIC_INVALID;

    word = irq / 32u;
    bit = 1u << (irq % 32u);

    if (level)
        aic->hardware[word] |= bit;
    else
        aic->hardware[word] &= ~bit;

    refresh_word(aic, word);

    return APPLE_AIC_OK;
}

int32_t AppleAICPending(const AppleAIC *aic)
{
    uint32_t group;

    if (!aic || !(aic->config & APPLE_AIC_ENABLE))
        return -1;

    for (group = 0; group < 4; group++) {
        uint32_t active = aic->active_words[group];

        if (active) {
            uint32_t word =
                group * 32u + __builtin_ctz(active);

            uint32_t pending = pending_word(aic, word);

            if (pending)
                return (int32_t)(
                    word * 32u + __builtin_ctz(pending)
                );
        }
    }

    return -1;
}

int AppleAICIRQLevel(const AppleAIC *aic)
{
    return AppleAICPending(aic) >= 0;
}

static int valid_access(
    const AppleAIC *aic,
    uint64_t offset,
    uint32_t size
)
{
    return aic &&
           size == 4u &&
           !(offset & 3u) &&
           offset < APPLE_AIC_MMIO_SIZE;
}

static int in_range(
    uint64_t offset,
    uint32_t base,
    uint32_t count
)
{
    return offset >= base &&
           offset - base < (uint64_t)count * 4u;
}

AppleAICStatus AppleAICRead(
    AppleAIC *aic,
    uint64_t offset,
    uint32_t size,
    uint32_t *value
)
{
    int32_t irq;
    uint32_t word;

    if (!value || !valid_access(aic, offset, size))
        return APPLE_AIC_INVALID;

    switch (offset) {
    case APPLE_AIC_REVISION:
    case APPLE_AIC_CAPABILITY:
        *value = 0;
        return APPLE_AIC_OK;

    case APPLE_AIC_MAX_IRQ:
        *value = APPLE_AIC_IRQS;
        return APPLE_AIC_OK;

    case APPLE_AIC_CONFIG:
        *value = aic->config;
        return APPLE_AIC_OK;

    case APPLE_AIC_IACK:
        irq = AppleAICPending(aic);

        if (irq < 0) {
            *value = 0;
            return APPLE_AIC_OK;
        }

        word = (uint32_t)irq / 32u;

        aic->mask[word] |=
            1u << ((uint32_t)irq % 32u);

        refresh_word(aic, word);

        *value = APPLE_AIC_EVENT_IRQ | (uint32_t)irq;
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_IRQ_CFG,
                 APPLE_AIC_IRQS)) {
        *value = aic->irq_config[
            (offset - APPLE_AIC_IRQ_CFG) / 4u
        ];
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_HW_STATE,
                 APPLE_AIC_WORDS)) {
        *value = aic->hardware[
            (offset - APPLE_AIC_HW_STATE) / 4u
        ];
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_MASK_SET,
                 APPLE_AIC_WORDS)) {
        *value = aic->mask[
            (offset - APPLE_AIC_MASK_SET) / 4u
        ];
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_MASK_CLEAR,
                 APPLE_AIC_WORDS)) {
        *value = aic->mask[
            (offset - APPLE_AIC_MASK_CLEAR) / 4u
        ];
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_SW_SET,
                 APPLE_AIC_WORDS)) {
        *value = aic->software[
            (offset - APPLE_AIC_SW_SET) / 4u
        ];
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_SW_CLEAR,
                 APPLE_AIC_WORDS)) {
        *value = aic->software[
            (offset - APPLE_AIC_SW_CLEAR) / 4u
        ];
        return APPLE_AIC_OK;
    }

    return APPLE_AIC_UNIMPLEMENTED;
}

AppleAICStatus AppleAICWrite(
    AppleAIC *aic,
    uint64_t offset,
    uint32_t size,
    uint32_t value
)
{
    uint32_t word;

    if (!valid_access(aic, offset, size))
        return APPLE_AIC_INVALID;

    switch (offset) {
    case APPLE_AIC_REVISION:
    case APPLE_AIC_CAPABILITY:
    case APPLE_AIC_MAX_IRQ:
    case APPLE_AIC_IACK:
        return APPLE_AIC_OK;

    case APPLE_AIC_CONFIG:
        aic->config = value;
        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_IRQ_CFG,
                 APPLE_AIC_IRQS)) {
        aic->irq_config[
            (offset - APPLE_AIC_IRQ_CFG) / 4u
        ] = value;

        return APPLE_AIC_OK;
    }

    if (in_range(offset, APPLE_AIC_SW_SET,
                 APPLE_AIC_WORDS)) {
        word = (offset - APPLE_AIC_SW_SET) / 4u;
        aic->software[word] |= value;
    } else if (in_range(offset, APPLE_AIC_SW_CLEAR,
                        APPLE_AIC_WORDS)) {
        word = (offset - APPLE_AIC_SW_CLEAR) / 4u;
        aic->software[word] &= ~value;
    } else if (in_range(offset, APPLE_AIC_MASK_SET,
                        APPLE_AIC_WORDS)) {
        word = (offset - APPLE_AIC_MASK_SET) / 4u;
        aic->mask[word] |= value;
    } else if (in_range(offset, APPLE_AIC_MASK_CLEAR,
                        APPLE_AIC_WORDS)) {
        word = (offset - APPLE_AIC_MASK_CLEAR) / 4u;
        aic->mask[word] &= ~value;
    } else if (in_range(offset, APPLE_AIC_HW_STATE,
                        APPLE_AIC_WORDS)) {
        return APPLE_AIC_OK;
    } else {
        return APPLE_AIC_UNIMPLEMENTED;
    }

    refresh_word(aic, word);

    return APPLE_AIC_OK;
}
