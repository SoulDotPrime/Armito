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
