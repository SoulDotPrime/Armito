<!-- ARMITO-CONSOLIDATION-BEGIN -->

# Armito v0.1.0-alpha

**Baseline:** Armito v0.1.0-alpha
**Release identity:** Architectural Foundation
**Primary guest:** Apple M3 / T8122
**Compatibility baseline:** Apple M2 / T8112
**Guest ABI:** AArch64 / ARM64e
**Initial host:** x86-64
**Primary compiler:** GCC
**Development policy:** macOS-first
**Current priority:** C2 — Reference Semantic Execution

Armito is a modular, firmware-oriented, host-adaptive architecture translation and execution infrastructure.

The current release establishes the integrated architectural foundation for future Apple Silicon macOS execution on non-Apple hardware.

macOS execution is not yet supported.

| Stage | Objective | Status |
|---|---|---|
| B2.5 | EFI architectural infrastructure | Complete within current scope |
| B3 | Universal IR infrastructure | Complete within current scope |
| C1 | CPUToCPU foundation | Complete |
| C2 | Reference semantic execution | Next |
| C3 | TRANSMacHOST x86-64 backend | Pending |
| C4 | Block translation and execution | Pending |
| C5 | TRANSMacHOST JIT | Pending |
| C6 | TRANSMacHOST AOT and persistent cache | Pending |
| C7 | Adaptive optimization | Pending |
| C8 | Multicore execution | Pending |

The existing M3 architectural roadmap remains authoritative.
These integration stages do not replace its architectural
requirements or macOS functional closure criteria.

## Current documentation

- [Implementation status](Docs/STATUS.md)
- [Master architecture](Docs/MASTER.md)
- [Apple M3 roadmap](Docs/M3ROADMAP.md)
- [CPUToCPU](Docs/CPUToCPU.md)
- [TRANSMacHOST](Docs/TRANSMacHOST.md)
- [Universal IR](Docs/IR.md)
- [EFI architecture](Docs/BOOT-EFI.md)
- [GUESTSpecHOST](Docs/GUESTSpecHOST.md)
- [FIRMFixIMP](Docs/FIRMFixIMP.md)
- [Armito Infrastructure](Docs/ARMITO-INFRASTRUCTURE.md)

<!-- ARMITO-CONSOLIDATION-END -->

<details>
<summary>Previous consolidation baseline</summary>

## Current Development Direction

**Baseline:** v0.0.76
**Primary target:** Apple M3 / T8122
**Initial host:** x86-64
**Current priority:** AppleAIC EFI integration

Armito is a modular, firmware-oriented, host-adaptive architecture
translation and execution infrastructure.

The current source includes an EFI bootstrap, hardware capability
discovery, guest specification, adaptive execution planning and
guest architectural preparation.

macOS firmware execution and full operating-system boot are not
yet demonstrated.

Current technical references:

- [Master development direction](Docs/MASTER.md)
- [Implementation status](Docs/STATUS.md)
- [Apple M3 roadmap](Docs/M3ROADMAP.md)
- [EFI architecture](Docs/BOOT-EFI.md)
- [CPUToCPU](Docs/CPUToCPU.md)
- [GUESTSpecHOST](Docs/GUESTSpecHOST.md)
- [FIRMFixIMP](Docs/FIRMFixIMP.md)
- [Armito Infrastructure](Docs/ARMITO-INFRASTRUCTURE.md)

Universal architecture support remains a long-term objective.
The immediate development path is macOS-first.

</details>


---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Armito

Armito is a modular project for translating and preparing operations across processor architectures. Its current foundations include an AArch64 decoder, a universal intermediate representation, CPU state models, and a Core lifecycle that coordinates modules.

## Repository layout

- `Boot/` — firmware entry and boot handoff.
- `Core/` — module lifecycle, configuration, dispatch, and coordination.
- `Architecture/AARCH64/` — source-architecture CPU state and architecture-specific behavior.
- `Formats/MachO/` — Mach-O container parsing for architecture identification.
- `Decoder/` — instruction recognition, validation, and operand decoding.
- `IR/` — the universal intermediate representation.
- `Translator/JIT/` — JIT translation area under development.
- `Hardware/` — device identification, descriptions, and capabilities.
- `Platform/` — machine models (Mac14_3, FX8320E).
- `Compatibility/` — CPU and GPU adaptation mechanisms (logic separated from hardware descriptions).
- `Tools/Catalog/` — catalog maintenance and generation tooling.
- `Tests/` — host tests grouped by subsystem; AArch64 fixtures are in `Tests/Fixtures/AARCH64/`.
- `Docs/` — architecture, compatibility, status, decisions, and roadmap documentation.

## Host tests

Run the host suite from the repository root:

```sh
make test
```

The catalog-specific structural and differential checks can also be run with:

```sh
make catalog-test
```

Catalog data remains with the AArch64 decoder (`Decoder/AARCH64/Catalog/`); the generation tool lives in `Tools/Catalog/catalog_tool.py`. Test-only samples are kept under `Tests/Fixtures/`.

## Documentation

- [Documentation index](Docs/README.md)
- [Current status](Docs/STATUS.md)
- [Architecture](Docs/ARCH.md)
- [Compatibility](Docs/COMPATIBILITY.md)
- [Roadmap](Docs/ROADMAP.md)
- [Known failures and limitations](Docs/FAILS.md)
- [Decisions](Docs/DECISIONS.md)

Recognition and architectural validation do not imply that every catalogued instruction has IR translation or an execution backend. See the status and compatibility documents for implemented coverage.

## License

Copyright © 2026 SoulDotPrime.

Armito is licensed under the GNU General Public License v2.0 only (GPL-2.0-only).

Armito is an original project developed by SoulDotPrime. Independent forks are encouraged to clearly identify themselves as unofficial derivatives and preserve the original attribution.

See "LICENSE" [License](LICENSE) for the full license terms.
