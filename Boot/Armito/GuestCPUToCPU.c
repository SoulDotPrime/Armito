#include <efi.h>
#include <efilib.h>
#include "GuestCPUToCPU.h"

#define C2C_CAP_SSE2       (1ULL << 0)
#define C2C_CAP_SSE41      (1ULL << 1)
#define C2C_CAP_SSE42      (1ULL << 2)
#define C2C_CAP_AES        (1ULL << 3)
#define C2C_CAP_PCLMUL     (1ULL << 4)
#define C2C_CAP_AVX        (1ULL << 5)
#define C2C_CAP_AVX2       (1ULL << 6)
#define C2C_CAP_FMA        (1ULL << 7)
#define C2C_CAP_BMI1       (1ULL << 8)
#define C2C_CAP_BMI2       (1ULL << 9)
#define C2C_CAP_SHA        (1ULL << 10)
#define C2C_CAP_POPCNT     (1ULL << 11)
#define C2C_CAP_NX         (1ULL << 12)
#define C2C_CAP_LONGMODE   (1ULL << 13)

#define C2C_SYNC_GUEST_STATE 1u
#define C2C_SYNC_HOST_STATE  2u
#define C2C_SYNC_CORRELATION 3u
#define C2C_SYNC_PLAN        4u

static UINT64 GatherCapabilities(
    const ARMITO_HOST_SPEC *Host)
{
    UINT64 Capabilities = 0;

    if (Host->SSE2)
        Capabilities |= C2C_CAP_SSE2;

    if (Host->SSE41)
        Capabilities |= C2C_CAP_SSE41;

    if (Host->SSE42)
        Capabilities |= C2C_CAP_SSE42;

    if (Host->AES)
        Capabilities |= C2C_CAP_AES;

    if (Host->PCLMUL)
        Capabilities |= C2C_CAP_PCLMUL;

    if (Host->AVXUsable)
        Capabilities |= C2C_CAP_AVX;

    if (Host->AVXUsable && Host->AVX2Usable)
        Capabilities |= C2C_CAP_AVX2;

    if (Host->FMA && Host->AVXUsable)
        Capabilities |= C2C_CAP_FMA;

    if (Host->BMI1)
        Capabilities |= C2C_CAP_BMI1;

    if (Host->BMI2)
        Capabilities |= C2C_CAP_BMI2;

    if (Host->SHA)
        Capabilities |= C2C_CAP_SHA;

    if (Host->POPCNT)
        Capabilities |= C2C_CAP_POPCNT;

    if (Host->NX)
        Capabilities |= C2C_CAP_NX;

    if (Host->LongMode)
        Capabilities |= C2C_CAP_LONGMODE;

    return Capabilities;
}

