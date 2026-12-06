<!-- ARMITO-CONSOLIDATION-BEGIN -->

## Current Apple system register scope

The implementation includes the Apple system register catalog,
Apple M3 register candidates and access infrastructure.

Catalog presence must not be interpreted as complete register
semantics or authorized guest access.

The EFI entry distinguishes:

    APPLE_SYSREG_CATALOG=READY
    APPLE_SYSREG_BACKEND=PENDING

Unknown or unresolved register behavior must remain explicit.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Apple System Register Catalog

Reference: Darwin-M3 local workspace.

Extracted unique encodings: 267
Encoding conflicts recorded: 1

The catalog contains immutable descriptors and uses
binary search without shared mutable lookup results.

The existing generic AARCH64SysReg API is unchanged.

Permissions describe the reference implementation,
not independently verified Apple hardware behavior.

Catalog recognition does not imply semantic execution.

Pending:
- T8122-specific hardware validation.
- Decoder profile-aware resolution.
- Per-vCPU system register storage.
- Fast IPI execution.
- MMU and SPTM semantics.
- Provenance and license review before distribution.
