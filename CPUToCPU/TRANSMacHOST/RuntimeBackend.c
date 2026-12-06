#include "Includes/RuntimeBackend.h"
#include "Includes/DecoderBinding.h"

#include <string.h>

ArmitoC2CStatus TRANSMacHOSTRuntimeInitialize(
    TRANSMacHOSTRuntime *runtime,
    uint32_t cpu_count)
{
    if (!runtime || !cpu_count ||
        cpu_count>ARMITO_C2C_MAX_CPUS)
        return ARMITO_C2C_INVALID_ARGUMENT;

    memset(runtime,0,sizeof(*runtime));

    runtime->cpu_count=cpu_count;
    runtime->initialized=1;

    return ARMITO_C2C_SUCCESS;
}

ArmitoC2CStatus TRANSMacHOSTRuntimeConfigureCPU(
    TRANSMacHOSTRuntime *runtime,
    uint32_t cpu_id,
    const AARCH64CPUState *initial,
    uint8_t el,
    AppleMMU *mmu,
    const MemoryBus *bus)
{
    if (!runtime || !runtime->initialized ||
        !initial || !mmu || !bus ||
        cpu_id>=runtime->cpu_count ||
        el>3 || (initial->pc&3u))
        return ARMITO_C2C_INVALID_ARGUMENT;

    TRANSMacHOSTRuntimeCPU next={0};

    next.cpu=*initial;

    if (AARCH64SystemInitialize(
        &next.system,el)!=AARCH64_SYSTEM_OK)
        return ARMITO_C2C_INVALID_STATE;

    if (AARCH64PrivInitialize(
        &next.privileged,el)!=AARCH64_PRIV_OK)
        return ARMITO_C2C_INVALID_STATE;

    next.memory.mmu=mmu;
    next.memory.bus=bus;
    next.memory.el=el;
    next.initialized=1;

    runtime->cpu[cpu_id]=next;

    return ARMITO_C2C_SUCCESS;
}

static ArmitoC2CStatus Fetch(
    TRANSMacHOSTRuntimeCPU *slot,
    uint32_t *encoding)
{
    AppleMMUResult translation={0};
    uint64_t value=0;

    if (slot->cpu.pc&3u)
        return ARMITO_C2C_INVALID_STATE;

    if (AppleMMUTranslate(
        slot->memory.mmu,
        slot->cpu.pc,
        slot->memory.el,
        APPLE_MMU_EXECUTE,
        &translation)!=APPLE_MMU_OK)
        return ARMITO_C2C_BACKEND_ERROR;

    const MemoryBusRegion *region=MemoryBusFind(
        slot->memory.bus,translation.physical);

    if (!region || region->type==MEMORY_BUS_MMIO)
        return ARMITO_C2C_BACKEND_ERROR;

    if (MemoryBusRead(
        slot->memory.bus,
        translation.physical,4,&value
    )!=MEMORY_BUS_OK)
        return ARMITO_C2C_BACKEND_ERROR;

    *encoding=(uint32_t)value;

    return ARMITO_C2C_SUCCESS;
}

static ArmitoC2CStatus ExecuteLoad(
    TRANSMacHOSTRuntimeCPU *slot,
    uint32_t encoding)
{
    unsigned size=1u<<(encoding>>30);
    unsigned rn=(encoding>>5)&31u;
    unsigned rt=encoding&31u;

    uint64_t base=0,value=0;
    uint64_t offset=((encoding>>10)&4095u)*size;

    AARCH64CPUState next=slot->cpu;

    if (AARCH64CPUStateReadGPR(
        &next,rn,64,AARCH64_GPR31_IS_SP,&base))
        return ARMITO_C2C_INVALID_STATE;

    if (base>UINT64_MAX-offset ||
        next.pc>UINT64_MAX-4)
        return ARMITO_C2C_BACKEND_ERROR;

    if (ArmitoReferenceMemoryRead(
        &slot->memory,base+offset,size,&value
    )!=ARMITO_REFMEM_OK)
        return ARMITO_C2C_BACKEND_ERROR;

    if (AARCH64CPUStateWriteGPR(
        &next,rt,size==8?64:32,
        AARCH64_GPR31_IS_ZERO,value))
        return ARMITO_C2C_INVALID_STATE;

    next.pc+=4;
    slot->cpu=next;

    return ARMITO_C2C_SUCCESS;
}