static ArmitoC2CStatus Communicate(
    void *Opaque,
    const ArmitoC2CRequest *Request,
    ArmitoC2CResponse *Response)
{
    ARMITO_GUEST_CPU_TO_CPU *Context = Opaque;

    if (!Context || !Request || !Response)
        return ARMITO_C2C_INVALID_ARGUMENT;

    if (!Context->Initialized ||
        !Context->GuestCPU ||
        Request->cpu_id >= Context->GuestCPU->CPUCount)
        return ARMITO_C2C_INVALID_STATE;

    if (Request->kind != ARMITO_C2C_REQUEST_SYNCHRONIZE)
        return ARMITO_C2C_DENIED;

    AppleSMPVCPU *CPU =
        &Context->GuestCPU->SMP.cpu[Request->cpu_id];

    switch (Request->argument[0]) {
    case C2C_SYNC_GUEST_STATE:
    {
        uint64_t PC;
        uint64_t X0;
        uint8_t NZCV;

        if (Request->direction != ARMITO_C2C_GUEST_TO_HOST)
            return ARMITO_C2C_INVALID_ARGUMENT;

        if (AARCH64CPUStateReadPC(
                &CPU->architecture, &PC)
                != AARCH64_CPU_STATE_SUCCESS ||
            AARCH64CPUStateReadGPR(
                &CPU->architecture, 0, 64,
                AARCH64_GPR31_IS_ZERO, &X0)
                != AARCH64_CPU_STATE_SUCCESS ||
            AARCH64CPUStateReadNZCV(
                &CPU->architecture, &NZCV)
                != AARCH64_CPU_STATE_SUCCESS)
            return ARMITO_C2C_BACKEND_ERROR;

        Response->result[0] = PC;
        Response->result[1] = X0;
        Response->result[2] = NZCV;
        Response->result[3] = CPU->apple.cpu_id;

        return ARMITO_C2C_SUCCESS;
    }

    case C2C_SYNC_HOST_STATE:

        if (Request->direction != ARMITO_C2C_HOST_TO_GUEST)
            return ARMITO_C2C_INVALID_ARGUMENT;

        Response->result[0] = Context->Capabilities;
        Response->result[1] =
            Context->Communication.host.cpu_count;
        Response->result[2] = Context->Host->XCR0;
        Response->result[3] = Context->Host->Hypervisor;

        return ARMITO_C2C_SUCCESS;

    case C2C_SYNC_CORRELATION:

        if (Request->direction != ARMITO_C2C_HOST_TO_GUEST)
            return ARMITO_C2C_INVALID_ARGUMENT;

        Response->result[0] = Context->Matrix->Count;
        Response->result[1] = Context->Matrix->HostWorkers;
        Response->result[2] = Context->Matrix->GuestCPUs;
        Response->result[3] = Context->Matrix->AuthorizedCount;

        return ARMITO_C2C_SUCCESS;

    case C2C_SYNC_PLAN:

        if (Request->direction != ARMITO_C2C_HOST_TO_GUEST)
            return ARMITO_C2C_INVALID_ARGUMENT;

        Response->result[0] = Context->Plan->ReadyCount;
        Response->result[1] = Context->Plan->PendingCount;
        Response->result[2] = Context->Plan->BlockedCount;
        Response->result[3] = Context->Plan->ExecutionAuthorized;

        return ARMITO_C2C_SUCCESS;

    default:
        return ARMITO_C2C_NOT_SUPPORTED;
    }
}

EFI_STATUS ArmitoGuestCPUToCPUInitialize(
    ARMITO_GUEST_CPU_TO_CPU *Context,
    const ARMITO_HOST_SPEC *Host,
    const ARMITO_GUEST_SPEC *Guest,
    const ARMITO_CORRELATION_MATRIX *Matrix,
    const ARMITO_EXECUTION_PLAN *Plan,
    ARMITO_GUEST_CPU_STATE *GuestCPU)
{
    if (!Context || !Host || !Guest ||
        !Matrix || !Plan || !GuestCPU)
        return EFI_INVALID_PARAMETER;

    if (!Host->LongMode ||
        !GuestCPU->Initialized ||
        !GuestCPU->Validated ||
        !GuestCPU->SMPValidated ||
        !Plan->GraphValid)
        return EFI_NOT_READY;

    if (Guest->TargetCPUs != GuestCPU->CPUCount ||
        GuestCPU->CPUCount != APPLE_SMP_CPU_COUNT ||
        Matrix->GuestCPUs != Guest->TargetCPUs ||
        Plan->GuestCPUs != Guest->TargetCPUs ||
        Matrix->HostWorkers == 0 ||
        Matrix->HostWorkers > 0xffffffffULL ||
        Plan->HostWorkers != Matrix->HostWorkers)
        return EFI_COMPROMISED_DATA;

    if (Guest->FirmwareExecutionAuthorized ||
        GuestCPU->SemanticExecutionAuthorized ||
        Matrix->FirmwareExecutionAuthorized ||
        Plan->ExecutionAuthorized)
        return EFI_ACCESS_DENIED;

    SetMem(Context, sizeof(*Context), 0);

    Context->Host = Host;
    Context->Guest = Guest;
    Context->Matrix = Matrix;
    Context->Plan = Plan;
    Context->GuestCPU = GuestCPU;

    Context->Capabilities = GatherCapabilities(Host);

    ArmitoC2CEndpoint GuestEndpoint = {
        ARMITO_C2C_ARCH_AARCH64,
        Guest->TargetCPUs,
        0,
        Guest->SoCID
    };

    ArmitoC2CEndpoint HostEndpoint = {
        ARMITO_C2C_ARCH_X86_64,
        (uint32_t)Matrix->HostWorkers,
        Context->Capabilities,
        0
    };

    if (ArmitoC2CInitialize(
            &Context->Communication,
            &GuestEndpoint,
            &HostEndpoint)
            != ARMITO_C2C_SUCCESS)
        return EFI_DEVICE_ERROR;

    if (ArmitoC2CRegisterBackend(
            &Context->Communication,
            ARMITO_C2C_NATIVE,
            Communicate,
            Context)
            != ARMITO_C2C_SUCCESS)
        return EFI_DEVICE_ERROR;

    if (ArmitoC2CSetBackendReady(
            &Context->Communication,
            ARMITO_C2C_NATIVE, 1)
            != ARMITO_C2C_SUCCESS)
        return EFI_DEVICE_ERROR;

    Context->Initialized = TRUE;

    return EFI_SUCCESS;
}

