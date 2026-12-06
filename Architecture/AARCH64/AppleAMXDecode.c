#include "Includes/AppleAMXDecode.h"
#include <stddef.h>

static const char *const names[] = {
    "LDX", "LDY", "STX", "STY",
    "LDZ", "STZ", "LDZI", "STZI",
    "EXTRX", "EXTRY",
    "FMA64", "FMS64",
    "FMA32", "FMS32",
    "MAC16", "FMA16", "FMS16",
    "SET", "CLR",
    "VECINT", "VECFP",
    "MATINT", "MATFP", "GENLUT"
};

_Static_assert(
    sizeof(names) / sizeof(names[0])
        == APPLE_AMX_OPERATION_COUNT,
    "AMX operation table mismatch"
);

const char *AppleAMXOperationName(
    AppleAMXOperation operation)
{
    if ((unsigned)operation >= APPLE_AMX_OPERATION_COUNT)
        return NULL;

    return names[operation];
}

AppleAMXDecoded AppleAMXDecode(uint32_t instruction)
{
    AppleAMXDecoded result = {0};

    result.instruction = instruction;
    result.operation = APPLE_AMX_OPERATION_COUNT;

    if ((instruction & APPLE_AMX_SPACE_MASK)
        != APPLE_AMX_SPACE_BASE)
        return result;

    result.operation_field =
        (uint8_t)((instruction >> 5) & 31u);

    result.operand_field =
        (uint8_t)(instruction & 31u);

    unsigned op = result.operation_field;
    unsigned field = result.operand_field;

    if (op >= 23u) {
        result.status =
            APPLE_AMX_REFERENCE_UNALLOCATED;

        return result;
    }

    if (op == 17u) {
        if (field > 1u) {
            result.status = APPLE_AMX_UNRESOLVED;
            return result;
        }

        result.operation = field
            ? APPLE_AMX_CLR
            : APPLE_AMX_SET;

        result.operand_kind =
            APPLE_AMX_OPERAND_IMMEDIATE;

        result.status = APPLE_AMX_DECODED;

        return result;
    }

    result.operation = (AppleAMXOperation)(
        op < 17u ? op : op + 1u
    );

    result.operand_kind =
        APPLE_AMX_OPERAND_X_REGISTER;

    result.register_is_zero = field == 31u;
    result.memory_operation = op < 8u;
    result.status = APPLE_AMX_DECODED;

    return result;
}
