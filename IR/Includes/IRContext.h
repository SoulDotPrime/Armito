#ifndef ARMITO_IR_CONTEXT_H
#define ARMITO_IR_CONTEXT_H

#include "Includes/IR.h"

#define ARMITO_IR_CONTEXT_SIGNATURE 0x55495243u
#define ARMITO_IR_CONTEXT_VERSION 1u

typedef struct {
    uint32_t signature;
    uint32_t version;

    ArmitoIRState state;

    uint32_t type_count;
    uint32_t value_count;
    uint32_t operation_count;
    uint32_t block_count;
    uint32_t register_count;
    uint32_t open_block_index;

    ArmitoIRType types[ARMITO_IR_MAX_TYPES];
    ArmitoIRValue values[ARMITO_IR_MAX_VALUES];
    ArmitoIROperation operations[ARMITO_IR_MAX_OPERATIONS];
    ArmitoIRBlock blocks[ARMITO_IR_MAX_BLOCKS];
    ArmitoIRCPURegister registers[ARMITO_IR_MAX_CPU_REGISTERS];
} ArmitoIRContext;

ArmitoIRStatus ArmitoIRContextInitialize(
    ArmitoIRContext *context
);

ArmitoIRStatus ArmitoIRContextReset(
    ArmitoIRContext *context
);

ArmitoIRStatus ArmitoIRContextCheck(
    const ArmitoIRContext *context
);

size_t ArmitoIRContextSize(void);

ArmitoIRStatus ArmitoIRContextTypesReset(
    ArmitoIRContext *context
);
ArmitoIRStatus ArmitoIRContextTypesRegister(
    ArmitoIRContext *context,
    ArmitoIRTypeClass type_class,
    uint16_t bit_width,
    uint16_t lane_count,
    uint8_t is_signed,
    uint8_t is_pointer,
    const char *name,
    ArmitoIRTypeID *type_id
);
ArmitoIRStatus ArmitoIRContextTypesGet(
    const ArmitoIRContext *context,
    ArmitoIRTypeID type_id, ArmitoIRType *type
);
ArmitoIRStatus ArmitoIRContextTypesLookup(
    const ArmitoIRContext *context,
    ArmitoIRTypeClass type_class,
    uint16_t bit_width,
    uint16_t lane_count,
    uint8_t is_signed,
    ArmitoIRTypeID *type_id
);
ArmitoIRStatus ArmitoIRContextTypesSize(
    const ArmitoIRContext *context,
    ArmitoIRTypeID type_id, uint32_t *size_bytes
);
uint32_t ArmitoIRContextTypesCount(
    const ArmitoIRContext *context
);

ArmitoIRStatus ArmitoIRContextValuesReset(
    ArmitoIRContext *context
);
ArmitoIRStatus ArmitoIRContextValuesDeclare(
    ArmitoIRContext *context,
    ArmitoIRValueKind kind,
    ArmitoIRTypeID type_id,
    const char *name,
    ArmitoIRValueID *value_id
);
ArmitoIRStatus ArmitoIRContextValuesGet(
    const ArmitoIRContext *context,
    ArmitoIRValueID value_id, ArmitoIRValue *value
);
ArmitoIRStatus ArmitoIRContextValuesSetImmediate(
    ArmitoIRContext *context,
    ArmitoIRValueID value_id,
    uint64_t immediate
);
ArmitoIRStatus ArmitoIRContextValuesSetMemory(
    ArmitoIRContext *context,
    ArmitoIRValueID value_id,
    ArmitoIRMemoryKind memory_kind,
    ArmitoIRValueID address,
    int64_t displacement
);
uint32_t ArmitoIRContextValuesCount(
    const ArmitoIRContext *context
);

