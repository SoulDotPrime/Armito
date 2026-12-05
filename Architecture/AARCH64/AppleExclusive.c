#include "Includes/AppleExclusive.h"

AppleExclusiveStatus AppleExclusiveDecode(
    uint32_t encoding,
    AppleExclusiveInstruction *instruction
)
{
    AppleExclusiveInstruction d = {0};
    uint8_t pair = 0;
    uint8_t load = 0;

    if (!instruction)
        return APPLE_EXCLUSIVE_INVALID;

    *instruction = d;

    d.base_register = APPLE_EXCLUSIVE_NO_REGISTER;
    d.data_register = APPLE_EXCLUSIVE_NO_REGISTER;
    d.pair_register = APPLE_EXCLUSIVE_NO_REGISTER;
    d.status_register = APPLE_EXCLUSIVE_NO_REGISTER;

    /* CLREX #imm4 */
    if ((encoding & 0xfffff0ffu) == 0xd503305fu) {
        d.operation = APPLE_EXCLUSIVE_CLEAR;
        d.clear_immediate = (encoding >> 8u) & 15u;
        *instruction = d;
        return APPLE_EXCLUSIVE_OK;
    }

    /* LDXR / LDAXR */
    if ((encoding & 0x3fff7c00u) == 0x085f7c00u) {
        load = 1;
        d.operation = APPLE_EXCLUSIVE_LOAD;
    }

    /* STXR / STLXR */
    else if ((encoding & 0x3fe07c00u) == 0x08007c00u) {
        d.operation = APPLE_EXCLUSIVE_STORE;
    }

    /* LDXP / LDAXP */
    else if ((encoding & 0xbfff0000u) == 0x887f0000u) {
        pair = 1;
        load = 1;
        d.operation = APPLE_EXCLUSIVE_LOAD_PAIR;
    }

    /* STXP / STLXP */
    else if ((encoding & 0xbfe00000u) == 0x88200000u) {
        pair = 1;
        d.operation = APPLE_EXCLUSIVE_STORE_PAIR;
    }

    else {
        return APPLE_EXCLUSIVE_INVALID;
    }

    d.element_bits = (uint8_t)(
        8u << ((encoding >> 30u) & 3u)
    );

    d.element_count = pair ? 2u : 1u;

    d.total_bytes = (uint8_t)(
        (d.element_bits / 8u) * d.element_count
    );

    d.base_register = (encoding >> 5u) & 31u;
    d.base_is_sp = d.base_register == 31u;

    d.data_register = encoding & 31u;
    d.data_is_zero = d.data_register == 31u;

    if (pair) {
        d.pair_register = (encoding >> 10u) & 31u;
        d.pair_is_zero = d.pair_register == 31u;
    }

    if (load) {
        d.acquire = (encoding >> 15u) & 1u;

        if (pair && d.data_register == d.pair_register)
            d.constrained_overlap = 1;
    } else {
        d.release = (encoding >> 15u) & 1u;

        d.status_register = (encoding >> 16u) & 31u;
        d.status_is_zero = d.status_register == 31u;

        if (d.status_register == d.data_register ||
            (pair && d.status_register == d.pair_register) ||
            (d.base_register != 31u &&
             d.status_register == d.base_register))
            d.constrained_overlap = 1;
    }

    *instruction = d;

    return APPLE_EXCLUSIVE_OK;
}
