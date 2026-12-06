<!-- ARMITO-CONSOLIDATION-BEGIN -->

## Current T8122 EFI integration

The current EFI source integrates guest CPU state, MemoryBus,
AppleMMU, AppleSMP and AppleFastIPI.

AppleAIC is implemented in the architectural layer but is not
yet linked into the current EFI build.

Immediate priority: B2.5.6 — AppleAIC EFI Integration.

The target controller exposes 4096 architectural IRQ lines.
Integration must preserve the existing MemoryBus and SMP
contracts.

Guest execution remains unauthorized.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Apple M3 / T8122 Integration

## Phase 2.2

Introduces an independent guest platform profile for T8122.

Reference workspace:
`/home/gui/Darwin-M3/`

Target board: j615ap.
Kernel target: mac15g.

## Contracts

- Eight guest CPU cores: four performance, four efficiency.
- Sixteen Neural Engine cores.
- 16 KiB guest page configuration.
- ARM64e and pointer authentication requirements.
- Explicit inventory of required SoC components.
- CPU execution planning separated from execution.

## Current implementation

The platform profile is descriptive.
Component presence does not imply device implementation.
CPU execution plans do not execute instructions.

Native virtualization is not selected merely because
the host advertises virtualization support.

The host test uses synthetic host capabilities.
It does not establish that a working JIT exists.

## Reference policy

Darwin-M3 remains read-only.
Firmware binaries are not copied into Armito.
Reference hashes are retained in the workspace checkpoint.

No QEMU implementation code has been imported.

## Pending

- Apple implementation-defined system registers.
- Guest MMU and TLB.
- CPU execution semantics.
- Interrupt and SMP behavior.
- HOSTSpecGUEST capability discovery.
- Device models and hardware acceleration.
- Full EDK2 build validation.
