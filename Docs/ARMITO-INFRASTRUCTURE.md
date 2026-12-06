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
