<!-- ARMITO-CONSOLIDATION-BEGIN -->

# CPUToCPU — Current Implementation

**Baseline:** Armito v0.1.0-alpha
**Release identity:** Architectural Foundation
**Primary guest:** Apple M3 / T8122
**Compatibility baseline:** Apple M2 / T8112
**Guest ABI:** AArch64 / ARM64e
**Initial host:** x86-64
**Primary compiler:** GCC
**Development policy:** macOS-first
**Current priority:** C2 — Reference Semantic Execution

C1 is complete. CPUToCPU is the bidirectional communication and execution coordination subsystem between guest and host.

## Execution architecture

    Apple Silicon Guest
             |
          Decoder
             |
        Universal IR
             |
          CPUToCPU
             |
        Execution Dispatcher
             |
             +-- Reference semantic execution
             +-- Native execution where compatible
             +-- TRANSMacHOST
             |     +-- Host instruction backend
             |     +-- Block translation
             |     +-- JIT
             |     +-- AOT
             |     +-- Persistent cache
             |     +-- Adaptive optimization
             +-- Semantic emulation
             +-- Hybrid execution
             |
          Host CPU

CPUToCPU is the bidirectional interarchitecture communication,
coordination and execution-dispatch subsystem.

TRANSMacHOST is the official name of the translation engine.
It is not a replacement for CPUToCPU or Universal IR.

GUESTSpecHOST supplies architectural capability correlation.
The existing HOSTSpecGUEST implementation name is retained
until an explicit source-level migration is approved.

## Validation evidence

- CPUToCPU host checks: 539.
- CPUToCPU EFI runtime checks: 224.
- CPUToCPU combined checks: 763.
- CPUToCPU reported failures: 0.
- Universal IR host checks: 33,307,843.
- Universal IR EFI runtime checks: 192.
- Universal IR combined checks: 33,308,035.
- CPUToCPU integrated adapter size: 616 bytes.
- Guest CPU contexts: 8.
- QEMU host workers: 4.
- GCC strict and freestanding builds: PASS.
- ASAN and UBSAN validation: PASS within tested scope.
- QEMU/KVM EFI integration: PASS.
- AIC and timer runtime regression: PASS.

Latest C1 checkpoint:

    C1-CPUToCPU-FINAL-20261205-221902

These are recorded local validation results, not independent
continuous-integration or physical Apple silicon results.
Check counts are not instruction coverage percentages.

## Current execution boundary

    CPUToCPU_COMMUNICATION_BACKEND=READY
    CPUToCPU_SEMANTIC_EXECUTION=PENDING
    UIR_DECODER_BINDING=PENDING
    UIR_CPUToCPU_BINDING=PENDING
    UIR_SEMANTIC_EXECUTION=PENDING
    GUEST_EXECUTION_AUTHORIZED=NO
    APPLE_FIRMWARE_EXECUTION=PENDING
    ARMITO_STATE=STANDBY

CPUToCPU currently provides synchronous communication and
read-only architectural state synchronization in the EFI adapter.

Concurrent guest execution, complete decoder lowering,
instruction semantics, translated execution and firmware
authorization remain pending.

The current implementation does not demonstrate:

- Complete Apple M3 instruction execution.
- Physical Apple silicon architectural equivalence.
- Complete SPTM, TXM, SEP or LocalPolicy compatibility.
- Runtime independence from EFI Boot Services.
- APFS installation and update compatibility.
- macOS BaseSystem, XNU or WindowServer execution.
- GPU acceleration or Apple Intelligence functionality.

No macOS application binary modifications are part of the
approved development strategy.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. The current baseline takes precedence.

# CPUToCPU

**Status:** Planned execution subsystem.

## Purpose

Execute guest CPU semantics on the selected host architecture.

Initial target: Apple M3 AArch64/ARM64e to x86-64.

## Execution strategies

| Strategy | Purpose |
|---|---|
| Native | Execute directly compatible operations |
| Translation | Lower guest semantics to host operations |
| Emulation | Reproduce unavailable architectural behavior |
| Hybrid | Combine compatible execution strategies |

## Pipeline

    Guest instruction
        -> Decoder
        -> Operand extraction
        -> UniversalIR
        -> CPUToCPU
        -> Selected execution backend
        -> Guest architectural state

## Implementation order

1. Complete required EFI architectural dependencies.
2. Integrate UniversalIR into the execution environment.
3. Establish reference semantic execution.
4. Implement basic integer and control-flow operations.
5. Integrate MMU-aware memory operations and exceptions.
6. Establish x86-64 lowering and equivalence tests.
7. Introduce block translation and JIT execution.
8. Introduce persistent AOT and adaptive optimization.

## Host baseline

The initial x86-64 backend must not require AVX2 unconditionally.

Host capability discovery must determine available acceleration.
Unsupported instructions require explicit semantic handling or rejection.

## Persistent cache

    Armito Infrastructure/
    └── Cache/
        └── CPUToCPU/
            ├── UIR/
            ├── JIT/
            └── AOT/

Cache entries must identify guest architecture, host capabilities,
firmware/system version, translation ABI and implementation version.

No cached code may be reused without compatibility validation.