static ArmitoC2CStatus ExecuteInstruction(
    TRANSMacHOSTRuntimeCPU *slot,
    uint32_t encoding)
{
    if ((encoding&0x3fc00000u)==0x39400000u)
        return ExecuteLoad(slot,encoding);

    AARCH64PrivStatus privileged=
        AARCH64PrivExecute(
            &slot->privileged,
            &slot->cpu,
            NULL,encoding
        );

    if (privileged==AARCH64_PRIV_OK)
        return ARMITO_C2C_SUCCESS;

    if (privileged!=AARCH64_PRIV_UNSUPPORTED)
        return ARMITO_C2C_BACKEND_ERROR;

    AARCH64SystemStatus system=
        AARCH64SystemExecute(
            &slot->system,&slot->cpu,encoding);

    if (system==AARCH64_SYSTEM_OK)
        return ARMITO_C2C_SUCCESS;

    if (system!=AARCH64_SYSTEM_UNSUPPORTED)
        return ARMITO_C2C_BACKEND_ERROR;

    AARCH64BitfieldStatus bitfield=
        AARCH64BitfieldExecute(
            &slot->cpu,encoding);

    if (bitfield==AARCH64_BITFIELD_OK)
        return ARMITO_C2C_SUCCESS;

    if (bitfield!=AARCH64_BITFIELD_UNSUPPORTED)
        return ARMITO_C2C_BACKEND_ERROR;

    AARCH64ScalarStatus scalar=
        AARCH64ScalarControlExecute(
            &slot->cpu,encoding);

    if (scalar==AARCH64_SCALAR_OK)
        return ARMITO_C2C_SUCCESS;

    if (scalar!=AARCH64_SCALAR_UNSUPPORTED)
        return ARMITO_C2C_BACKEND_ERROR;

    ArmitoIRContext ir;

    uint8_t instruction[4];

    for (unsigned i=0;i<4;i++)
        instruction[i]=(uint8_t)(encoding>>(i*8u));

    if (TRANSMacHOSTDecodeBuffer(
        instruction,4,slot->cpu.pc,&ir
    )!=ARMITO_IR_SUCCESS)
        return ARMITO_C2C_NOT_SUPPORTED;

    ArmitoReferenceOptions options={
        .memory=&slot->memory,
        .instruction_bytes=4
    };

    ArmitoReferenceResult result={0};

    if (ArmitoReferenceExecuteExtended(
        &ir,1,&slot->cpu,&options,&result
    )!=ARMITO_REF_SUCCESS)
        return ARMITO_C2C_BACKEND_ERROR;

    return ARMITO_C2C_SUCCESS;
}

ArmitoC2CStatus TRANSMacHOSTRuntimeDispatch(
    void *opaque,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response)
{
    TRANSMacHOSTRuntime *runtime=opaque;

    if (!runtime || !runtime->initialized ||
        !request || !response ||
        request->cpu_id>=runtime->cpu_count)
        return ARMITO_C2C_INVALID_ARGUMENT;

    TRANSMacHOSTRuntimeCPU *slot=
        &runtime->cpu[request->cpu_id];

    if (!slot->initialized)
        return ARMITO_C2C_NOT_READY;

    if (request->direction!=ARMITO_C2C_GUEST_TO_HOST ||
        request->mode!=ARMITO_C2C_EMULATION)
        return ARMITO_C2C_NOT_SUPPORTED;

    if (request->kind==ARMITO_C2C_REQUEST_SYNCHRONIZE) {
        response->result[0]=slot->cpu.pc;
        response->result[1]=slot->completed;
        return ARMITO_C2C_SUCCESS;
    }

    if (request->kind!=ARMITO_C2C_REQUEST_EXECUTE)
        return ARMITO_C2C_NOT_SUPPORTED;

    if (request->guest_pc!=slot->cpu.pc)
        return ARMITO_C2C_INVALID_STATE;

    uint32_t encoding=0;

    ArmitoC2CStatus status=Fetch(slot,&encoding);

    if (status!=ARMITO_C2C_SUCCESS)
        return status;

    response->result[0]=encoding;
    response->result[1]=slot->cpu.pc;

    status=ExecuteInstruction(slot,encoding);

    if (status!=ARMITO_C2C_SUCCESS)
        return status;

    slot->completed++;

    response->completed_operations=1;
    response->result[2]=slot->cpu.pc;

    return ARMITO_C2C_SUCCESS;
}
