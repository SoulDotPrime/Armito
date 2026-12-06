<!-- ARMITO-CONSOLIDATION-BEGIN -->

# FIRMFixIMP — Current Integration Boundary

**Baseline:** Armito v0.1.0-alpha
**Release identity:** Architectural Foundation
**Primary guest:** Apple M3 / T8122
**Compatibility baseline:** Apple M2 / T8112
**Guest ABI:** AArch64 / ARM64e
**Initial host:** x86-64
**Primary compiler:** GCC
**Development policy:** macOS-first
**Current priority:** C2 — Reference Semantic Execution

FIRMFixIMP remains a planned firmware preparation, loading and compatibility subsystem.

Firmware extraction and inventory preparation have been performed locally. Complete integrity verification, runtime loading, Apple boot contracts and installation remain pending.

Firmware versions must not be mixed without verified compatibility evidence.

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

# FIRMFixIMP

**Status:** Approved architecture; implementation pending.

## Purpose

Manage firmware resources required to initialize Apple macOS
BaseSystem and subsequently boot the installed macOS system.

FIRMFixIMP does not replace CPUToCPU or the architectural execution
infrastructure.

## Installer mode

- Inventory firmware extracted from a selected IPSW.
- Preserve original firmware and manifest provenance.
- Validate component identities and dependencies.
- Prepare required boot resources.
- Manage BaseSystem and restore ramdisk resources.
- Coordinate firmware adaptation with guest architecture.

## Installed-system mode

- Discover the installed macOS volume group.
- Resolve installed boot resources and system versions.
- Prepare required runtime firmware adaptations.
- Preserve compatibility across system updates.
- Support recovery and rollback policies.

## Firmware resource classes

- BuildManifest and restore metadata.
- LLB and iBoot.
- DeviceTree.
- Kernelcache.
- SPTM and TXM.
- Storage and coprocessor firmware.
- Graphics and neural firmware.
- Trust caches and associated integrity metadata.
- BaseSystem and restore ramdisk.

The exact required inventory depends on the selected IPSW,
hardware identity and boot path.

Ramdisk.bin, when generated, is a derived artifact and must retain
provenance to its original source.

## Constraints

Do not mix firmware components from incompatible system builds.
Do not claim Apple security-policy compatibility without validation.
Do not treat firmware availability as successful firmware execution.

## Persistence

FIRMFixIMP resources are intended to reside in the dedicated
Armito Infrastructure APFS volume.

Original Apple Preboot and Recovery resources should be reused
where compatible and safe.
