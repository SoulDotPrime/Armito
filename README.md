<h1 align="center">ARMITO</h1>

<p align="center">
  <img src="Docs/Assets/armito-logo.png" alt="Armito logo" width="220">
</p>

<p align="center">
  <em>We are planning a Discord server.</em>
</p>

## Armito — A Brazilian Engineering Initiative 🇧🇷

Armito is an independent Brazilian research and engineering initiative founded by SoulDotPrime, focused on cross-architecture translation, firmware interoperability, and host-adaptive execution infrastructure. Originating in Brazil, the project welcomes international collaboration.

## Documentation Navigator

Start with **MASTER** and **STATUS** for the current baseline. Historical records are retained for traceability and do not override current development status.

### Project overview & development

| Document | Purpose |
|---|---|
| [README](Docs/README.md) | Documentation entry point |
| [WHATISIT](Docs/WHATISIT.md) | Project definition, purpose and vision |
| [MASTER](Docs/MASTER.md) | Authoritative current development direction |
| [STATUS](Docs/STATUS.md) | Implementation, integration and validation status |
| [ROADMAP](Docs/ROADMAP.md) | Long-term universal architecture roadmap |
| [M3ROADMAP](Docs/M3ROADMAP.md) | Apple M3 development milestones |

### Architecture & execution

| Document | Purpose |
|---|---|
| [ARCH](Docs/ARCH.md) | Overall architecture and component relationships |
| [CORE](Docs/CORE.md) | Core lifecycle, orchestration and contracts |
| [DECODER](Docs/DECODER.md) | AArch64 instruction decoding and validation |
| [IR](Docs/IR.md) | Universal intermediate representation |
| [CPUToCPU](Docs/CPUToCPU.md) | CPU translation and execution subsystem |
| [COMPATIBILITY](Docs/COMPATIBILITY.md) | Architecture and execution compatibility boundaries |
| [DECISIONS](Docs/DECISIONS.md) | Recorded architectural decisions |
| [FAILS](Docs/FAILS.md) | Failure model, known limitations and diagnostics |

### Firmware & adaptive infrastructure

| Document | Purpose |
|---|---|
| [BOOT-EFI](Docs/BOOT-EFI.md) | EFI bootstrap and execution environment |
| [GUESTSpecHOST](Docs/GUESTSpecHOST.md) | Guest and host specifications and adaptive planning |
| [FIRMFixIMP](Docs/FIRMFixIMP.md) | Firmware management and adaptation |
| [ARMITO-INFRASTRUCTURE](Docs/ARMITO-INFRASTRUCTURE.md) | Persistent infrastructure and APFS storage design |

### Apple Silicon integration

| Document | Purpose |
|---|---|
| [T8122-INTEGRATION](Docs/T8122-INTEGRATION.md) | Apple M3 / T8122 integration |
| [APPLE_SYSREG](Docs/APPLE_SYSREG.md) | Apple-specific system register infrastructure |

### Historical engineering records

| Document | Purpose |
|---|---|
| [APPLE_M2_COVERAGE](Docs/APPLE_M2_COVERAGE.md) | Historical Apple M2 architectural coverage |
| [APPLE_M2_COVERAGE_RECONCILIATION](Docs/APPLE_M2_COVERAGE_RECONCILIATION.md) | Reconciliation of historical M2 coverage |
| [CORE-CLOSURE](Docs/CORE-CLOSURE.md) | Core closure engineering record |
| [PHASE_35_CLOSURE](Docs/PHASE_35_CLOSURE.md) | Phase 35 closure engineering record |

---

<!-- ARMITO-CONSOLIDATION-BEGIN -->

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

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

## Armito — Historical Overview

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
