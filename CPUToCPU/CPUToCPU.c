#include "Includes/CPUToCPU.h"

static void Clear(void *memory, size_t size)
{
    unsigned char *p = memory;

    while (size--)
        *p++ = 0;
}

ArmitoC2CStatus ArmitoC2CValidate(
    const ArmitoC2CContext *context)
{
    if (!context)
        return ARMITO_C2C_INVALID_ARGUMENT;

    if (context->signature != ARMITO_C2C_SIGNATURE ||
        context->version != ARMITO_C2C_VERSION)
        return ARMITO_C2C_INVALID_STATE;

    if (context->state != ARMITO_C2C_READY &&
        context->state != ARMITO_C2C_RUNNING)
        return ARMITO_C2C_INVALID_STATE;

    if (context->guest.cpu_count == 0u ||
        context->guest.cpu_count > ARMITO_C2C_MAX_CPUS ||
        context->host.cpu_count == 0u)
        return ARMITO_C2C_INVALID_STATE;

    if (context->guest.architecture != ARMITO_C2C_ARCH_AARCH64 ||
        context->host.architecture != ARMITO_C2C_ARCH_X86_64)
        return ARMITO_C2C_NOT_SUPPORTED;

    if (context->execution_authorized > 1u)
        return ARMITO_C2C_INVALID_STATE;

    return ARMITO_C2C_SUCCESS;
}

ArmitoC2CStatus ArmitoC2CInitialize(
    ArmitoC2CContext *context,
    const ArmitoC2CEndpoint *guest,
    const ArmitoC2CEndpoint *host)
{
    if (!context || !guest || !host)
        return ARMITO_C2C_INVALID_ARGUMENT;

    ArmitoC2CEndpoint g = *guest;
    ArmitoC2CEndpoint h = *host;

    if (g.cpu_count == 0u ||
        g.cpu_count > ARMITO_C2C_MAX_CPUS ||
        h.cpu_count == 0u)
        return ARMITO_C2C_INVALID_ARGUMENT;

    if (g.architecture != ARMITO_C2C_ARCH_AARCH64 ||
        h.architecture != ARMITO_C2C_ARCH_X86_64)
        return ARMITO_C2C_NOT_SUPPORTED;

    Clear(context, sizeof(*context));

    context->signature = ARMITO_C2C_SIGNATURE;
    context->version = ARMITO_C2C_VERSION;
    context->state = ARMITO_C2C_READY;
    context->guest = g;
    context->host = h;
    context->execution_authorized = 0u;

    return ARMITO_C2C_SUCCESS;
}

ArmitoC2CStatus ArmitoC2CRegisterBackend(
    ArmitoC2CContext *context,
    ArmitoC2CMode mode,
    ArmitoC2CHandler handler,
    void *opaque)
{
    ArmitoC2CStatus status = ArmitoC2CValidate(context);

    if (status != ARMITO_C2C_SUCCESS)
        return status;

    if ((unsigned)mode >= ARMITO_C2C_BACKEND_COUNT ||
        !handler)
        return ARMITO_C2C_INVALID_ARGUMENT;

    if (context->state != ARMITO_C2C_READY)
        return ARMITO_C2C_BUSY;

    ArmitoC2CBackend *backend = &context->backends[mode];

    if (backend->registered)
        return ARMITO_C2C_INVALID_STATE;

    backend->handler = handler;
    backend->opaque = opaque;
    backend->registered = 1u;
    backend->ready = 0u;

    return ARMITO_C2C_SUCCESS;
}

ArmitoC2CStatus ArmitoC2CSetBackendReady(
    ArmitoC2CContext *context,
    ArmitoC2CMode mode,
    uint8_t ready)
{
    ArmitoC2CStatus status = ArmitoC2CValidate(context);

    if (status != ARMITO_C2C_SUCCESS)
        return status;

    if ((unsigned)mode >= ARMITO_C2C_BACKEND_COUNT ||
        ready > 1u)
        return ARMITO_C2C_INVALID_ARGUMENT;

    if (context->state != ARMITO_C2C_READY)
        return ARMITO_C2C_BUSY;

    if (!context->backends[mode].registered)
        return ARMITO_C2C_NOT_READY;

    context->backends[mode].ready = ready;

    return ARMITO_C2C_SUCCESS;
}

