#ifndef ARMITO_TRANSMACHOST_UIR_LOWERING_H
#define ARMITO_TRANSMACHOST_UIR_LOWERING_H

#include "X86Backend.h"
#include "IR/Includes/IRContext.h"

TRANSMacHOSTX86Status TRANSMacHOSTLowerScalar(
    const ArmitoIRContext *ir,
    ArmitoIROperationID operation,
    uint64_t left,
    uint64_t right,
    TRANSMacHOSTX86Code *code);

#endif
