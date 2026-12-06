#ifndef ARMITO_TRANSMACHOST_DECODER_BINDING_H
#define ARMITO_TRANSMACHOST_DECODER_BINDING_H

#include "IR/Includes/IRContext.h"

ArmitoIRStatus TRANSMacHOSTImportDecodedIR(
    ArmitoIRContext *context);

ArmitoIRStatus TRANSMacHOSTDecodeBuffer(
    const uint8_t *bytes,
    uint64_t size,
    uint64_t guest_address,
    ArmitoIRContext *context);

#endif
