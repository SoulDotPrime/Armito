#ifndef APPLE_PROPRIETARY_ISA_H
#define APPLE_PROPRIETARY_ISA_H

#include <stdint.h>
#include "AppleAMXDecode.h"

typedef enum {
    APPLE_ISA_NOT_MATCHED = 0,
    APPLE_ISA_DECODED,
    APPLE_ISA_UNRESOLVED,
    APPLE_ISA_REFERENCE_UNALLOCATED,
    APPLE_ISA_REFERENCE_CONFLICT
} AppleISAStatus;

typedef enum {
    APPLE_ISA_NONE = 0,
    APPLE_ISA_AMX,
    APPLE_ISA_WKDMC,
    APPLE_ISA_WKDMD,
    APPLE_ISA_GENTER,
    APPLE_ISA_GEXIT,
    APPLE_ISA_SDSB,
    APPLE_ISA_AT_AS1ELX,
    APPLE_ISA_DC_INCPA4K,
    APPLE_ISA_MAINTENANCE_PAGE,
    APPLE_ISA_MAINTENANCE_ADDRESS_SPACE,
    APPLE_ISA_MAINTENANCE_ALL
} AppleISAOperation;

typedef enum {
    APPLE_ISA_OPERAND_NONE = 0,
    APPLE_ISA_OPERAND_AMX,
    APPLE_ISA_OPERAND_REGISTER_PAIR,
    APPLE_ISA_OPERAND_IMMEDIATE,
    APPLE_ISA_OPERAND_BARRIER_DOMAIN
} AppleISAOperandKind;

typedef struct {
    AppleISAStatus status;
    AppleISAOperation operation;
    AppleISAOperandKind operand_kind;

    uint32_t instruction;

    uint8_t source_register;
    uint8_t destination_register;
    uint8_t immediate;
    uint8_t barrier_domain;

    uint8_t execution_authorized;
    uint8_t physical_validation;
    uint8_t encoding_conflict;

    AppleAMXDecoded amx;
} AppleISADecoded;

AppleISADecoded AppleProprietaryISADecode(
    uint32_t instruction
);

const char *AppleProprietaryISAName(
    const AppleISADecoded *decoded
);

#endif
