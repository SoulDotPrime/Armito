#ifndef ARMITO_CPU_TO_CPU_H
#define ARMITO_CPU_TO_CPU_H

#include <stdint.h>
#include <stddef.h>
#include "../../IR/Includes/IRContext.h"

#define ARMITO_C2C_VERSION 1u
#define ARMITO_C2C_SIGNATURE 0x43324331u
#define ARMITO_C2C_MAX_CPUS 8u
#define ARMITO_C2C_BACKEND_COUNT 4u

typedef enum {
    ARMITO_C2C_SUCCESS = 0,
    ARMITO_C2C_INVALID_ARGUMENT,
    ARMITO_C2C_INVALID_STATE,
    ARMITO_C2C_NOT_SUPPORTED,
    ARMITO_C2C_NOT_READY,
    ARMITO_C2C_DENIED,
    ARMITO_C2C_INVALID_IR,
    ARMITO_C2C_BACKEND_ERROR,
    ARMITO_C2C_BUSY
} ArmitoC2CStatus;

typedef enum {
    ARMITO_C2C_UNINITIALIZED = 0,
    ARMITO_C2C_READY,
    ARMITO_C2C_RUNNING,
    ARMITO_C2C_FAILED
} ArmitoC2CState;

typedef enum {
    ARMITO_C2C_NATIVE = 0,
    ARMITO_C2C_TRANSLATION,
    ARMITO_C2C_EMULATION,
    ARMITO_C2C_HYBRID
} ArmitoC2CMode;

typedef enum {
    ARMITO_C2C_ARCH_UNKNOWN = 0,
    ARMITO_C2C_ARCH_AARCH64,
    ARMITO_C2C_ARCH_X86_64
} ArmitoC2CArchitecture;

typedef enum {
    ARMITO_C2C_REQUEST_QUERY = 0,
    ARMITO_C2C_REQUEST_EXECUTE,
    ARMITO_C2C_REQUEST_SYNCHRONIZE,
    ARMITO_C2C_REQUEST_INTERRUPT,
    ARMITO_C2C_REQUEST_EXCEPTION,
    ARMITO_C2C_REQUEST_MEMORY,
    ARMITO_C2C_REQUEST_ATOMIC,
    ARMITO_C2C_REQUEST_BARRIER,
    ARMITO_C2C_REQUEST_TIMER,
    ARMITO_C2C_REQUEST_SYSREG
} ArmitoC2CRequestKind;

typedef enum {
    ARMITO_C2C_GUEST_TO_HOST = 0,
    ARMITO_C2C_HOST_TO_GUEST
} ArmitoC2CDirection;

typedef struct {
    ArmitoC2CArchitecture architecture;
    uint32_t cpu_count;
    uint64_t capabilities;
    uint64_t platform_id;
} ArmitoC2CEndpoint;

typedef struct {
    uint64_t sequence;
    uint32_t cpu_id;
    ArmitoC2CRequestKind kind;
    ArmitoC2CDirection direction;
    ArmitoC2CMode mode;
    uint64_t guest_pc;
    uint64_t argument[4];
    const ArmitoIRContext *ir;
} ArmitoC2CRequest;

typedef struct {
    uint64_t sequence;
    uint32_t cpu_id;
    ArmitoC2CStatus status;
    uint64_t result[4];
    uint64_t completed_operations;
} ArmitoC2CResponse;

typedef ArmitoC2CStatus (*ArmitoC2CHandler)(
    void *opaque,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response
);

typedef struct {
    ArmitoC2CHandler handler;
    void *opaque;
    uint8_t registered;
    uint8_t ready;
} ArmitoC2CBackend;

typedef struct {
    uint64_t last_sequence[2];
    uint64_t requests;
    uint64_t completed;
    uint64_t rejected;
    uint8_t busy;
} ArmitoC2CCPUChannel;

typedef struct {
    uint32_t signature;
    uint32_t version;
    ArmitoC2CState state;

    ArmitoC2CEndpoint guest;
    ArmitoC2CEndpoint host;

    ArmitoC2CBackend backends[ARMITO_C2C_BACKEND_COUNT];
    ArmitoC2CCPUChannel channels[ARMITO_C2C_MAX_CPUS];

    uint8_t execution_authorized;
} ArmitoC2CContext;

ArmitoC2CStatus ArmitoC2CInitialize(
    ArmitoC2CContext *context,
    const ArmitoC2CEndpoint *guest,
    const ArmitoC2CEndpoint *host
);

ArmitoC2CStatus ArmitoC2CRegisterBackend(
    ArmitoC2CContext *context,
    ArmitoC2CMode mode,
    ArmitoC2CHandler handler,
    void *opaque
);

ArmitoC2CStatus ArmitoC2CSetBackendReady(
    ArmitoC2CContext *context,
    ArmitoC2CMode mode,
    uint8_t ready
);

ArmitoC2CStatus ArmitoC2CDispatch(
    ArmitoC2CContext *context,
    const ArmitoC2CRequest *request,
    ArmitoC2CResponse *response
);

ArmitoC2CStatus ArmitoC2CValidate(
    const ArmitoC2CContext *context
);

size_t ArmitoC2CContextSize(void);

#endif