ArmitoIRStatus ArmitoIRContextOperationsReset(
    ArmitoIRContext *context
);
ArmitoIRStatus ArmitoIRContextOperationEmit(
    ArmitoIRContext *context,
    ArmitoIROperationKind kind,
    ArmitoIRTypeID result_type,
    ArmitoIRValueID result,
    const ArmitoIRValueID *inputs,
    uint8_t input_count,
    ArmitoIROperationID *operation_id
);
ArmitoIRStatus ArmitoIRContextOperationSetFlags(
    ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    uint8_t flag_mask
);
ArmitoIRStatus ArmitoIRContextOperationSetTarget(
    ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    ArmitoIRLabelID target,
    ArmitoIRLabelID target_false
);
ArmitoIRStatus ArmitoIRContextOperationSetSource(
    ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    uint32_t source_offset,
    uint32_t source_encoding,
    uint32_t source_length
);
ArmitoIRStatus ArmitoIRContextOperationSetAux(
    ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    uint16_t aux
);
ArmitoIRStatus ArmitoIRContextOperationSetPointerAuth(
    ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    ArmitoIRPointerAuthKey key,
    uint8_t flags,
    uint16_t discriminator
);
ArmitoIRStatus ArmitoIRContextOperationSetEffectRegister(
    ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    ArmitoIRRegisterClass reg_class,
    uint8_t index
);
ArmitoIRStatus ArmitoIRContextOperationGet(
    const ArmitoIRContext *context,
    ArmitoIROperationID operation_id,
    ArmitoIROperation *operation
);
uint32_t ArmitoIRContextOperationsCount(
    const ArmitoIRContext *context
);

ArmitoIRStatus ArmitoIRContextBlocksReset(
    ArmitoIRContext *context
);
ArmitoIRStatus ArmitoIRContextBlockBegin(
    ArmitoIRContext *context,
    uint64_t guest_address,
    const char *name,
    ArmitoIRLabelID *block_id
);
ArmitoIRStatus ArmitoIRContextBlockEnd(
    ArmitoIRContext *context
);
ArmitoIRStatus ArmitoIRContextBlockGet(
    const ArmitoIRContext *context,
    ArmitoIRLabelID block_id, ArmitoIRBlock *block
);
uint32_t ArmitoIRContextBlocksCount(
    const ArmitoIRContext *context
);
uint32_t ArmitoIRContextBlockOperationCount(
    const ArmitoIRContext *context,
    ArmitoIRLabelID block_id
);

ArmitoIRStatus ArmitoIRContextCPUStateReset(
    ArmitoIRContext *context
);
ArmitoIRStatus ArmitoIRContextCPUStateMap(
    ArmitoIRContext *context,
    ArmitoIRRegisterClass reg_class,
    uint8_t index,
    uint16_t bit_width,
    const char *source_name,
    ArmitoIRValueID value
);
ArmitoIRStatus ArmitoIRContextCPUStateLookup(
    const ArmitoIRContext *context,
    ArmitoIRRegisterClass reg_class,
    uint8_t index,
    ArmitoIRValueID *value
);
ArmitoIRStatus ArmitoIRContextCPUStateGet(
    const ArmitoIRContext *context,
    uint8_t slot, ArmitoIRCPURegister *reg
);
uint32_t ArmitoIRContextCPUStateCount(
    const ArmitoIRContext *context
);


ArmitoIRStatus ArmitoIRContextValidate(
    const ArmitoIRContext *context
);

ArmitoIRStatus ArmitoIRContextFinalize(
    ArmitoIRContext *context
);

ArmitoIRState ArmitoIRContextGetState(
    const ArmitoIRContext *context
);


typedef enum {
    ARMITO_IR_RESET_TYPES = 0,
    ARMITO_IR_RESET_VALUES,
    ARMITO_IR_RESET_OPERATIONS,
    ARMITO_IR_RESET_BLOCKS,
    ARMITO_IR_RESET_REGISTERS
} ArmitoIRResetScope;

ArmitoIRStatus ArmitoIRContextResetDependencies(
    ArmitoIRContext *context,
    ArmitoIRResetScope scope
);


ArmitoIRStatus ArmitoIRContextValidateForExecution(
    const ArmitoIRContext *context
);

#endif
