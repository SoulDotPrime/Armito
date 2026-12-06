#define _GNU_SOURCE

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>

#include "CPUToCPU/TRANSMacHOST/Includes/X86Backend.h"

static unsigned checks;

#define CHECK(X) do { \
    ++checks; \
    if (!(X)) { \
        fprintf(stderr, "FAIL_LINE=%d\n", __LINE__); \
        return 1; \
    } \
} while (0)

typedef uint64_t (*NativeFunction)(void);

static uint64_t Expected(
    unsigned operation,
    uint64_t a,
    uint64_t b)
{
    switch (operation) {
    case TRANSMACHOST_X86_MOV: return b;
    case TRANSMACHOST_X86_ADD: return a + b;
    case TRANSMACHOST_X86_SUB: return a - b;
    case TRANSMACHOST_X86_AND: return a & b;
    case TRANSMACHOST_X86_OR:  return a | b;
    case TRANSMACHOST_X86_XOR: return a ^ b;
    case TRANSMACHOST_X86_MUL: return a * b;
    default: return 0;
    }
}

int main(void)
{
    TRANSMacHOSTX86Code code;

    void *memory = mmap(
        NULL,
        TRANSMACHOST_X86_CODE_CAPACITY,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1, 0);

    CHECK(memory != MAP_FAILED);

    uint64_t seed = UINT64_C(0x41524d49544f);

    for (unsigned round = 0; round < 128; ++round) {

        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;

        uint64_t a = seed;
        uint64_t b = ~seed ^ (uint64_t)round;

        for (unsigned op = 0;
             op <= TRANSMACHOST_X86_MUL;
             ++op) {

            TRANSMacHOSTX86Initialize(&code);

            CHECK(TRANSMacHOSTX86Immediate(
                &code, TRANSMACHOST_X86_RAX, a)
                == TRANSMACHOST_X86_OK);

            CHECK(TRANSMacHOSTX86Immediate(
                &code, TRANSMACHOST_X86_R10, b)
                == TRANSMACHOST_X86_OK);

            CHECK(TRANSMacHOSTX86Emit(
                &code,
                (TRANSMacHOSTX86Operation)op,
                TRANSMACHOST_X86_RAX,
                TRANSMACHOST_X86_R10)
                == TRANSMACHOST_X86_OK);

            CHECK(TRANSMacHOSTX86Return(&code)
                == TRANSMACHOST_X86_OK);

            CHECK(mprotect(
                memory,
                TRANSMACHOST_X86_CODE_CAPACITY,
                PROT_READ | PROT_WRITE) == 0);

            memcpy(memory, code.bytes, code.size);

            CHECK(mprotect(
                memory,
                TRANSMACHOST_X86_CODE_CAPACITY,
                PROT_READ | PROT_EXEC) == 0);

            NativeFunction function =
                (NativeFunction)memory;

            CHECK(function() == Expected(op, a, b));

            CHECK(TRANSMacHOSTX86Return(&code)
                == TRANSMACHOST_X86_FINALIZED);
        }
    }

    TRANSMacHOSTX86Initialize(&code);

    CHECK(TRANSMacHOSTX86Immediate(
        &code, (TRANSMacHOSTX86Register)16, 0)
        == TRANSMACHOST_X86_INVALID);

    CHECK(code.size == 0);

    CHECK(TRANSMacHOSTX86Emit(
        &code,
        (TRANSMacHOSTX86Operation)255,
        TRANSMACHOST_X86_RAX,
        TRANSMACHOST_X86_RCX)
        == TRANSMACHOST_X86_UNSUPPORTED);

    CHECK(code.size == 0);

    code.size = TRANSMACHOST_X86_CODE_CAPACITY;

    CHECK(TRANSMacHOSTX86Return(&code)
        == TRANSMACHOST_X86_CAPACITY);

    CHECK(munmap(
        memory,
        TRANSMACHOST_X86_CODE_CAPACITY) == 0);

    printf("TRANSMacHOST_NATIVE_CHECKS=%u\n", checks);
    puts("TRANSMacHOST_NATIVE_FAILURES=0");
    puts("TRANSMacHOST_X86_EMITTER=PASS");
    puts("TRANSMacHOST_NATIVE_EXECUTION=PASS");
    puts("TRANSMacHOST_W_X_POLICY=PASS");
    puts("TRANSMacHOST_AVX2_REQUIRED=NO");

    return 0;
}
