#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include "IR/Includes/IRContext.h"

#define WORKERS 8u
#define ROUNDS 10000u

typedef struct {
    ArmitoIRContext context;
    unsigned int worker_id;
    unsigned long passed;
    unsigned int failed;
    unsigned int failed_line;
    uint64_t checksum;
} Worker;

static Worker workers[WORKERS];
static pthread_barrier_t start_barrier;

#define CHECK(x) do { \
    if (!(x)) { \
        worker->failed = 1; \
        worker->failed_line = __LINE__; \
        return NULL; \
    } \
    worker->passed++; \
} while (0)

static void *run_worker(void *argument)
{
    Worker *worker = argument;
    ArmitoIRContext *c = &worker->context;

    unsigned int round;

    int barrier_status =
        pthread_barrier_wait(&start_barrier);

    CHECK(barrier_status == 0 ||
          barrier_status == PTHREAD_BARRIER_SERIAL_THREAD);

    for (round = 0; round < ROUNDS; round++) {
        ArmitoIRTypeID type;
        ArmitoIRValueID a, b, result;
        ArmitoIRValueID inputs[2];
        ArmitoIRValueID mapped;
        ArmitoIROperationID operation;
        ArmitoIRLabelID label;

        ArmitoIRValue value;
        ArmitoIROperation op;
        ArmitoIRBlock block;

        uint64_t token =
            ((uint64_t)worker->worker_id << 48) |
            ((uint64_t)round << 8) |
            UINT64_C(0x5A);

        uint64_t address =
            UINT64_C(0x100000000) +
            ((uint64_t)worker->worker_id << 24) +
            ((uint64_t)round << 4);

        CHECK(ArmitoIRContextInitialize(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextGetState(c) ==
              ARMITO_IR_READY);

        CHECK(ArmitoIRContextTypesRegister(
            c, ARMITO_IR_CLASS_INT,
            64, 1, 0, 0, "i64", &type
        ) == ARMITO_IR_SUCCESS);

        CHECK(type == 1);

        CHECK(ArmitoIRContextValuesDeclare(
            c, ARMITO_IR_VALUE_IMMEDIATE,
            type, "a", &a
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextValuesDeclare(
            c, ARMITO_IR_VALUE_IMMEDIATE,
            type, "b", &b
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextValuesDeclare(
            c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
            type, "result", &result
        ) == ARMITO_IR_SUCCESS);

        CHECK(a == 1 && b == 2 && result == 3);

        CHECK(ArmitoIRContextValuesSetImmediate(
            c, a, token
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextValuesSetImmediate(
            c, b, token ^ UINT64_C(0xFFFF)
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextCPUStateMap(
            c, ARMITO_IR_REG_GPR,
            0, 64, "x0", result
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextBlockBegin(
            c, address, "entry", &label
        ) == ARMITO_IR_SUCCESS);

        CHECK(label == 1);

        inputs[0] = a;
        inputs[1] = b;

        CHECK(ArmitoIRContextOperationEmit(
            c, ARMITO_IR_OP_ADD,
            type, result, inputs, 2, &operation
        ) == ARMITO_IR_SUCCESS);

        CHECK(operation == 1);

        CHECK(ArmitoIRContextOperationSetSource(
            c, operation,
            round * 4u,
            0x8B010000u, 4
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextBlockEnd(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextValidate(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextFinalize(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextGetState(c) ==
              ARMITO_IR_FINALIZED);

        CHECK(ArmitoIRContextValuesGet(
            c, a, &value
        ) == ARMITO_IR_SUCCESS);

        CHECK(value.immediate == token);

        CHECK(ArmitoIRContextValuesGet(
            c, b, &value
        ) == ARMITO_IR_SUCCESS);

        CHECK(value.immediate ==
              (token ^ UINT64_C(0xFFFF)));

        CHECK(ArmitoIRContextOperationGet(
            c, operation, &op
        ) == ARMITO_IR_SUCCESS);

        CHECK(op.kind == ARMITO_IR_OP_ADD);
        CHECK(op.result == result);
        CHECK(op.inputs[0] == a);
        CHECK(op.inputs[1] == b);
        CHECK(op.source_offset == round * 4u);
        CHECK(op.source_encoding == 0x8B010000u);
        CHECK(op.source_length == 4);

        CHECK(ArmitoIRContextBlockGet(
            c, label, &block
        ) == ARMITO_IR_SUCCESS);

        CHECK(block.guest_address == address);
        CHECK(block.operation_count == 1);

        CHECK(ArmitoIRContextCPUStateLookup(
            c, ARMITO_IR_REG_GPR, 0, &mapped
        ) == ARMITO_IR_SUCCESS);

        CHECK(mapped == result);

        CHECK(ArmitoIRContextValuesSetImmediate(
            c, a, 0
        ) == ARMITO_IR_INVALID_STATE);

        CHECK(ArmitoIRContextValidate(c) ==
              ARMITO_IR_SUCCESS);

        worker->checksum += token;

        CHECK(ArmitoIRContextReset(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextGetState(c) ==
              ARMITO_IR_READY);

        CHECK(ArmitoIRContextTypesCount(c) == 0);
        CHECK(ArmitoIRContextValuesCount(c) == 0);
        CHECK(ArmitoIRContextOperationsCount(c) == 0);
        CHECK(ArmitoIRContextBlocksCount(c) == 0);
        CHECK(ArmitoIRContextCPUStateCount(c) == 0);
    }

    return NULL;
}

int main(void)
{
    pthread_t threads[WORKERS];

    unsigned int i;
    unsigned int round;

    unsigned long total = 0;

    if (pthread_barrier_init(
        &start_barrier, NULL, WORKERS
    ) != 0)
        return EXIT_FAILURE;

    for (i = 0; i < WORKERS; i++) {
        workers[i].worker_id = i;

        if (pthread_create(
            &threads[i], NULL,
            run_worker, &workers[i]
        ) != 0) {
            fprintf(stderr, "THREAD_CREATE_FAILED=%u\n", i);
            exit(EXIT_FAILURE);
        }
    }

    for (i = 0; i < WORKERS; i++) {
        if (pthread_join(threads[i], NULL) != 0)
            return EXIT_FAILURE;
    }

    for (i = 0; i < WORKERS; i++) {
        uint64_t expected = 0;

        if (workers[i].failed) {
            fprintf(stderr,
                "WORKER=%u FAILED_LINE=%u\n",
                i, workers[i].failed_line);

            return EXIT_FAILURE;
        }

        for (round = 0; round < ROUNDS; round++) {
            expected +=
                ((uint64_t)i << 48) |
                ((uint64_t)round << 8) |
                UINT64_C(0x5A);
        }

        if (workers[i].checksum != expected)
            return EXIT_FAILURE;

        total += workers[i].passed;

        printf(
            "WORKER=%u CHECKS=%lu CHECKSUM=%016llx PASS\n",
            i,
            workers[i].passed,
            (unsigned long long)workers[i].checksum
        );
    }

    if (pthread_barrier_destroy(&start_barrier) != 0)
        return EXIT_FAILURE;

    printf("UIR_CONCURRENT_WORKERS=%u\n", WORKERS);
    printf("UIR_ROUNDS_PER_WORKER=%u\n", ROUNDS);
    printf("UIR_CONCURRENT_LIFECYCLES=%u\n",
           WORKERS * ROUNDS);
    printf("UIR_CONTEXT_BYTES=%zu\n",
           sizeof(ArmitoIRContext));
    printf("UIR_TOTAL_CONTEXT_BYTES=%zu\n",
           sizeof(ArmitoIRContext) * WORKERS);
    printf("UIR_CONCURRENT_CHECKSUMS=PASS\n");
    printf("UIR_CONCURRENT_ISOLATION=PASS\n");
    printf("UIR_CONCURRENT_FINALIZATION=PASS\n");
    printf("UIR_CONCURRENT_RESET=PASS\n");
    printf("UIR_CONCURRENT_TEST=%lu PASS / 0 FAIL\n",
           total);

    return EXIT_SUCCESS;
}
