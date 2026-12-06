#ifndef APPLE_AMX_DECODE_H
#define APPLE_AMX_DECODE_H

#include <stdint.h>

#define APPLE_AMX_SPACE_MASK UINT32_C(0xFFFFFC00)
#define APPLE_AMX_SPACE_BASE UINT32_C(0x00201000)

typedef enum {
    APPLE_AMX_NOT_MATCHED = 0,
    APPLE_AMX_DECODED,
    APPLE_AMX_UNRESOLVED,
    APPLE_AMX_REFERENCE_UNALLOCATED
} AppleAMXDecodeStatus;

typedef enum {
    APPLE_AMX_LDX = 0,
    APPLE_AMX_LDY,
    APPLE_AMX_STX,
    APPLE_AMX_STY,
    APPLE_AMX_LDZ,
    APPLE_AMX_STZ,
    APPLE_AMX_LDZI,
    APPLE_AMX_STZI,
    APPLE_AMX_EXTRX,
    APPLE_AMX_EXTRY,
    APPLE_AMX_FMA64,
    APPLE_AMX_FMS64,
    APPLE_AMX_FMA32,
    APPLE_AMX_FMS32,
    APPLE_AMX_MAC16,
    APPLE_AMX_FMA16,
    APPLE_AMX_FMS16,
    APPLE_AMX_SET,
    APPLE_AMX_CLR,
    APPLE_AMX_VECINT,
    APPLE_AMX_VECFP,
    APPLE_AMX_MATINT,
    APPLE_AMX_MATFP,
    APPLE_AMX_GENLUT,
    APPLE_AMX_OPERATION_COUNT
} AppleAMXOperation;

typedef enum {
    APPLE_AMX_OPERAND_NONE = 0,
    APPLE_AMX_OPERAND_X_REGISTER,
    APPLE_AMX_OPERAND_IMMEDIATE
} AppleAMXOperandKind;

typedef struct {
    AppleAMXDecodeStatus status;
    AppleAMXOperation operation;
    AppleAMXOperandKind operand_kind;

    uint32_t instruction;

    uint8_t operation_field;
    uint8_t operand_field;
    uint8_t memory_operation;
    uint8_t register_is_zero;
} AppleAMXDecoded;

AppleAMXDecoded AppleAMXDecode(uint32_t instruction);

const char *AppleAMXOperationName(
    AppleAMXOperation operation
);

#endif
