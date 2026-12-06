#ifndef ARMITO_REFERENCE_EXECUTION_H
#define ARMITO_REFERENCE_EXECUTION_H

#include "ReferenceMemory.h"
#include "../../Architecture/AARCH64/Includes/AARCH64PointerAuth.h"
#include "../../IR/Includes/IRContext.h"
#include "../../Architecture/AARCH64/Includes/AARCH64CPUState.h"

typedef enum {
    ARMITO_REF_SUCCESS = 0,
    ARMITO_REF_INVALID_ARGUMENT,
    ARMITO_REF_INVALID_IR,
    ARMITO_REF_UNSUPPORTED,
    ARMITO_REF_UNDEFINED_VALUE,
    ARMITO_REF_INVALID_STATE,
    ARMITO_REF_MEMORY_FAULT,
    ARMITO_REF_AUTHENTICATION_FAULT
} ArmitoReferenceStatus;

typedef struct {
    ArmitoReferenceStatus status;
    uint32_t completed_operations;
    uint32_t failed_operation;
    uint64_t initial_pc;
    uint64_t final_pc;
    uint8_t committed;
} ArmitoReferenceResult;

/*
 * Controlled scalar reference execution.
 * Register mappings are read/write slots.
 * Unmapped temporaries must be defined before use.
 * No firmware execution authorization is granted.
 */
ArmitoReferenceStatus ArmitoReferenceExecute(
    const ArmitoIRContext *ir,
    ArmitoIRLabelID block_id,
    AARCH64CPUState *cpu,
    ArmitoReferenceResult *result
);


typedef struct {
    ArmitoReferenceMemory *memory;
    uint32_t instruction_bytes;
} ArmitoReferenceOptions;

ArmitoReferenceStatus ArmitoReferenceExecuteExtended(
    const ArmitoIRContext *ir,
    ArmitoIRLabelID block_id,
    AARCH64CPUState *cpu,
    const ArmitoReferenceOptions *options,
    ArmitoReferenceResult *result
);

#endif
