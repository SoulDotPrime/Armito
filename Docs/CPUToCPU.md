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
