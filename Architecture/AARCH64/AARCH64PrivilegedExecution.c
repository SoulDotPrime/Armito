#include "Includes/AARCH64PrivilegedExecution.h"

AARCH64PrivStatus AARCH64PrivInitialize(
    AARCH64PrivContext *c,uint8_t el)
{
    if (!c || el>3)
        return AARCH64_PRIV_INVALID;

    *c=(AARCH64PrivContext){0};
    c->exception_level=el;
    c->initialized=1;

    return AARCH64_PRIV_OK;
}

AARCH64PrivStatus AARCH64PrivExecute(
    AARCH64PrivContext *c,
    AARCH64CPUState *cpu,
    const MemoryBus *bus,
    uint32_t e)
{
    if (!c || !c->initialized || !cpu ||
        c->exception_level>3 ||
        cpu->exception.pending ||
        (cpu->pc&3u) ||
        cpu->pc>UINT64_MAX-4u)
        return AARCH64_PRIV_INVALID;

    AARCH64CPUState s=*cpu;
    AARCH64PrivContext p=*c;

    unsigned rt=e&31u;
    uint64_t value=0;

    if (e==0xd503245fu) {

        if (!p.direct_entry)
            return AARCH64_PRIV_UNSUPPORTED;

    } else if ((e&0xfffff0ffu)==0xd50340dfu ||
               (e&0xfffff0ffu)==0xd50340ffu) {

        if (!p.exception_level)
            return AARCH64_PRIV_DENIED;

        unsigned mask=(e>>8)&15u;

        if ((e&0xffu)==0xdfu)
            p.daif|=(uint8_t)mask;
        else
            p.daif&=(uint8_t)~mask;

    } else if ((e&0xffffffe0u)==0xd5101080u) {

        if (!p.exception_level)
            return AARCH64_PRIV_DENIED;

        if (AARCH64CPUStateReadGPR(
            &s,rt,64,AARCH64_GPR31_IS_ZERO,&value))
            return AARCH64_PRIV_INVALID;

        p.os_lock=(uint8_t)(value&1u);

    } else if (
        (e&0xffffffe0u)==0xd51bd040u ||
        (e&0xffffffe0u)==0xd51bd060u ||
        (e&0xffffffe0u)==0xd518d080u ||
        (e&0xffffffe0u)==0xd53bd040u ||
        (e&0xffffffe0u)==0xd53bd060u ||
        (e&0xffffffe0u)==0xd538d080u) {

        uint32_t key=e&0xffdfffe0u;
        uint64_t *reg=0;
        unsigned read=(e>>21)&1u;

        if (key==0xd51bd040u)
            reg=&p.tpidr_el0;

        else if (key==0xd51bd060u) {

            if (!read && !p.exception_level)
                return AARCH64_PRIV_DENIED;

            reg=&p.tpidrro_el0;

        } else if (key==0xd518d080u) {

            if (!p.exception_level)
                return AARCH64_PRIV_DENIED;

            reg=&p.tpidr_el1;

        }

        if (!reg)
            return AARCH64_PRIV_UNSUPPORTED;

        if (read) {

            if (AARCH64CPUStateWriteGPR(
                &s,rt,64,AARCH64_GPR31_IS_ZERO,*reg))
                return AARCH64_PRIV_INVALID;

        } else {

            if (AARCH64CPUStateReadGPR(
                &s,rt,64,AARCH64_GPR31_IS_ZERO,&value))
                return AARCH64_PRIV_INVALID;

            *reg=value;

        }

    } else if ((e&0x1f200000u)==0x0b000000u) {

        unsigned width=(e>>31)?64u:32u;
        unsigned sub=(e>>30)&1u;
        unsigned flags=(e>>29)&1u;
        unsigned shift=(e>>22)&3u;
        unsigned amount=(e>>10)&63u;
        unsigned rn=(e>>5)&31u;
        unsigned rm=(e>>16)&31u;

        uint64_t a,b,result;

        uint64_t mask=width==64?
            UINT64_MAX:UINT32_MAX;

        uint64_t sign=UINT64_C(1)<<(width-1);

        if (shift==3 || amount>=width)
            return AARCH64_PRIV_INVALID;

        if (AARCH64CPUStateReadGPR(
            &s,rn,width,AARCH64_GPR31_IS_ZERO,&a) ||
            AARCH64CPUStateReadGPR(
            &s,rm,width,AARCH64_GPR31_IS_ZERO,&b))
            return AARCH64_PRIV_INVALID;

        if (shift==0)
            b=(b<<amount)&mask;

        else if (shift==1)
            b>>=amount;

        else if (amount) {

            uint64_t negative=b&sign;

            b>>=amount;

            if (negative)
                b|=mask^(mask>>amount);

        }

        result=(sub?a-b:a+b)&mask;

        if (flags) {

            unsigned carry=sub?
                a>=b:result<a;

            unsigned overflow=sub?
                (((a^b)&(a^result)&sign)!=0):
                (((~(a^b))&(a^result)&sign)!=0);

            s.nzcv=(uint8_t)(
                (result&sign?8u:0u) |
                (!result?4u:0u) |
                (carry?2u:0u) |
                (overflow?1u:0u));

        }

        if (AARCH64CPUStateWriteGPR(
            &s,rt,width,AARCH64_GPR31_IS_ZERO,result))
            return AARCH64_PRIV_INVALID;

    } else if ((e&0x3fc00000u)==0x39400000u) {

        unsigned size=1u<<(e>>30);
        unsigned rn=(e>>5)&31u;
        uint64_t base=0;

        if (AARCH64CPUStateReadGPR(
            &s,rn,64,AARCH64_GPR31_IS_SP,&base))
            return AARCH64_PRIV_INVALID;

        uint64_t offset=((e>>10)&4095u)*size;
        uint64_t address=base+offset;

        const MemoryBusRegion *region=
            bus?MemoryBusFind(bus,address):0;

        if (!region ||
            region->type==MEMORY_BUS_MMIO ||
            MemoryBusRead(bus,address,size,&value)
                !=MEMORY_BUS_OK) {

            c->fault_address=address;
            return AARCH64_PRIV_MEMORY_FAULT;

        }

        if (AARCH64CPUStateWriteGPR(
            &s,rt,size==8?64:32,
            AARCH64_GPR31_IS_ZERO,value))
            return AARCH64_PRIV_INVALID;

    } else {

        return AARCH64_PRIV_UNSUPPORTED;

    }

    s.pc+=4u;
    p.direct_entry=0;

    *cpu=s;
    *c=p;

    return AARCH64_PRIV_OK;
}
