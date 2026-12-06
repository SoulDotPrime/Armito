#define _GNU_SOURCE

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#include "CPUToCPU/TRANSMacHOST/Includes/UIRLowering.h"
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

typedef uint64_t (*NativeFunction)(void);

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
            TRANSMacHOSTX86Code code;

            for (unsigned r = 0; r < 31; ++r) {
                seed ^= seed << 13;
                seed ^= seed >> 7;
                seed ^= seed << 17;
                cpu.x[r] = seed;
            }

            cpu.pc = sample->pc;

            uint64_t left = cpu.x[sample->rn];
            uint64_t right = cpu.x[sample->rm];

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

            CHECK(TRANSMacHOSTLowerScalar(
                &ir, operation, left, right, &code)
                == TRANSMACHOST_X86_OK);

            CHECK(code.finalized);
            CHECK(code.size > 0 && code.size <= 4096);

            CHECK(mprotect(memory, 4096,
                PROT_READ | PROT_WRITE) == 0);

            memcpy(memory, code.bytes, code.size);

            CHECK(mprotect(memory, 4096,
                PROT_READ | PROT_EXEC) == 0);

            uint64_t result = ((NativeFunction)memory)();

            ArmitoReferenceResult reference;

            CHECK(ArmitoReferenceExecute(
                &ir, block, &cpu, &reference)
                == ARMITO_REF_SUCCESS);

            CHECK(reference.committed);
            CHECK(result == cpu.x[sample->rd]);

            ++executed;
        }
    }

    CHECK(munmap(memory, 4096) == 0);

    printf("C3_NATIVE_CHECKS=%u\n", checks);
    printf("C3_DCP_INSTRUCTION_EXECUTIONS=%u\n", executed);

    puts("C3_UIR_SCALAR_LOWERING=PASS");
    puts("C3_DCP_NATIVE_TRANSLATION=PASS");
    puts("C3_C2_DIFFERENTIAL_COMPARISON=PASS");
    puts("C3_NATIVE_FAILURES=0");

    return 0;
}
