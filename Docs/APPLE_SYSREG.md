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
