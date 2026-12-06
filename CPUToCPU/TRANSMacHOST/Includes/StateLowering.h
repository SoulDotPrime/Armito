#ifndef ARMITO_TRANSMACHOST_STATE_LOWERING_H
#define ARMITO_TRANSMACHOST_STATE_LOWERING_H

#include "UIRLowering.h"
#include "Architecture/AARCH64/Includes/AARCH64CPUState.h"

typedef struct {
    TRANSMacHOSTX86Code code;
    uint64_t guest_pc;
    uint32_t operations;
    uint32_t instruction_bytes;
} TRANSMacHOSTNativeBlock;

typedef void (__attribute__((sysv_abi))
    *TRANSMacHOSTNativeEntry)(AARCH64CPUState *);

TRANSMacHOSTX86Status TRANSMacHOSTLowerStateBlock(
    const ArmitoIRContext *ir,
    ArmitoIRLabelID block,
    TRANSMacHOSTNativeBlock *output);

TRANSMacHOSTX86Status TRANSMacHOSTExecuteStateBlock(
    const TRANSMacHOSTNativeBlock *block,
    TRANSMacHOSTNativeEntry entry,
    AARCH64CPUState *cpu);

#endif
