#include <efi.h>
#include <efilib.h>

#include "../../CPUToCPU/TRANSMacHOST/Includes/DecoderBinding.h"
#include "../../CPUToCPU/TRANSMacHOST/Includes/StateLowering.h"
#include "../../CPUToCPU/Includes/ReferenceExecution.h"

typedef struct {
    ArmitoIROperationKind kind;
    uint32_t encoding;
    uint64_t pc;
    uint8_t rd;
    uint8_t rn;
    uint8_t rm;
} FirmwareSample;

#include "GuestDecodedSamples.h"

static ArmitoIRContext DecodedIR;
static TRANSMacHOSTNativeBlock DecodedNative;

#define CHECK(X) do { \
    ++Checks; \
    if (!(X)) { \
        Print(L"C3_EFI_DECODER_FAILURE_LINE=%u SAMPLE=%u\n", \
            (UINTN)__LINE__, SampleIndex); \
        Status = EFI_DEVICE_ERROR; \
        goto Cleanup; \
    } \
} while (0)

static uint64_t NextRandom(uint64_t *Seed)
{
    *Seed ^= Seed[0] << 13;
    *Seed ^= Seed[0] >> 7;
    *Seed ^= Seed[0] << 17;
    return *Seed;
}

EFI_STATUS ArmitoGuestDecodedExecutionSelfTest(void)
{
    EFI_STATUS Status;
    EFI_PHYSICAL_ADDRESS Address = 0;

    UINTN Checks = 0;
    UINTN Executions = 0;
    UINTN SampleIndex = 0;
    UINTN Accepted = 0;

    uint64_t Seed = UINT64_C(0x41524d49544f4333);

    Status = uefi_call_wrapper(
        BS->AllocatePages, 4,
        AllocateAnyPages, EfiLoaderCode,
        1, &Address);

    if (EFI_ERROR(Status))
        return Status;

    const UINTN Count =
        sizeof(Samples) / sizeof(Samples[0]);

    CHECK(Count == 74);

    for (SampleIndex = 0;
         SampleIndex < Count;
         ++SampleIndex) {

        const FirmwareSample *S =
            &Samples[SampleIndex];

        uint8_t Bytes[4] = {
            (uint8_t)S->encoding,
            (uint8_t)(S->encoding >> 8),
            (uint8_t)(S->encoding >> 16),
            (uint8_t)(S->encoding >> 24)
        };

        CHECK(TRANSMacHOSTDecodeBuffer(
            Bytes, sizeof(Bytes), S->pc,
            &DecodedIR) == ARMITO_IR_SUCCESS);

        CHECK(DecodedIR.block_count == 1);
        CHECK(DecodedIR.operation_count == 1);
        CHECK(DecodedIR.operations[0].kind == S->kind);

        CHECK(
            DecodedIR.operations[0].source_encoding
            == S->encoding);

        CHECK(
            DecodedIR.operations[0].source_length == 4);

        CHECK(TRANSMacHOSTLowerStateBlock(
            &DecodedIR,
            DecodedIR.blocks[0].id,
            &DecodedNative)
            == TRANSMACHOST_X86_OK);

        CHECK(DecodedNative.operations == 1);
        CHECK(DecodedNative.instruction_bytes == 4);
        CHECK(DecodedNative.code.finalized);
        CHECK(DecodedNative.code.size > 0);
        CHECK(DecodedNative.code.size <= 4096);

        CopyMem(
            (VOID *)(UINTN)Address,
            DecodedNative.code.bytes,
            DecodedNative.code.size);

        __asm__ __volatile__(
            "cpuid"
            :
            : "a"(0)
            : "rbx", "rcx", "rdx", "memory");

        TRANSMacHOSTNativeEntry Entry =
            (TRANSMacHOSTNativeEntry)(UINTN)Address;

        for (UINTN Round = 0; Round < 128; ++Round) {
            AARCH64CPUState Actual;
            AARCH64CPUState Expected;
            AARCH64CPUState Direct;

            SetMem(&Actual, sizeof(Actual), 0);

            for (UINTN i = 0; i < 31; ++i)
                Actual.x[i] = NextRandom(&Seed);

            Actual.pc = S->pc;
            Actual.sp = Seed & ~UINT64_C(15);
            Actual.nzcv = (uint8_t)(Seed & 15u);

            CopyMem(
                &Expected, &Actual, sizeof(Actual));

            CopyMem(
                &Direct, &Actual, sizeof(Actual));

            uint64_t L = Actual.x[S->rn];
            uint64_t R = Actual.x[S->rm];
            uint64_t Value = 0;

            switch (S->kind) {
            case ARMITO_IR_OP_ADD:
                Value = L + R;
                break;

            case ARMITO_IR_OP_SUB:
                Value = L - R;
                break;

            case ARMITO_IR_OP_AND:
                Value = L & R;
                break;

            case ARMITO_IR_OP_OR:
                Value = L | R;
                break;

            case ARMITO_IR_OP_XOR:
                Value = L ^ R;
                break;

            default:
                CHECK(FALSE);
            }

            Direct.x[S->rd] = Value;
            Direct.pc += 4;

            ArmitoReferenceOptions Options = {
                .memory = NULL,
                .instruction_bytes = 4
            };

            ArmitoReferenceResult Reference;

            CHECK(ArmitoReferenceExecuteExtended(
                &DecodedIR,
                DecodedIR.blocks[0].id,
                &Expected,
                &Options,
                &Reference)
                == ARMITO_REF_SUCCESS);

            CHECK(Reference.committed);
            CHECK(Reference.completed_operations == 1);

            CHECK(TRANSMacHOSTExecuteStateBlock(
                &DecodedNative, Entry, &Actual)
                == TRANSMACHOST_X86_OK);

            CHECK(CompareMem(
                &Actual, &Expected,
                sizeof(Actual)) == 0);

            CHECK(CompareMem(
                &Actual, &Direct,
                sizeof(Actual)) == 0);

            CHECK(Actual.pc == S->pc + 4);

            ++Executions;
        }

        ++Accepted;
    }

    CHECK(Accepted == 74);
    CHECK(Executions == 9472);

Cleanup:

    {
        EFI_STATUS FreeStatus = uefi_call_wrapper(
            BS->FreePages, 2, Address, 1);

        if (EFI_ERROR(FreeStatus) && !EFI_ERROR(Status))
            Status = FreeStatus;
    }

    if (EFI_ERROR(Status))
        return Status;

    Print(L"C3_EFI_DECODER_CHECKS=%u\n", Checks);
    Print(L"C3_EFI_DECODER_ACCEPTED=%u\n", Accepted);
    Print(L"C3_EFI_DECODER_NATIVE_EXECUTIONS=%u\n", Executions);
    Print(L"C3_EFI_DECODER_REJECTED=0\n");
    Print(L"C3_EFI_DECODER_C2_DIFFERENTIAL=PASS\n");
    Print(L"C3_EFI_DECODER_ARCHITECTURAL_COMPARISON=PASS\n");
    Print(L"C3_EFI_ORIGINAL_DCP_EXECUTION=PASS\n");

    return EFI_SUCCESS;
}
