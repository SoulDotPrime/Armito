#ifndef ARMITO_APPLE_UART_H
#define ARMITO_APPLE_UART_H

#include <stdint.h>

#define APPLE_UART_BASE UINT64_C(0x2A1200000)
#define APPLE_UART_IRQ 757u
#define APPLE_UART_FIFO_CAPACITY 256u

typedef enum {
    APPLE_UART_OK = 0,
    APPLE_UART_INVALID,
    APPLE_UART_UNSUPPORTED,
    APPLE_UART_EMPTY,
    APPLE_UART_FULL
} AppleUARTStatus;

typedef struct {
    uint32_t ulcon;
    uint32_t ucon;
    uint32_t ufcon;
    uint32_t umcon;
    uint32_t ubrdiv;
    uint32_t error;
    uint32_t pending;
    uint16_t rx_head, rx_count;
    uint16_t tx_head, tx_count;
    uint8_t rx[APPLE_UART_FIFO_CAPACITY];
    uint8_t tx[APPLE_UART_FIFO_CAPACITY];
    uint8_t initialized;
} AppleUART;

int AppleUARTInitialize(AppleUART *uart);
AppleUARTStatus AppleUARTRead(
    AppleUART *, uint64_t, unsigned, uint64_t *);
AppleUARTStatus AppleUARTWrite(
    AppleUART *, uint64_t, unsigned, uint64_t);
AppleUARTStatus AppleUARTReceive(AppleUART *, uint8_t);
AppleUARTStatus AppleUARTTransmit(AppleUART *, uint8_t *);
int AppleUARTIRQPending(const AppleUART *);

#endif
