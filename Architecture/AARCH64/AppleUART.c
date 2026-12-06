#include "Includes/AppleUART.h"

#define CAP APPLE_UART_FIFO_CAPACITY
#define RX_THRESHOLD (1u << 4)
#define TX_THRESHOLD (1u << 5)

static unsigned capacity(const AppleUART *u)
{
    return (u->ufcon & 1u) ? CAP : 1u;
}

static unsigned valid(const AppleUART *u)
{
    return u && u->initialized &&
           u->rx_count <= CAP &&
           u->tx_count <= CAP &&
           u->rx_head < CAP &&
           u->tx_head < CAP;
}

static void update(AppleUART *u)
{
    if (u->rx_count)
        u->pending |= RX_THRESHOLD;
    if (!u->tx_count)
        u->pending |= TX_THRESHOLD;
}

int AppleUARTInitialize(AppleUART *u)
{
    if (!u)
        return 0;

    *u = (AppleUART){0};
    u->initialized = 1;
    return 1;
}

int AppleUARTIRQPending(const AppleUART *u)
{
    if (!valid(u))
        return 0;

    return ((u->pending & RX_THRESHOLD) &&
            (u->ucon & (1u << 12))) ||
           ((u->pending & TX_THRESHOLD) &&
            (u->ucon & (1u << 13)));
}

AppleUARTStatus AppleUARTReceive(AppleUART *u, uint8_t byte)
{
    if (!valid(u))
        return APPLE_UART_INVALID;

    if (u->rx_count >= capacity(u)) {
        u->error |= 1u;
        return APPLE_UART_FULL;
    }

    u->rx[(u->rx_head + u->rx_count) % CAP] = byte;
    ++u->rx_count;
    update(u);
    return APPLE_UART_OK;
}

AppleUARTStatus AppleUARTTransmit(AppleUART *u, uint8_t *byte)
{
    if (!valid(u) || !byte)
        return APPLE_UART_INVALID;

    if (!u->tx_count)
        return APPLE_UART_EMPTY;

    *byte = u->tx[u->tx_head];
    u->tx_head = (u->tx_head + 1u) % CAP;
    --u->tx_count;
    update(u);
    return APPLE_UART_OK;
}

AppleUARTStatus AppleUARTRead(
    AppleUART *u, uint64_t offset, unsigned size, uint64_t *value)
{
    if (!valid(u) || !value ||
        (size != 1 && size != 4) ||
        (offset & 3u))
        return APPLE_UART_INVALID;

    if (size == 1 && offset != 0x24)
        return APPLE_UART_UNSUPPORTED;

    uint64_t v;

    switch (offset) {
    case 0x00: v = u->ulcon; break;
    case 0x04: v = u->ucon; break;
    case 0x08: v = u->ufcon; break;
    case 0x0c: v = u->umcon; break;
    case 0x10:
        v = u->pending |
            (u->rx_count ? 1u : 0u) |
            (u->tx_count < capacity(u) ? 2u : 0u) |
            (!u->tx_count ? 4u : 0u);
        break;
    case 0x14:
        v = u->error;
        break;
    case 0x18:
        v = (u->rx_count & 255u) |
            ((uint32_t)(u->tx_count & 255u) << 16) |
            (u->rx_count >= capacity(u) ? 1u << 8 : 0u) |
            (u->tx_count >= capacity(u) ? 1u << 24 : 0u);
        break;
    case 0x24:
        if (!u->rx_count)
            return APPLE_UART_EMPTY;

        v = u->rx[u->rx_head];
        u->rx_head = (u->rx_head + 1u) % CAP;
        --u->rx_count;
        update(u);
        break;
    case 0x28:
        v = u->ubrdiv;
        break;
    default:
        return APPLE_UART_UNSUPPORTED;
    }

    *value = v;
    return APPLE_UART_OK;
}

AppleUARTStatus AppleUARTWrite(
    AppleUART *u, uint64_t offset, unsigned size, uint64_t value)
{
    if (!valid(u) ||
        (size != 1 && size != 4) ||
        (offset & 3u))
        return APPLE_UART_INVALID;

    if (size == 1 && offset != 0x20)
        return APPLE_UART_UNSUPPORTED;

    uint32_t v = (uint32_t)value;

    switch (offset) {
    case 0x00:
        u->ulcon = v;
        break;
    case 0x04:
        u->ucon = v;
        update(u);
        break;
    case 0x08:
        if (!(v & 1u) &&
            ((u->rx_count > 1 && !(v & 2u)) ||
             (u->tx_count > 1 && !(v & 4u))))
            return APPLE_UART_UNSUPPORTED;

        if (v & 2u) {
            u->rx_head = u->rx_count = 0;
            u->error = 0;
        }

        if (v & 4u)
            u->tx_head = u->tx_count = 0;

        u->ufcon = v & ~6u;
        update(u);
        break;
    case 0x0c:
        u->umcon = v;
        break;
    case 0x10:
        u->pending &= ~(v & 0x3f8u);
        break;
    case 0x20:
        if (u->tx_count >= capacity(u))
            return APPLE_UART_FULL;

        u->tx[(u->tx_head + u->tx_count) % CAP] =
            (uint8_t)v;
        ++u->tx_count;
        break;
    case 0x28:
        u->ubrdiv = v;
        break;
    default:
        return APPLE_UART_UNSUPPORTED;
    }

    return APPLE_UART_OK;
}
