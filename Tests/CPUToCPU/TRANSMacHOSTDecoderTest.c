#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>

#include "CPUToCPU/TRANSMacHOST/Includes/DecoderBinding.h"
#include "CPUToCPU/TRANSMacHOST/Includes/StateLowering.h"
#include "CPUToCPU/Includes/ReferenceExecution.h"

typedef struct {
    unsigned kind;
    uint32_t encoding;
    uint64_t pc;
    unsigned rd;
    unsigned rn;
    unsigned rm;
} FirmwareSample;

#include "FirmwareSamples.h"

static ArmitoIRContext IR;
static TRANSMacHOSTNativeBlock Native;

static uint64_t Seed = UINT64_C(0x41524d49544f);

static uint64_t Next(void)
{
    Seed ^= Seed << 13;
    Seed ^= Seed >> 7;
    Seed ^= Seed << 17;
    return Seed;
}

static unsigned Checks;
static unsigned Executions;
static unsigned Accepted;
static unsigned Rejected;

#define CHECK(X) do { \
    ++Checks; \
    if (!(X)) { \
        fprintf(stderr, "C3_FAILURE_LINE=%d CONDITION=%s\n", __LINE__, #X); \
        return 1; \
    } \
} while (0)

int main(void)
{
    for (unsigned i = 0;
         i < sizeof(Samples) / sizeof(Samples[0]);
         ++i) {

        const FirmwareSample *s = &Samples[i];

        uint8_t bytes[4] = {
            (uint8_t)s->encoding,
            (uint8_t)(s->encoding >> 8),
            (uint8_t)(s->encoding >> 16),
            (uint8_t)(s->encoding >> 24)
        };

        ArmitoIRStatus status =
            TRANSMacHOSTDecodeBuffer(
                bytes, sizeof(bytes), s->pc, &IR);

        if (status != ARMITO_IR_SUCCESS) {
            printf("DECODER_REJECT=%08x STATUS=%u\n",
                   s->encoding, (unsigned)status);
            ++Rejected;
            continue;
        }

        if (TRANSMacHOSTLowerStateBlock(
            &IR, 1, &Native) != TRANSMACHOST_X86_OK) {
            printf("LOWERING_REJECT=%08x\n", s->encoding);
            ++Rejected;
            continue;
        }

        CHECK(Native.instruction_bytes == 4);
        CHECK(Native.code.size <= 4096);

        void *memory = mmap(
            NULL, 4096, PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

        CHECK(memory != MAP_FAILED);

        memcpy(memory, Native.code.bytes, Native.code.size);

        CHECK(mprotect(
            memory, 4096, PROT_READ | PROT_EXEC) == 0);

        TRANSMacHOSTNativeEntry entry =
            (TRANSMacHOSTNativeEntry)memory;

        for (unsigned round = 0; round < 128; ++round) {
            AARCH64CPUState actual;
            AARCH64CPUState expected;
            ArmitoReferenceResult reference;

            memset(&actual, 0, sizeof(actual));

            for (unsigned r = 0; r < 31; ++r)
                actual.x[r] = Next();

            actual.pc = s->pc;
            actual.sp = Next() & ~UINT64_C(15);
            actual.nzcv = Next() & 15u;

            memcpy(&expected, &actual, sizeof(actual));

            uint64_t a = actual.x[s->rn];
            uint64_t b = actual.x[s->rm];
            uint64_t architectural_result;

            switch (s->encoding & UINT32_C(0xffe0fc00)) {
            case 0x8b000000: architectural_result = a + b; break;
            case 0xcb000000: architectural_result = a - b; break;
            case 0x8a000000: architectural_result = a & b; break;
            case 0xaa000000: architectural_result = a | b; break;
            case 0xca000000: architectural_result = a ^ b; break;
            default: return 1;
            }

            const ArmitoReferenceOptions options = {
                .memory = NULL,
                .instruction_bytes = 4
            };

            CHECK(ArmitoReferenceExecuteExtended(
                &IR, 1, &expected, &options, &reference)
                == ARMITO_REF_SUCCESS);

            CHECK(reference.completed_operations == 1);
            CHECK(reference.final_pc == s->pc + 4);
            CHECK(expected.pc == s->pc + 4);

            CHECK(reference.committed);

            CHECK(TRANSMacHOSTExecuteStateBlock(
                &Native, entry, &actual)
                == TRANSMACHOST_X86_OK);

            CHECK(actual.x[s->rd] == architectural_result);
            CHECK(actual.pc == s->pc + 4);
            CHECK(memcmp(
                &actual, &expected, sizeof(actual)) == 0);

            ++Executions;
        }

        CHECK(munmap(memory, 4096) == 0);

        ++Accepted;
    }

    printf("C3_DECODER_CHECKS=%u\n", Checks);
    printf("C3_DECODER_ACCEPTED=%u\n", Accepted);
    printf("C3_DECODER_REJECTED=%u\n", Rejected);
    printf("C3_DECODER_NATIVE_EXECUTIONS=%u\n", Executions);

    CHECK(Accepted == 74);
    CHECK(Rejected == 0);

    puts("C3_ORIGINAL_DCP_DECODER_BINDING=PASS");
    puts("C3_ARCHITECTURAL_COMPARISON=PASS");
    puts("C3_C2_DIFFERENTIAL=PASS");

    return 0;
}
