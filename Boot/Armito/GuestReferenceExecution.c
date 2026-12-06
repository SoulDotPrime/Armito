#include <efi.h>
#include <efilib.h>

#include "GuestReferenceExecution.h"
#include "../../CPUToCPU/Includes/ReferenceDispatch.h"

EFI_STATUS ArmitoGuestNativeExecutionSelfTest(void);

static ArmitoIRContext IR;
static AARCH64CPUState CPU;
static ArmitoC2CContext Communication;
static ArmitoReferenceDispatch Backend;

#define VERIFY(x) do { \
    ++Checks; \
    if (!(x)) { \
        Print(L"C2_EFI_FAILURE_LINE=%u\n", \
            (UINTN)__LINE__); \
        return EFI_DEVICE_ERROR; \
    } \
} while (0)

#define IR_OK(x) VERIFY((x) == ARMITO_IR_SUCCESS)

EFI_STATUS ArmitoGuestReferenceExecutionSelfTest(void)
{
    UINTN Checks = 0;

    SetMem(&CPU, sizeof(CPU), 0);
    SetMem(&Backend, sizeof(Backend), 0);

    CPU.pc = 0x1000;

    ArmitoIRTypeID Type;
    ArmitoIRValueID A, B, Out;
    ArmitoIROperationID Op;
    ArmitoIRLabelID Entry, Callee;

    IR_OK(ArmitoIRContextInitialize(&IR));

    IR_OK(ArmitoIRContextTypesRegister(
        &IR, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &Type));

    IR_OK(ArmitoIRContextValuesDeclare(
        &IR, ARMITO_IR_VALUE_IMMEDIATE,
        Type, "a", &A));

    IR_OK(ArmitoIRContextValuesDeclare(
        &IR, ARMITO_IR_VALUE_IMMEDIATE,
        Type, "b", &B));

    IR_OK(ArmitoIRContextValuesDeclare(
        &IR, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        Type, "x0", &Out));

    IR_OK(ArmitoIRContextValuesSetImmediate(
        &IR, A, 100));

    IR_OK(ArmitoIRContextValuesSetImmediate(
        &IR, B, 200));

    IR_OK(ArmitoIRContextCPUStateMap(
        &IR, ARMITO_IR_REG_GPR,
        0, 64, "X0", Out));

    IR_OK(ArmitoIRContextBlockBegin(
        &IR, 0x1000, "entry", &Entry));

    ArmitoIRValueID Inputs[2] = {A, B};

    IR_OK(ArmitoIRContextOperationEmit(
        &IR, ARMITO_IR_OP_ADD,
        Type, Out, Inputs, 2, &Op));

    ArmitoIROperationID Call;

    IR_OK(ArmitoIRContextOperationEmit(
        &IR, ARMITO_IR_OP_CALL,
        0, 0, NULL, 0, &Call));

    IR_OK(ArmitoIRContextBlockEnd(&IR));

    IR_OK(ArmitoIRContextBlockBegin(
        &IR, 0x2000, "callee", &Callee));

    ArmitoIRValueID LR;

    IR_OK(ArmitoIRContextValuesDeclare(
        &IR, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        Type, "lr", &LR));

    IR_OK(ArmitoIRContextCPUStateMap(
        &IR, ARMITO_IR_REG_GPR,
        30, 64, "X30", LR));

    IR_OK(ArmitoIRContextOperationEmit(
        &IR, ARMITO_IR_OP_RETURN,
        0, 0, &LR, 1, &Op));

    IR_OK(ArmitoIRContextBlockEnd(&IR));

    IR_OK(ArmitoIRContextOperationSetTarget(
        &IR, Call, Callee, 0));

    IR_OK(ArmitoIRContextFinalize(&IR));

    IR_OK(ArmitoIRContextValidateForExecution(&IR));

    ArmitoC2CEndpoint Guest = {
        .architecture = ARMITO_C2C_ARCH_AARCH64,
        .cpu_count = 1
    };

    ArmitoC2CEndpoint Host = {
        .architecture = ARMITO_C2C_ARCH_X86_64,
        .cpu_count = 1
    };

    Backend.states[0] = &CPU;
    Backend.count = 1;

    VERIFY(ArmitoC2CInitialize(
        &Communication, &Guest, &Host)
        == ARMITO_C2C_SUCCESS);

    VERIFY(ArmitoC2CRegisterBackend(
        &Communication,
        ARMITO_C2C_EMULATION,
        ArmitoReferenceDispatchControlled,
        &Backend) == ARMITO_C2C_SUCCESS);

    VERIFY(ArmitoC2CSetBackendReady(
        &Communication,
        ARMITO_C2C_EMULATION, 1)
        == ARMITO_C2C_SUCCESS);

    ArmitoC2CRequest Request = {
        .sequence = 1,
        .cpu_id = 0,
        .kind = ARMITO_C2C_REQUEST_SYNCHRONIZE,
        .direction = ARMITO_C2C_GUEST_TO_HOST,
        .mode = ARMITO_C2C_EMULATION,
        .guest_pc = 0x1000,
        .argument = {Entry, 8},
        .ir = &IR
    };

    ArmitoC2CResponse Response;

    VERIFY(ArmitoC2CDispatch(
        &Communication, &Request, &Response)
        == ARMITO_C2C_SUCCESS);

    VERIFY(CPU.x[0] == 300);
    VERIFY(CPU.x[30] == 0x1008);
    VERIFY(CPU.pc == 0x2000);
    VERIFY(Response.completed_operations == 2);
    VERIFY(Response.result[2] == 1);

    Request.sequence++;
    Request.guest_pc = 0x2000;
    Request.argument[0] = Callee;
    Request.argument[1] = 4;

    VERIFY(ArmitoC2CDispatch(
        &Communication, &Request, &Response)
        == ARMITO_C2C_SUCCESS);

    VERIFY(CPU.pc == 0x1008);
    VERIFY(CPU.x[30] == 0x1008);
    VERIFY(Response.completed_operations == 1);

    Request.sequence++;
    Request.kind = ARMITO_C2C_REQUEST_EXECUTE;
    Request.guest_pc = CPU.pc;

    VERIFY(ArmitoC2CDispatch(
        &Communication, &Request, &Response)
        == ARMITO_C2C_DENIED);

    VERIFY(Communication.execution_authorized == 0);

    Print(L"C2_EFI_REFERENCE_CHECKS=%u\n", Checks);
    Print(L"C2_EFI_REFERENCE_FAILURES=0\n");
    Print(L"C2_EFI_DIRECT_CALL=PASS\n");
    Print(L"C2_EFI_LINK_REGISTER=PASS\n");
    Print(L"C2_EFI_RETURN=PASS\n");
    Print(L"C2_EFI_CPUToCPU_DISPATCH=PASS\n");
    Print(L"C2_EFI_FIRMWARE_EXECUTION=DENIED\n");
    Print(L"C2_EFI_REFERENCE_SELFTEST=PASS\n");

    EFI_STATUS NativeStatus = ArmitoGuestNativeExecutionSelfTest();
    if (EFI_ERROR(NativeStatus))
        return NativeStatus;


    return EFI_SUCCESS;
}
