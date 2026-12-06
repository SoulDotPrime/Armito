#include "Includes/AARCH64BitfieldExecution.h"

static uint64_t Mask(unsigned bits)
{
    if (bits>=64)
        return UINT64_MAX;

    return (UINT64_C(1)<<bits)-1;
}

static uint64_t RotateRight(
    uint64_t value,
    unsigned shift,
    unsigned width)
{
    value &= Mask(width);
    shift %= width;

    if (!shift)
        return value;

    return ((value>>shift) |
        (value<<(width-shift))) & Mask(width);
}

AARCH64BitfieldStatus AARCH64BitfieldExecute(
    AARCH64CPUState *cpu,
    uint32_t encoding)
{
    if (!cpu || cpu->exception.pending ||
        (cpu->pc&3u) || cpu->pc>UINT64_MAX-4u)
        return AARCH64_BITFIELD_INVALID;

    unsigned sf=encoding>>31;
    unsigned width=sf?64:32;
    unsigned n=(encoding>>22)&1u;
    unsigned rd=encoding&31u;
    unsigned rn=(encoding>>5)&31u;

    uint64_t source=0;
    uint64_t destination=0;
    uint64_t result=0;

    AARCH64CPUState shadow=*cpu;

    if ((encoding&0x1f800000u)==0x13000000u) {

        unsigned opc=(encoding>>29)&3u;
        unsigned immr=(encoding>>16)&63u;
        unsigned imms=(encoding>>10)&63u;

        if (n!=sf || opc==3 ||
            immr>=width || imms>=width)
            return AARCH64_BITFIELD_INVALID;

        if (AARCH64CPUStateReadGPR(
            &shadow,rn,width,
            AARCH64_GPR31_IS_ZERO,&source)!=0)
            return AARCH64_BITFIELD_INVALID;

        if (AARCH64CPUStateReadGPR(
            &shadow,rd,width,
            AARCH64_GPR31_IS_ZERO,&destination)!=0)
            return AARCH64_BITFIELD_INVALID;

        unsigned diff=(imms-immr)&(width-1);

        uint64_t wmask=RotateRight(
            Mask(imms+1),immr,width);

        uint64_t tmask=Mask(diff+1);

        uint64_t rotated=RotateRight(
            source,immr,width);

        uint64_t bot=rotated&wmask;

        switch (opc) {

            case 0: {
                uint64_t top=
                    ((source>>imms)&1u)
                    ?Mask(width):0;

                result=(top&~tmask)|(bot&tmask);
                break;
            }

            case 1:
                bot=(destination&~wmask)|
                    (rotated&wmask);

                result=(destination&~tmask)|
                    (bot&tmask);
                break;

            case 2:
                result=bot&tmask;
                break;

            default:
                return AARCH64_BITFIELD_INVALID;
        }

    } else if (
        (encoding&0x7fa00000u)==0x13800000u) {

        unsigned rm=(encoding>>16)&31u;
        unsigned shift=(encoding>>10)&63u;
        uint64_t second=0;

        if (n!=sf || shift>=width)
            return AARCH64_BITFIELD_INVALID;

        if (AARCH64CPUStateReadGPR(
            &shadow,rn,width,
            AARCH64_GPR31_IS_ZERO,&source)!=0)
            return AARCH64_BITFIELD_INVALID;

        if (AARCH64CPUStateReadGPR(
            &shadow,rm,width,
            AARCH64_GPR31_IS_ZERO,&second)!=0)
            return AARCH64_BITFIELD_INVALID;

        result=shift
            ?((second>>shift)|
              (source<<(width-shift)))
            :second;

    } else {
        return AARCH64_BITFIELD_UNSUPPORTED;
    }

    result &= Mask(width);

    if (AARCH64CPUStateWriteGPR(
        &shadow,rd,width,
        AARCH64_GPR31_IS_ZERO,result)!=0)
        return AARCH64_BITFIELD_INVALID;

    shadow.pc+=4;
    *cpu=shadow;

    return AARCH64_BITFIELD_OK;
}
