# TRANSMacHOST

## Translation Engine

**Status:** Planned.
**Parent subsystem:** CPUToCPU.
**Initial guest:** Apple M3 / AArch64 / ARM64e.
**Initial host:** x86-64.
**First implementation stage:** C3.

TRANSMacHOST is the official translation engine of Armito.

Its responsibility is to lower validated guest semantics into
executable host instructions while preserving architectural effects.

## Responsibilities

- Host instruction selection.
- Register allocation.
- Block translation.
- Guest architectural state preservation.
- Exception-safe execution.
- JIT compilation.
- AOT compilation.
- Persistent translation cache.
- Cache invalidation.
- Adaptive optimization.

## Architectural boundaries

CPUToCPU owns interarchitecture communication and dispatch.

Universal IR represents architecture-independent operations.

Reference semantic execution establishes correctness contracts
against which translated execution can be compared.

TRANSMacHOST consumes those contracts without duplicating the
reference architectural model.

## Host capability policy

Translation must respect detected host capabilities.

AVX2 must not be an unconditional requirement for the initial
x86-64 backend.

Unavailable host instructions require an equivalent supported
instruction sequence or a validated semantic fallback.

## Correctness requirements

- Preserve guest register and flag semantics.
- Preserve memory ordering and architectural exceptions.
- Reject unsupported operations explicitly.
- Respect ARM64e authentication contracts.
- Validate translated results against reference execution.
- Avoid per-instruction global communication locks.
- Preserve firmware execution authorization boundaries.

## Implementation roadmap

| Stage | Objective |
|---|---|
| C3 | x86-64 backend |
| C4 | Block translation and execution |
| C5 | JIT |
| C6 | AOT and persistent cache |
| C7 | Adaptive optimization |

C8 integrates multicore execution through CPUToCPU.

No functional translation backend is claimed by this document.