static ArmitoC2CStatus Finish(
    ArmitoC2CCPUChannel *channel,
    ArmitoC2CResponse *response,
    ArmitoC2CStatus status)
{
    response->status = status;

    if (status == ARMITO_C2C_SUCCESS)
        channel->completed++;
    else
        channel->rejected++;

    return status;
}

ArmitoC2CStatus ArmitoC2CDispatch(
    ArmitoC2CContext *context,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response)
{
    if (!request || !response)
        return ARMITO_C2C_INVALID_ARGUMENT;

    Clear(response, sizeof(*response));

    response->sequence = request->sequence;
    response->cpu_id = request->cpu_id;

    ArmitoC2CStatus status = ArmitoC2CValidate(context);

    if (status != ARMITO_C2C_SUCCESS) {
        response->status = status;
        return status;
    }

    if (request->cpu_id >= context->guest.cpu_count ||
        (unsigned)request->mode >= ARMITO_C2C_BACKEND_COUNT ||
        (unsigned)request->kind > ARMITO_C2C_REQUEST_SYSREG ||
        (unsigned)request->direction > ARMITO_C2C_HOST_TO_GUEST ||
        request->sequence == 0u) {
        response->status = ARMITO_C2C_INVALID_ARGUMENT;
        return response->status;
    }

    ArmitoC2CCPUChannel *channel =
        &context->channels[request->cpu_id];

    channel->requests++;

    if (context->state != ARMITO_C2C_READY ||
        channel->busy)
        return Finish(channel, response, ARMITO_C2C_BUSY);

    if (request->sequence <=
        channel->last_sequence[request->direction])
        return Finish(channel, response,
            ARMITO_C2C_INVALID_STATE);

    channel->last_sequence[request->direction] =
        request->sequence;

    if (request->kind == ARMITO_C2C_REQUEST_QUERY) {
        response->result[0] = context->guest.architecture;
        response->result[1] = context->host.architecture;
        response->result[2] = context->guest.cpu_count;
        response->result[3] = context->host.cpu_count;

        return Finish(channel, response,
            ARMITO_C2C_SUCCESS);
    }

    if (request->kind == ARMITO_C2C_REQUEST_EXECUTE) {
        if (request->direction != ARMITO_C2C_GUEST_TO_HOST)
            return Finish(channel, response,
                ARMITO_C2C_INVALID_ARGUMENT);

        if (!request->ir ||
            ArmitoIRContextValidateForExecution(request->ir)
                != ARMITO_IR_SUCCESS)
            return Finish(channel, response,
                ARMITO_C2C_INVALID_IR);
    }

    /*
     * Architectural dispatch remains fail-closed.
     * Authorization alone does not replace backend
     * registration, readiness or request validation.
     */
    if (request->kind != ARMITO_C2C_REQUEST_SYNCHRONIZE &&
        !context->execution_authorized)
        return Finish(channel, response,
            ARMITO_C2C_DENIED);

    ArmitoC2CBackend *backend =
        &context->backends[request->mode];

    if (!backend->registered ||
        !backend->ready ||
        !backend->handler)
        return Finish(channel, response,
            ARMITO_C2C_NOT_READY);

    channel->busy = 1u;
    context->state = ARMITO_C2C_RUNNING;

    status = backend->handler(
        backend->opaque, request, response);

    context->state = ARMITO_C2C_READY;
    channel->busy = 0u;

    response->sequence = request->sequence;
    response->cpu_id = request->cpu_id;

    if ((unsigned)status > ARMITO_C2C_BUSY)
        status = ARMITO_C2C_BACKEND_ERROR;

    return Finish(channel, response, status);
}

size_t ArmitoC2CContextSize(void)
{
    return sizeof(ArmitoC2CContext);
}
