#define _GNU_SOURCE

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#include "CPUToCPU/TRANSMacHOST/Includes/StateLowering.h"
#include "CPUToCPU/Includes/ReferenceExecution.h"

typedef struct {
    ArmitoIROperationKind kind;
    uint32_t encoding;
    uint64_t pc;
    uint8_t rd, rn, rm;
} FirmwareSample;

#include "FirmwareSamples.h"

static ArmitoIRContext ir;
static unsigned checks;

#define CHECK(X) do { \
    ++checks; \
    if (!(X)) { \
        fprintf(stderr, "FAIL_LINE=%d: %s\n", __LINE__, #X); \
        return 1; \
    } \
} while (0)



int main(void)
{
    void *memory = mmap(
        NULL, 4096,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    CHECK(memory != MAP_FAILED);

    uint64_t seed = UINT64_C(0x41524d49544f);
    unsigned executed = 0;

    for (size_t s = 0;
         s < sizeof(Samples) / sizeof(Samples[0]); ++s) {

        const FirmwareSample *sample = &Samples[s];

        for (unsigned round = 0; round < 16; ++round) {

            AARCH64CPUState cpu = {0};
            TRANSMacHOSTNativeBlock native;

            for (unsigned r = 0; r < 31; ++r) {
                seed ^= seed << 13;
                seed ^= seed >> 7;
                seed ^= seed << 17;
                cpu.x[r] = seed;
            }

            cpu.pc = sample->pc;


            ArmitoIRTypeID type;
            ArmitoIRValueID registers[31] = {0};
            ArmitoIRLabelID block;
            ArmitoIROperationID operation;

            CHECK(ArmitoIRContextInitialize(&ir)
                == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextTypesRegister(
                &ir, ARMITO_IR_CLASS_INT,
                64, 1, 0, 0, "i64", &type)
                == ARMITO_IR_SUCCESS);

            uint8_t used[] = {
                sample->rn, sample->rm, sample->rd
            };

            for (unsigned i = 0; i < 3; ++i) {
                uint8_t r = used[i];

                if (registers[r])
                    continue;

                CHECK(ArmitoIRContextValuesDeclare(
                    &ir,
                    ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                    type, "gpr", &registers[r])
                    == ARMITO_IR_SUCCESS);

                CHECK(ArmitoIRContextCPUStateMap(
                    &ir, ARMITO_IR_REG_GPR,
                    r, 64, "gpr", registers[r])
                    == ARMITO_IR_SUCCESS);
            }

            CHECK(ArmitoIRContextBlockBegin(
                &ir, sample->pc, "DCP", &block)
                == ARMITO_IR_SUCCESS);

            ArmitoIRValueID inputs[2] = {
                registers[sample->rn],
                registers[sample->rm]
            };

            CHECK(ArmitoIRContextOperationEmit(
                &ir, sample->kind,
                type, registers[sample->rd],
                inputs, 2, &operation)
                == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationSetSource(
                &ir, operation,
                (uint32_t)sample->pc,
                sample->encoding, 4)
                == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlockEnd(&ir)
                == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextFinalize(&ir)
                == ARMITO_IR_SUCCESS);


            CHECK(TRANSMacHOSTLowerStateBlock(
                &ir, block, &native)
                == TRANSMACHOST_X86_OK);

            CHECK(native.code.finalized);
            CHECK(native.operations == 1);
            CHECK(native.instruction_bytes == 4);

            CHECK(mprotect(memory, 4096,
                PROT_READ | PROT_WRITE) == 0);

            memcpy(memory,
                native.code.bytes, native.code.size);

            CHECK(mprotect(memory, 4096,
                PROT_READ | PROT_EXEC) == 0);

            for (unsigned reuse = 0; reuse < 8; ++reuse) {
                AARCH64CPUState expected;
                AARCH64CPUState actual;

                for (unsigned r = 0; r < 31; ++r) {
                    seed ^= seed << 13;
                    seed ^= seed >> 7;
                    seed ^= seed << 17;
                    cpu.x[r] = seed;
                }

                cpu.nzcv = (uint8_t)(seed & 15u);
                cpu.sp = seed & ~UINT64_C(15);

                memcpy(&expected, &cpu, sizeof(cpu));
                memcpy(&actual, &cpu, sizeof(cpu));

                ArmitoReferenceResult reference;

                ArmitoReferenceOptions options = {
                    .memory = NULL,
                    .instruction_bytes = 4
                };

                CHECK(ArmitoReferenceExecuteExtended(
                    &ir, block, &expected,
                    &options, &reference)
                    == ARMITO_REF_SUCCESS);

                CHECK(reference.committed);

                CHECK(TRANSMacHOSTExecuteStateBlock(
                    &native,
                    (TRANSMacHOSTNativeEntry)memory,
                    &actual)
                    == TRANSMACHOST_X86_OK);

                CHECK(memcmp(&actual, &expected,
                    sizeof(actual)) == 0);

                CHECK(actual.pc == sample->pc + 4);

                AARCH64CPUState rejected;

                memcpy(&rejected, &actual, sizeof(actual));

                CHECK(TRANSMacHOSTExecuteStateBlock(
                    &native,
                    (TRANSMacHOSTNativeEntry)memory,
                    &actual)
                    == TRANSMACHOST_X86_INVALID);

                CHECK(memcmp(&actual, &rejected,
                    sizeof(actual)) == 0);

                ++executed;
            }

        }
    }

    CHECK(munmap(memory, 4096) == 0);

    printf("C3_DYNAMIC_CHECKS=%u\n", checks);
    printf("C3_DCP_DYNAMIC_EXECUTIONS=%u\n", executed);

    puts("C3_UIR_STATE_LOWERING=PASS");
    puts("C3_DCP_DYNAMIC_TRANSLATION=PASS");
    puts("C3_C2_DIFFERENTIAL_COMPARISON=PASS");
    puts("C3_NATIVE_CODE_REUSE=PASS");
    puts("C3_GUEST_STATE_WRITEBACK=PASS");
    puts("C3_PC_ADVANCEMENT=PASS");
    puts("C3_INVALID_PC_REJECTION=PASS");
    puts("C3_NATIVE_FAILURES=0");

    return 0;
}
