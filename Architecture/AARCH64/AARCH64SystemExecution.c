#include "Includes/AARCH64SystemExecution.h"

AARCH64SystemStatus AARCH64SystemInitialize(
    AARCH64SystemContext *context,
    uint8_t exception_level)
{
    if (!context)
        return AARCH64_SYSTEM_INVALID;

    context->initialized=0;
    context->exception_level=0;

    if (exception_level>3)
        return AARCH64_SYSTEM_INVALID;

    context->exception_level=exception_level;
    context->initialized=1;

    return AARCH64_SYSTEM_OK;
}

AARCH64SystemStatus AARCH64SystemExecute(
    const AARCH64SystemContext *context,
    AARCH64CPUState *cpu,
    uint32_t encoding)
{
    if (!context || !context->initialized ||
        context->exception_level>3 || !cpu ||
        cpu->exception.pending || (cpu->pc&3u))
        return AARCH64_SYSTEM_INVALID;

    uint32_t operation=encoding&0xfff00000u;

    int read=operation==0xd5300000u;
    int write=operation==0xd5100000u;

    if (!read && !write)
        return AARCH64_SYSTEM_UNSUPPORTED;

    uint8_t op0=(encoding>>19)&3u;
    uint8_t op1=(encoding>>16)&7u;
    uint8_t crn=(encoding>>12)&15u;
    uint8_t crm=(encoding>>8)&15u;
    uint8_t op2=(encoding>>5)&7u;
    uint8_t rt=encoding&31u;

    const AARCH64SysRegDescriptor *reg=
        AARCH64SysRegResolve(
            op0,op1,crn,crm,op2);

    if (!reg)
        return AARCH64_SYSTEM_UNSUPPORTED;

    AARCH64CPUState shadow=*cpu;

    uint64_t value=0;

    switch (reg->identity) {

        case AARCH64_SYSREG_ID_CURRENTEL:

            if (!read || !context->exception_level)
                return AARCH64_SYSTEM_ACCESS_DENIED;

            value=(uint64_t)context->exception_level<<2;

            break;

        case AARCH64_SYSREG_ID_NZCV:

            if (read) {
                value=(uint64_t)(shadow.nzcv&15u)<<28;
            } else {

                if (AARCH64CPUStateReadGPR(
                    &shadow,rt,64,
                    AARCH64_GPR31_IS_ZERO,&value)!=0)
                    return AARCH64_SYSTEM_INVALID;

                if (AARCH64CPUStateWriteNZCV(
                    &shadow,(uint8_t)((value>>28)&15u))!=0)
                    return AARCH64_SYSTEM_INVALID;
            }

            break;

        default:
            return AARCH64_SYSTEM_UNSUPPORTED;
    }

    if (read) {

        if (AARCH64CPUStateWriteGPR(
            &shadow,rt,64,
            AARCH64_GPR31_IS_ZERO,value)!=0)
            return AARCH64_SYSTEM_INVALID;
    }

    if (shadow.pc>UINT64_MAX-4u)
        return AARCH64_SYSTEM_INVALID;

    shadow.pc+=4u;

    *cpu=shadow;

    return AARCH64_SYSTEM_OK;
}
