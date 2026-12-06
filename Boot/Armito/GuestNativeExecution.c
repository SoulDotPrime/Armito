#include <efi.h>
#include <efilib.h>

#include "../../CPUToCPU/TRANSMacHOST/Includes/StateLowering.h"
#include "../../CPUToCPU/Includes/ReferenceExecution.h"

EFI_STATUS ArmitoGuestDecodedExecutionSelfTest(void);

static ArmitoIRContext IR;
static TRANSMacHOSTNativeBlock Native;

#define VERIFY(X) do { \
    ++Checks; \
    if (!(X)) { \
        Print(L"C3_EFI_FAILURE_LINE=%u\n", (UINTN)__LINE__); \
        Status = EFI_DEVICE_ERROR; \
        goto Cleanup; \
    } \
} while (0)

#define IR_OK(X) VERIFY((X) == ARMITO_IR_SUCCESS)

EFI_STATUS ArmitoGuestNativeExecutionSelfTest(void)
{
    EFI_STATUS Status = EFI_SUCCESS;
    EFI_PHYSICAL_ADDRESS Address = 0;
    BOOLEAN Allocated = FALSE;
    UINTN Checks = 0;
    UINTN Executions = 0;

    ArmitoIRTypeID Type;
    ArmitoIRValueID R[8];
    ArmitoIRLabelID Block;
    ArmitoIROperationID Op;

    static const ArmitoIROperationKind Operations[] = {
        ARMITO_IR_OP_ADD,
        ARMITO_IR_OP_XOR,
        ARMITO_IR_OP_SUB,
        ARMITO_IR_OP_AND,
        ARMITO_IR_OP_OR,
        ARMITO_IR_OP_MUL
    };

    IR_OK(ArmitoIRContextInitialize(&IR));

    IR_OK(ArmitoIRContextTypesRegister(
        &IR, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &Type));

    for (UINTN i = 0; i < 8; ++i) {
        IR_OK(ArmitoIRContextValuesDeclare(
            &IR,
            ARMITO_IR_VALUE_VIRTUAL_REGISTER,
            Type, "gpr", &R[i]));

        IR_OK(ArmitoIRContextCPUStateMap(
            &IR, ARMITO_IR_REG_GPR,
            (uint8_t)i, 64, "gpr", R[i]));
    }

    IR_OK(ArmitoIRContextBlockBegin(
        &IR, 0x1000, "native-block", &Block));

    for (UINTN i = 0; i < 6; ++i) {
        ArmitoIRValueID Inputs[2] = {
            R[i], R[7]
        };

        IR_OK(ArmitoIRContextOperationEmit(
            &IR, Operations[i],
            Type, R[i + 1],
            Inputs, 2, &Op));

        IR_OK(ArmitoIRContextOperationSetSource(
            &IR, Op,
            (uint32_t)(0x1000 + i * 4),
            0, 4));
    }

    IR_OK(ArmitoIRContextBlockEnd(&IR));
    IR_OK(ArmitoIRContextFinalize(&IR));

    VERIFY(TRANSMacHOSTLowerStateBlock(
        &IR, Block, &Native)
        == TRANSMACHOST_X86_OK);

    VERIFY(Native.operations == 6);
    VERIFY(Native.instruction_bytes == 24);
    VERIFY(Native.code.finalized);
    VERIFY(Native.code.size <= 4096);

    Status = uefi_call_wrapper(
        BS->AllocatePages, 4,
        AllocateAnyPages,
        EfiLoaderCode,
        1, &Address);

    if (EFI_ERROR(Status)) {
        Print(L"C3_EFI_CODE_ALLOCATION=FAILED\n");
        goto Cleanup;
    }

    Allocated = TRUE;

    CopyMem(
        (VOID *)(UINTN)Address,
        Native.code.bytes,
        Native.code.size);

    __asm__ __volatile__(
        "cpuid"
        :
        : "a"(0)
        : "rbx", "rcx", "rdx", "memory");

    TRANSMacHOSTNativeEntry Entry =
        (TRANSMacHOSTNativeEntry)(UINTN)Address;

    uint64_t Seed = UINT64_C(0x41524d49544f);

    for (UINTN Round = 0; Round < 128; ++Round) {
        AARCH64CPUState Actual;
        AARCH64CPUState Expected;
        AARCH64CPUState Rejected;

        SetMem(&Actual, sizeof(Actual), 0);

        for (UINTN i = 0; i < 31; ++i) {
            Seed ^= Seed << 13;
            Seed ^= Seed >> 7;
            Seed ^= Seed << 17;

            Actual.x[i] = Seed;
        }

        Actual.pc = 0x1000;
        Actual.sp = Seed & ~UINT64_C(15);
        Actual.nzcv = (uint8_t)(Seed & 15u);

        CopyMem(&Expected, &Actual, sizeof(Actual));

        ArmitoReferenceOptions Options = {
            .memory = NULL,
            .instruction_bytes = 24
        };

        ArmitoReferenceResult Reference;

        VERIFY(ArmitoReferenceExecuteExtended(
            &IR, Block, &Expected,
            &Options, &Reference)
            == ARMITO_REF_SUCCESS);

        VERIFY(Reference.committed);
        VERIFY(Reference.completed_operations == 6);

        VERIFY(TRANSMacHOSTExecuteStateBlock(
            &Native, Entry, &Actual)
            == TRANSMACHOST_X86_OK);

        VERIFY(CompareMem(
            &Actual, &Expected,
            sizeof(Actual)) == 0);

        VERIFY(Actual.pc == 0x1018);

        CopyMem(&Rejected, &Actual, sizeof(Actual));

        VERIFY(TRANSMacHOSTExecuteStateBlock(
            &Native, Entry, &Actual)
            == TRANSMACHOST_X86_INVALID);

        VERIFY(CompareMem(
            &Actual, &Rejected,
            sizeof(Actual)) == 0);

        ++Executions;
    }

Cleanup:

    if (Allocated) {
        EFI_STATUS FreeStatus = uefi_call_wrapper(
            BS->FreePages, 2, Address, 1);

        if (EFI_ERROR(FreeStatus) && !EFI_ERROR(Status))
            Status = FreeStatus;
    }

    if (EFI_ERROR(Status))
        return Status;

    Print(L"C3_EFI_NATIVE_CHECKS=%u\n", Checks);
    Print(L"C3_EFI_NATIVE_BLOCK_EXECUTIONS=%u\n", Executions);
    Print(L"C3_EFI_NATIVE_OPERATIONS=%u\n", Executions * 6);
    Print(L"C3_EFI_NATIVE_FAILURES=0\n");
    Print(L"C3_EFI_MULTI_INSTRUCTION=PASS\n");
    Print(L"C3_EFI_CODE_REUSE=PASS\n");
    Print(L"C3_EFI_GUEST_WRITEBACK=PASS\n");
    Print(L"C3_EFI_C2_DIFFERENTIAL=PASS\n");
    Print(L"C3_EFI_NATIVE_EXECUTION=PASS\n");

    return ArmitoGuestDecodedExecutionSelfTest();
}
