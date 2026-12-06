#include <stdio.h>
#include <stdlib.h>
#include "CPUToCPU/Includes/CPUToCPU.h"

static ArmitoC2CContext context;
static ArmitoIRContext ir;
static unsigned long checks;
static uint64_t calls;

#define C(x) do { \
    if (!(x)) { \
        fprintf(stderr, "FAIL line=%d: %s\n", \
            __LINE__, #x); \
        exit(EXIT_FAILURE); \
    } \
    checks++; \
} while (0)

static ArmitoC2CStatus Synchronize(
    void *opaque,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response)
{
    uint64_t *counter = opaque;

    (*counter)++;

    response->result[0] = request->argument[0];
    response->result[1] = request->direction;
    response->result[2] = request->cpu_id;

    return ARMITO_C2C_SUCCESS;
}

static void BuildIR(void)
{
    ArmitoIRLabelID block;
    ArmitoIROperationID op;

    C(ArmitoIRContextInitialize(&ir)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockBegin(
        &ir, 0x1000, "entry", &block)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(
        &ir, ARMITO_IR_OP_RETURN,
        0, 0, NULL, 0, &op)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockEnd(&ir)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextFinalize(&ir)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValidateForExecution(&ir)
        == ARMITO_IR_SUCCESS);
}

int main(void)
{
    ArmitoC2CEndpoint guest = {
        ARMITO_C2C_ARCH_AARCH64, 8, 0, 0x8122
    };

    ArmitoC2CEndpoint host = {
        ARMITO_C2C_ARCH_X86_64, 4, 0, 0
    };

    C(ArmitoC2CInitialize(&context, &guest, &host)
        == ARMITO_C2C_SUCCESS);

    C(context.execution_authorized == 0);

    C(ArmitoC2CValidate(&context)
        == ARMITO_C2C_SUCCESS);

    BuildIR();

    for (unsigned mode = 0;
         mode < ARMITO_C2C_BACKEND_COUNT;
         mode++) {

        C(ArmitoC2CRegisterBackend(
            &context, mode, Synchronize, &calls)
            == ARMITO_C2C_SUCCESS);

        C(ArmitoC2CRegisterBackend(
            &context, mode, Synchronize, &calls)
            == ARMITO_C2C_INVALID_STATE);

        C(ArmitoC2CSetBackendReady(
            &context, mode, 1)
            == ARMITO_C2C_SUCCESS);
    }

    for (unsigned cpu = 0; cpu < 8; cpu++) {
        for (unsigned direction = 0;
             direction < 2;
             direction++) {

            ArmitoC2CRequest request = {0};
            ArmitoC2CResponse response;

            request.cpu_id = cpu;
            request.direction = direction;
            request.kind = ARMITO_C2C_REQUEST_QUERY;
            request.sequence = 1;

            C(ArmitoC2CDispatch(
                &context, &request, &response)
                == ARMITO_C2C_SUCCESS);

            C(response.sequence == 1);
            C(response.cpu_id == cpu);
            C(response.result[2] == 8);
            C(response.result[3] == 4);

            C(ArmitoC2CDispatch(
                &context, &request, &response)
                == ARMITO_C2C_INVALID_STATE);

            for (unsigned mode = 0; mode < 4; mode++) {
                request.sequence++;
                request.mode = mode;
                request.kind =
                    ARMITO_C2C_REQUEST_SYNCHRONIZE;

                request.argument[0] =
                    0x1000u + cpu * 16u + mode;

                C(ArmitoC2CDispatch(
                    &context, &request, &response)
                    == ARMITO_C2C_SUCCESS);

                C(response.result[0] ==
                    request.argument[0]);

                C(response.result[1] == direction);
                C(response.result[2] == cpu);
                C(context.channels[cpu].busy == 0);
                C(context.state == ARMITO_C2C_READY);
            }

            request.sequence++;
            request.kind = ARMITO_C2C_REQUEST_EXECUTE;
            request.ir = &ir;

            C(ArmitoC2CDispatch(
                &context, &request, &response)
                == (direction == ARMITO_C2C_GUEST_TO_HOST
                    ? ARMITO_C2C_DENIED
                    : ARMITO_C2C_INVALID_ARGUMENT));

            request.sequence++;
            request.kind = ARMITO_C2C_REQUEST_MEMORY;

            C(ArmitoC2CDispatch(
                &context, &request, &response)
                == ARMITO_C2C_DENIED);
        }
    }

    C(calls == 64);

    ArmitoC2CRequest request = {0};
    ArmitoC2CResponse response;

    request.sequence = 100;
    request.cpu_id = 8;

    C(ArmitoC2CDispatch(
        &context, &request, &response)
        == ARMITO_C2C_INVALID_ARGUMENT);

    request.cpu_id = 0;
    request.kind = ARMITO_C2C_REQUEST_EXECUTE;

    C(ArmitoC2CDispatch(
        &context, &request, &response)
        == ARMITO_C2C_INVALID_IR);

    request.sequence++;
    request.kind = ARMITO_C2C_REQUEST_SYNCHRONIZE;

    C(ArmitoC2CSetBackendReady(
        &context, ARMITO_C2C_NATIVE, 0)
        == ARMITO_C2C_SUCCESS);

    C(ArmitoC2CDispatch(
        &context, &request, &response)
        == ARMITO_C2C_NOT_READY);

    C(context.execution_authorized == 0);

    printf("CPUToCPU_GUEST_CHANNELS=8\n");
    printf("CPUToCPU_HOST_CPUS=4\n");
    printf("CPUToCPU_BIDIRECTIONAL_COMMUNICATION=PASS\n");
    printf("CPUToCPU_BACKEND_MODES=4\n");
    printf("CPUToCPU_SYNTHETIC_DISPATCHES=%llu\n",
        (unsigned long long)calls);
    printf("CPUToCPU_SEQUENCE_PROTECTION=PASS\n");
    printf("CPUToCPU_UIR_VALIDATION=PASS\n");
    printf("CPUToCPU_EXECUTION_DENIAL=PASS\n");
    printf("CPUToCPU_CONTEXT_BYTES=%zu\n",
        ArmitoC2CContextSize());
    printf("CPUToCPU_FOUNDATION_TEST=%lu PASS / 0 FAIL\n",
        checks);

    return EXIT_SUCCESS;
}
