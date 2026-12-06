# Armito EFI Boot Architecture

**Baseline:** v0.0.76

## Current source topology

    Boot/
    ├── Bootstrap/
    │   └── Bootstrap.c
    ├── Armito/
    │   ├── ArmitoEntry.c
    │   ├── HOSTSpecGUEST.c
    │   ├── GuestSpec.c
    │   ├── CorrelationMatrix.c
    │   ├── ExecutionPlan.c
    │   ├── GuestMemory.c
    │   ├── GuestMemoryBus.c
    │   ├── GuestCPUState.c
    │   └── GuestMMU.c
    └── EFI.mk

## Current execution environment

BOOTX64.EFI provides the bootstrap path.
Armito.efi discovers host capabilities and prepares the guest
execution dependency graph.

The EFI build integrates RAM, MemoryBus, CPU state, MMU, SMP
and FastIPI components.

## Current implementation boundary

AppleAIC EFI integration remains pending.
System register runtime integration remains pending.
UniversalIR and CPUToCPU execution remain pending.

Guest firmware execution is not authorized.

## Boot-services transition

Resources used after ExitBootServices require explicit lifetime
and ownership contracts.

UEFI services must not be used after they become unavailable.

The current EFI initialization path does not demonstrate a complete
post-ExitBootServices guest runtime.

## Next implementation gate

B2.5.6 — AppleAIC EFI Integration.

Preserve existing initialization, self-tests and dependency
resolution while introducing interrupt-controller integration.
