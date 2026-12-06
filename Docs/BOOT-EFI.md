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

## B2.5.7 — AppleTimer Infrastructure Checkpoint

Status: EFI infrastructure validated; architectural closure pending.

- Native x86-64 HostClock with invariant TSC detection.
- Integer nanosecond conversion with fractional remainder.
- EFI TSC calibration using five samples and median selection.
- Eight guest CPUs with sixteen timer channels.
- Independent physical, virtual and AIC IRQ sources.
- Atomic IRQ source arbitration and SMP wakeup.
- HostClock to AppleTimer EFI runtime integration.
- Twelve regression suites: 21,730,057 checks, zero failures.
- QEMU/KVM/OVMF runtime smoke test passed with invariant TSC exposed.
- Calibrated host TSC: 3,109,662,440 Hz.
- Calibration sample spread: 38 PPM.
- Synthetic guest frequency: 24 MHz.
- Guest counter: 2,428,126 ticks.
- Elapsed time: 101,171,928 ns.
- Ten successful runtime polls.

Remaining architectural requirements:

- Confirm actual Apple M3 counter frequency.
- Complete architectural timer SysReg binding.
- Validate timer wraparound and interrupt routing.
- Validate multicore host clock synchronization.
- Implement alternative HPET and ACPI PM clock sources.
- Validate combined timer and AIC device runtime behavior.
- Integrate timer polling with the future execution scheduler.

PlanTimer remains PENDING.
Guest execution remains unauthorized.

Next development phase: B3 — Universal IR.
