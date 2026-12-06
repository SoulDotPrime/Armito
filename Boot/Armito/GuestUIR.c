#include <efi.h>
#include <efilib.h>
#include "GuestUIR.h"
#include "../../IR/Includes/IRContext.h"

#define UIR_CONTEXTS 8u

static ArmitoIRContext Contexts[UIR_CONTEXTS];

#define CHECK(x) do { \
    if (!(x)) { \
        Print(L"UIR_FAILED_CHECK_LINE=%u\r\n", (UINTN)__LINE__); \
        return EFI_COMPROMISED_DATA; \
    } \
    Checks++; \
} while (0)

EFI_STATUS ArmitoGuestUIRSelfTest(void)
{
    UINTN Checks = 0;

    Print(L"\r\n========== UNIVERSAL IR RUNTIME ==========\r\n");

    for (UINTN i = 0; i < UIR_CONTEXTS; i++) {
        ArmitoIRContext *Context = &Contexts[i];
        ArmitoIRTypeID Type;
        ArmitoIRValueID Values[3];
        ArmitoIROperationID Operation;
        ArmitoIRLabelID Block;

        CHECK(ArmitoIRContextInitialize(Context)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextTypesRegister(
            Context, ARMITO_IR_CLASS_INT,
            64, 1, 0, 0, "i64", &Type)
            == ARMITO_IR_SUCCESS);

        for (UINTN j = 0; j < 2; j++) {
            CHECK(ArmitoIRContextValuesDeclare(
                Context, ARMITO_IR_VALUE_IMMEDIATE,
                Type, "input", &Values[j])
                == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesSetImmediate(
                Context, Values[j], (i + 1u) * 100u + j)
                == ARMITO_IR_SUCCESS);
        }

        CHECK(ArmitoIRContextValuesDeclare(
            Context, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
            Type, "result", &Values[2])
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextCPUStateMap(
            Context, ARMITO_IR_REG_GPR,
            0, 64, "x0", Values[2])
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextBlockBegin(
            Context, 0x1000u + i * 0x1000u,
            "entry", &Block)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextOperationEmit(
            Context, ARMITO_IR_OP_ADD,
            Type, Values[2], Values, 2, &Operation)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextOperationSetSource(
            Context, Operation, 0, 0, 4)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextOperationEmit(
            Context, ARMITO_IR_OP_RETURN,
            0, 0, NULL, 0, &Operation)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextBlockEnd(Context)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextFinalize(Context)
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextValidateForExecution(Context)
            == ARMITO_IR_SUCCESS);
    }

    for (UINTN i = 0; i < UIR_CONTEXTS; i++) {
        ArmitoIRValue Value;

        CHECK(ArmitoIRContextValuesGet(
            &Contexts[i], 1, &Value)
            == ARMITO_IR_SUCCESS);

        CHECK(Value.immediate == (i + 1u) * 100u);

        CHECK(ArmitoIRContextGetState(&Contexts[i])
            == ARMITO_IR_FINALIZED);

        CHECK(ArmitoIRContextOperationsCount(&Contexts[i])
            == 2u);

        CHECK(ArmitoIRContextBlocksCount(&Contexts[i])
            == 1u);
    }

    CHECK(ArmitoIRContextReset(&Contexts[0])
        == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextOperationsCount(&Contexts[0])
        == 0u);

    for (UINTN i = 1; i < UIR_CONTEXTS; i++) {
        CHECK(ArmitoIRContextValidateForExecution(&Contexts[i])
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextOperationsCount(&Contexts[i])
            == 2u);
    }

    for (UINTN i = 0; i < UIR_CONTEXTS; i++) {
        CHECK(ArmitoIRContextReset(&Contexts[i])
            == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextGetState(&Contexts[i])
            == ARMITO_IR_READY);
    }

    Print(L"UIR_RUNTIME_CONTEXTS=%u\r\n", (UINTN)UIR_CONTEXTS);
    Print(L"UIR_CONTEXT_BYTES=%u\r\n", (UINTN)sizeof(ArmitoIRContext));
    Print(L"UIR_TOTAL_CONTEXT_BYTES=%u\r\n", (UINTN)sizeof(Contexts));
    Print(L"UIR_CONTEXT_ISOLATION=PASS\r\n");
    Print(L"UIR_BLOCK_CONSTRUCTION=PASS\r\n");
    Print(L"UIR_FINALIZATION=PASS\r\n");
    Print(L"UIR_EXECUTION_STRUCTURE_GATE=PASS\r\n");
    Print(L"UIR_CONTEXT_RESET=PASS\r\n");
    Print(L"UIR_RUNTIME_CHECKS=%u\r\n", Checks);
    Print(L"UIR_RUNTIME_FAILURES=0\r\n");
    Print(L"UIR_RUNTIME_BACKEND=READY\r\n");

    return EFI_SUCCESS;
}
