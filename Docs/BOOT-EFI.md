<!-- ARMITO-CONSOLIDATION-BEGIN -->

# EFI Runtime — Current Integration Boundary

**Baseline:** Armito v0.1.0-alpha
**Release identity:** Architectural Foundation
**Primary guest:** Apple M3 / T8122
**Compatibility baseline:** Apple M2 / T8112
**Guest ABI:** AArch64 / ARM64e
**Initial host:** x86-64
**Primary compiler:** GCC
**Development policy:** macOS-first
**Current priority:** C2 — Reference Semantic Execution

BOOTX64.EFI and Armito.efi have been validated under QEMU/KVM with OVMF.

| Component | Current status |
|---|---|
| EFI bootstrap | Validated |
| Host capability discovery | Integrated |
| Guest specification | Integrated |
| Correlation matrix | Integrated |
| Execution planning | Integrated |
| Guest memory and MemoryBus | Integrated |
| AppleCPUState | Integrated |
| AppleSysReg | Catalog and state infrastructure validated |
| AppleMMU | Integrated infrastructure |
| AppleSMP and FastIPI | Integrated infrastructure |
| AppleAIC | EFI runtime validated |
| AppleTimer and HostClock | EFI runtime validated |
| Universal IR | Contextual infrastructure and EFI validated |
| CPUToCPU | Bidirectional communication validated |
| GUESTSpecHOST | Partial implementation |
| Reference semantic execution | Next implementation priority |
| TRANSMacHOST | Planned |
| FIRMFixIMP | Planned; firmware inventory prepared |
| Apple firmware execution | Not authorized |
| macOS boot | Not demonstrated |

The runtime remains dependent on EFI services where applicable. Post-ExitBootServices resource ownership is not yet established.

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
