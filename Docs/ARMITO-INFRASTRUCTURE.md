<!-- ARMITO-CONSOLIDATION-BEGIN -->

# Armito Infrastructure — Current Integration Boundary

**Baseline:** Armito v0.1.0-alpha
**Release identity:** Architectural Foundation
**Primary guest:** Apple M3 / T8122
**Compatibility baseline:** Apple M2 / T8112
**Guest ABI:** AArch64 / ARM64e
**Initial host:** x86-64
**Primary compiler:** GCC
**Development policy:** macOS-first
**Current priority:** C2 — Reference Semantic Execution

The approved storage design includes a dedicated Armito Infrastructure APFS volume inside the macOS APFS container.

Firmware, runtime state, recovery and TRANSMacHOST persistent translation caches are intended to reside in that volume.

APFS implementation, installer compatibility and safe update behavior remain unvalidated.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. The current baseline takes precedence.

# Armito Infrastructure

**Status:** Approved architecture; implementation pending.

## Storage model

Dedicated APFS volume within the main macOS APFS container.

Reference budget: 24 GB.
Allocation: dynamic.
Separate physical partition: not required by the approved design.

## Conceptual installed topology

    GPT disk
    ├── EFI System Partition
    │   └── EFI/BOOT/
    │       ├── BOOTX64.EFI
    │       ├── Armito.efi
    │       ├── HOST/HostSpec.xml
    │       └── GUEST/APPLE/M3Spec.xml
    └── macOS APFS container
        ├── Armito Infrastructure
        ├── macOS System
        ├── macOS Data
        ├── Preboot
        ├── Recovery
        └── Other installer-managed Apple volumes

This is a conceptual topology, not a complete specification of
Apple partition and volume requirements.

## Internal volume structure

    Armito Infrastructure/
    ├── Firmware/
    ├── Runtime/
    │   └── FIRMFixIMP/
    ├── Cache/
    │   └── CPUToCPU/
    │       ├── UIR/
    │       ├── JIT/
    │       └── AOT/
    ├── State/
    ├── Recovery/
    └── Updates/

## Requirements

- Preserve Apple System and Data volume separation.
- Avoid unnecessary firmware duplication.
- Bound cache growth according to available storage.
- Validate persistent data before consumption.
- Support safe updates and rollback.
- Preserve the original macOS installation.

## Blockers

APFS access from the Armito execution environment, safe volume
creation, persistent writes, installer compatibility and update
behavior require implementation and validation.

Boot without the installer USB remains an architectural objective.