#define CHECK(x) do { \
    if (!(x)) { \
        Print(L"CPUToCPU_FAILED_LINE=%u\r\n", \
            (UINTN)__LINE__); \
        return EFI_COMPROMISED_DATA; \
    } \
    Context->Checks++; \
} while (0)

EFI_STATUS ArmitoGuestCPUToCPUSelfTest(
    ARMITO_GUEST_CPU_TO_CPU *Context)
{
    if (!Context || !Context->Initialized)
        return EFI_NOT_READY;

    Context->Checks = 0;
    Context->Validated = FALSE;

    CHECK(Context->Communication.execution_authorized == 0);

    CHECK(Context->Communication.guest.cpu_count ==
        Context->GuestCPU->CPUCount);

    CHECK(Context->Communication.host.cpu_count ==
        Context->Matrix->HostWorkers);

    CHECK(Context->Communication.host.capabilities ==
        Context->Capabilities);

    CHECK(!!(Context->Capabilities & C2C_CAP_AVX) ==
        !!Context->Host->AVXUsable);

    CHECK(!!(Context->Capabilities & C2C_CAP_AVX2) ==
        !!(Context->Host->AVXUsable &&
           Context->Host->AVX2Usable));

    for (uint32_t i = 0;
         i < Context->Communication.guest.cpu_count;
         i++) {

        ArmitoC2CRequest Request = {0};
        ArmitoC2CResponse Response;

        AppleSMPVCPU *CPU =
            &Context->GuestCPU->SMP.cpu[i];

        CHECK(CPU->apple.initialized);
        CHECK(CPU->apple.cpu_id == i);

        Request.cpu_id = i;
        Request.mode = ARMITO_C2C_NATIVE;
        Request.kind = ARMITO_C2C_REQUEST_QUERY;
        Request.direction = ARMITO_C2C_GUEST_TO_HOST;

        Request.sequence =
            Context->Communication.channels[i]
                .last_sequence[ARMITO_C2C_GUEST_TO_HOST] + 1;

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_SUCCESS);

        CHECK(Response.result[2] ==
            Context->Guest->TargetCPUs);

        CHECK(Response.result[3] ==
            Context->Matrix->HostWorkers);

        Request.sequence++;
        Request.kind = ARMITO_C2C_REQUEST_SYNCHRONIZE;
        Request.argument[0] = C2C_SYNC_GUEST_STATE;

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_SUCCESS);

        CHECK(Response.result[0] == CPU->architecture.pc);
        CHECK(Response.result[1] == CPU->architecture.x[0]);
        CHECK(Response.result[2] == CPU->architecture.nzcv);
        CHECK(Response.result[3] == CPU->apple.cpu_id);

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_INVALID_STATE);

        Request.direction = ARMITO_C2C_HOST_TO_GUEST;

        Request.sequence =
            Context->Communication.channels[i]
                .last_sequence[ARMITO_C2C_HOST_TO_GUEST] + 1;

        Request.argument[0] = C2C_SYNC_HOST_STATE;

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_SUCCESS);

        CHECK(Response.result[0] == Context->Capabilities);
        CHECK(Response.result[1] == Context->Matrix->HostWorkers);
        CHECK(Response.result[2] == Context->Host->XCR0);

        Request.sequence++;
        Request.argument[0] = C2C_SYNC_CORRELATION;

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_SUCCESS);

        CHECK(Response.result[0] == Context->Matrix->Count);
        CHECK(Response.result[1] == Context->Matrix->HostWorkers);
        CHECK(Response.result[2] == Context->Matrix->GuestCPUs);
        CHECK(Response.result[3] == Context->Matrix->AuthorizedCount);

        Request.sequence++;
        Request.argument[0] = C2C_SYNC_PLAN;

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_SUCCESS);

        CHECK(Response.result[0] == Context->Plan->ReadyCount);
        CHECK(Response.result[1] == Context->Plan->PendingCount);
        CHECK(Response.result[2] == Context->Plan->BlockedCount);
        CHECK(Response.result[3] == 0);

        Request.sequence++;
        Request.kind = ARMITO_C2C_REQUEST_MEMORY;

        CHECK(ArmitoC2CDispatch(
            &Context->Communication,
            &Request, &Response)
            == ARMITO_C2C_DENIED);

        CHECK(Context->Communication.channels[i].busy == 0);
    }

    CHECK(Context->Communication.state == ARMITO_C2C_READY);
    CHECK(Context->Communication.execution_authorized == 0);

    Context->Validated = TRUE;

    Print(L"CPUToCPU_GUEST_CPUS=%u\r\n",
        (UINTN)Context->Communication.guest.cpu_count);

    Print(L"CPUToCPU_HOST_WORKERS=%u\r\n",
        (UINTN)Context->Communication.host.cpu_count);

    Print(L"CPUToCPU_CONTEXT_BYTES=%u\r\n",
        (UINTN)sizeof(*Context));

    Print(L"CPUToCPU_HOST_AVX_USABLE=%s\r\n",
        Context->Host->AVXUsable ? L"YES" : L"NO");

    Print(L"CPUToCPU_HOST_AVX2_USABLE=%s\r\n",
        Context->Host->AVX2Usable ? L"YES" : L"NO");

    Print(L"CPUToCPU_GUEST_STATE_BINDING=PASS\r\n");
    Print(L"CPUToCPU_HOST_SPEC_BINDING=PASS\r\n");
    Print(L"CPUToCPU_GUEST_SPEC_BINDING=PASS\r\n");
    Print(L"CPUToCPU_CORRELATION_BINDING=PASS\r\n");
    Print(L"CPUToCPU_EXECUTION_PLAN_BINDING=PASS\r\n");
    Print(L"CPUToCPU_BIDIRECTIONAL_COMMUNICATION=PASS\r\n");
    Print(L"CPUToCPU_RUNTIME_CHECKS=%u\r\n", Context->Checks);
    Print(L"CPUToCPU_RUNTIME_FAILURES=0\r\n");
    Print(L"CPUToCPU_COMMUNICATION_BACKEND=READY\r\n");
    Print(L"CPUToCPU_SEMANTIC_EXECUTION=CONTROLLED_REFERENCE_READY\r\n");
    Print(L"CPUToCPU_GUEST_EXECUTION_AUTHORIZED=NO\r\n");

    return EFI_SUCCESS;
}
