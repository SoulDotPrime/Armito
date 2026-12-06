#include "Includes/ReferenceDispatch.h"

ArmitoC2CStatus ArmitoReferenceDispatchControlled(
    void *opaque,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response)
{
    ArmitoReferenceDispatch *backend = opaque;

    if (!backend || !request || !response ||
        !backend->count ||
        backend->count > ARMITO_C2C_MAX_CPUS ||
        request->cpu_id >= backend->count ||
        !backend->states[request->cpu_id])
        return ARMITO_C2C_INVALID_ARGUMENT;

    /*
     * Controlled semantic self-test transport only.
     * Ordinary firmware EXECUTE remains denied by C1.
     */
    if (request->kind != ARMITO_C2C_REQUEST_SYNCHRONIZE ||
        request->direction != ARMITO_C2C_GUEST_TO_HOST ||
        request->mode != ARMITO_C2C_EMULATION)
        return ARMITO_C2C_DENIED;

    if (!request->ir ||
        !request->argument[0] ||
        request->argument[0] > UINT32_MAX ||
        request->argument[1] > UINT32_MAX)
        return ARMITO_C2C_INVALID_ARGUMENT;

    AARCH64CPUState *cpu =
        backend->states[request->cpu_id];

    if (cpu->pc != request->guest_pc)
        return ARMITO_C2C_INVALID_STATE;

    ArmitoReferenceOptions options = {
        .memory = backend->memory[request->cpu_id],
        .instruction_bytes = (uint32_t)request->argument[1]
    };

    ArmitoReferenceResult result;

    ArmitoReferenceStatus status =
        ArmitoReferenceExecuteExtended(
            request->ir,
            (ArmitoIRLabelID)request->argument[0],
            cpu, &options, &result
        );

    response->result[0] = status;
    response->result[1] = result.final_pc;
    response->result[2] = result.committed;
    response->result[3] = result.failed_operation;
    response->completed_operations =
        result.completed_operations;

    if (status == ARMITO_REF_SUCCESS)
        return ARMITO_C2C_SUCCESS;

    if (status == ARMITO_REF_INVALID_IR)
        return ARMITO_C2C_INVALID_IR;

    if (status == ARMITO_REF_UNSUPPORTED)
        return ARMITO_C2C_NOT_SUPPORTED;

    return ARMITO_C2C_BACKEND_ERROR;
}
