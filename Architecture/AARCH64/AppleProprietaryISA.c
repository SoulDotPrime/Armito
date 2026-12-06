#include "Includes/AppleProprietaryISA.h"
#include <stddef.h>

AppleISADecoded AppleProprietaryISADecode(
    uint32_t instruction)
{
    AppleISADecoded result = {0};

    result.instruction = instruction;
    switch (instruction & UINT32_C(0xFFFFFFE0)) {
    case UINT32_C(0x00201300):
        result.operation = APPLE_ISA_DC_INCPA4K;
        break;
    case UINT32_C(0x00201320):
        result.operation = APPLE_ISA_MAINTENANCE_PAGE;
        break;
    case UINT32_C(0x00201340):
        result.operation =
            APPLE_ISA_MAINTENANCE_ADDRESS_SPACE;
        break;
    default:
        break;
    }

    if (result.operation != APPLE_ISA_NONE) {
        result.status = APPLE_ISA_UNRESOLVED;
        return result;
    }

    if (instruction == UINT32_C(0x00201401)) {
        result.operation = APPLE_ISA_MAINTENANCE_ALL;
        result.status = APPLE_ISA_REFERENCE_CONFLICT;
        result.encoding_conflict = 1;
        return result;
    }

    result.amx = AppleAMXDecode(instruction);

    /*
     * Recognition does not establish physical
     * availability or authorize execution.
     */

    if (result.amx.status != APPLE_AMX_NOT_MATCHED) {

        result.operation = APPLE_ISA_AMX;

        switch (result.amx.status) {
        case APPLE_AMX_DECODED:
            result.status = APPLE_ISA_DECODED;
            result.operand_kind =
                APPLE_ISA_OPERAND_AMX;
            break;

        case APPLE_AMX_UNRESOLVED:
            result.status = APPLE_ISA_UNRESOLVED;
            break;

        case APPLE_AMX_REFERENCE_UNALLOCATED:
            result.status =
                APPLE_ISA_REFERENCE_UNALLOCATED;
            break;

        default:
            break;
        }

        return result;
    }

    /*
     * WKDM:
     * bits 4:0  = Xs
     * bits 9:5  = Xd
     * bit 10    = decompress
     */

    if ((instruction & UINT32_C(0xFFFFF800))
        == UINT32_C(0x00200800)) {

        result.operation =
            (instruction & UINT32_C(0x400))
                ? APPLE_ISA_WKDMD
                : APPLE_ISA_WKDMC;

        result.status = APPLE_ISA_DECODED;

        result.operand_kind =
            APPLE_ISA_OPERAND_REGISTER_PAIR;

        result.source_register =
            (uint8_t)(instruction & 31u);

        result.destination_register =
            (uint8_t)((instruction >> 5) & 31u);

        return result;
    }

    /*
     * GENTER:
     * QEMU reference: immediate width 5.
     * m1n1 reference: immediate width 4.
     * Preserve the conflict instead of selecting
     * an unverified architectural interpretation.
     */

    if ((instruction & UINT32_C(0xFFFFFFE0))
        == UINT32_C(0x00201420)) {

        result.operation = APPLE_ISA_GENTER;

        result.status =
            APPLE_ISA_REFERENCE_CONFLICT;

        result.operand_kind =
            APPLE_ISA_OPERAND_IMMEDIATE;

        result.immediate =
            (uint8_t)(instruction & 31u);

        result.encoding_conflict = 1;

        return result;
    }

    if (instruction == UINT32_C(0x00201400)) {

        result.operation = APPLE_ISA_GEXIT;
        result.status = APPLE_ISA_DECODED;

        return result;
    }

    if ((instruction & UINT32_C(0xFFFFFFFC))
        == UINT32_C(0x00201460)) {

        result.operation = APPLE_ISA_SDSB;
        result.status = APPLE_ISA_DECODED;

        result.operand_kind =
            APPLE_ISA_OPERAND_BARRIER_DOMAIN;

        result.barrier_domain =
            (uint8_t)(instruction & 3u);

        return result;
    }

    /*
     * Exact firmware-observed word.
     * Operand layout and semantics unresolved.
     */

    if (instruction == UINT32_C(0x00201440)) {

        result.operation = APPLE_ISA_AT_AS1ELX;
        result.status = APPLE_ISA_UNRESOLVED;

        return result;
    }

    return result;
}

const char *AppleProprietaryISAName(
    const AppleISADecoded *decoded)
{
    if (decoded == NULL)
        return NULL;

    switch (decoded->operation) {

    case APPLE_ISA_AMX:
        return AppleAMXOperationName(
            decoded->amx.operation
        );

    case APPLE_ISA_WKDMC:
        return "WKDMC";

    case APPLE_ISA_WKDMD:
        return "WKDMD";

    case APPLE_ISA_GENTER:
        return "GENTER";

    case APPLE_ISA_GEXIT:
        return "GEXIT";

    case APPLE_ISA_SDSB:
        return "SDSB";

    case APPLE_ISA_AT_AS1ELX:
        return "AT_AS1ELX";

    case APPLE_ISA_DC_INCPA4K:
        return "DC_INCPA4K";

    case APPLE_ISA_MAINTENANCE_PAGE:
        return "APPLE_MAINTENANCE_PAGE";

    case APPLE_ISA_MAINTENANCE_ADDRESS_SPACE:
        return "APPLE_MAINTENANCE_ADDRESS_SPACE";

    case APPLE_ISA_MAINTENANCE_ALL:
        return "APPLE_MAINTENANCE_ALL";

    default:
        return NULL;
    }
}
