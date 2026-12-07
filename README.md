<!-- Armito | Main project entry point -->

<div align="center">

<h1>ARMITO</h1>

<img src="Docs/Assets/armito-logo.png" alt="Armito — blue silicon processor emblem" width="230">

<h3>Cross-Architecture Execution Infrastructure</h3>

<p><strong>From guest architecture to host execution.</strong></p>

<p>
  <a href="https://github.com/SoulDotPrime/Armito/commit/847a92d150a5d391be6c013c0ef75222857ead21"><img src="https://img.shields.io/badge/Development-v0.1.04--alpha-0078E8?style=flat-square&amp;labelColor=101B2B" alt="Development: v0.1.04-alpha"></a>
  <a href="Docs/M3ROADMAP.md"><img src="https://img.shields.io/badge/Guest-Apple%20M3%20%2F%20T8122-00B8E6?style=flat-square&amp;labelColor=101B2B" alt="Primary guest: Apple M3 / T8122"></a>
  <a href="Docs/COMPATIBILITY.md"><img src="https://img.shields.io/badge/Host-x86--64-0078E8?style=flat-square&amp;labelColor=101B2B" alt="Initial host: x86-64"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--2.0--only-C8D5E3?style=flat-square&amp;labelColor=101B2B" alt="License: GPL-2.0-only"></a>
</p>

<p>
  <a href="#vision">Vision</a> &nbsp;·&nbsp;
  <a href="#architecture">Architecture</a> &nbsp;·&nbsp;
  <a href="#development-status">Development status</a> &nbsp;·&nbsp;
  <a href="#documentation-navigator">Documentation</a> &nbsp;·&nbsp;
  <a href="#development-and-validation">Development</a>
</p>

<p>
  <a href="https://discord.gg/f5JBzyFqWE"><img src="https://img.shields.io/badge/Discord-Join%20our%20community-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white&amp;labelColor=101B2B" alt="Join the official Armito Discord community"></a><br>
  <strong>Our official Discord community is now open!</strong><br>
  <sub>Public Beta · Global · Brazil · China · Russia · USA</sub>
</p>

</div>

---

## Armito — A Brazilian Engineering Initiative 🇧🇷

Armito is an independent Brazilian research and engineering initiative founded by [SoulDotPrime](https://github.com/SoulDotPrime), focused on cross-architecture translation, firmware interoperability, and host-adaptive execution infrastructure. Originating in Brazil, the project welcomes international collaboration.

## Vision

Armito is a modular, firmware-oriented infrastructure designed to bridge different processor architectures through architectural modeling, semantic execution, native execution where compatible, and host-specific translation.

Its first practical objective is to enable **Apple Silicon macOS execution on supported x86-64 hardware**, beginning with Apple M3 / T8122. Its long-term objective extends beyond a single operating system, processor family or host/guest combination.

<table>
  <tr>
    <th align="left" width="50%">Immediate direction</th>
    <th align="left" width="50%">Long-term direction</th>
  </tr>
  <tr>
    <td valign="top"><strong>macOS-first</strong><br>Reconstruct the architectural and firmware execution environment required by the initial Apple Silicon target, with evidence-driven integration.</td>
    <td valign="top"><strong>Multi-architecture infrastructure</strong><br>Separate guest decoding, universal semantics, hardware adaptation and host execution so additional architecture pairs can be introduced over time.</td>
  </tr>
</table>

The project is not a complete virtual machine or a ready-to-install macOS boot solution. Its strategy is to preserve original macOS application binaries rather than rely on modifying them.

## Architecture

<div align="center">

<table>
  <tr><th colspan="3">GUEST ARCHITECTURE</th></tr>
  <tr><td colspan="3" align="center"><strong>Apple M3 / T8122</strong><br>AArch64 · ARM64e · Firmware · Architectural State</td></tr>
  <tr><td colspan="3" align="center">↓</td></tr>
  <tr><td colspan="3" align="center"><strong><a href="Docs/DECODER.md">Decoder</a></strong><br>Instruction recognition and operand extraction</td></tr>
  <tr><td colspan="3" align="center">↓</td></tr>
  <tr><td colspan="3" align="center"><strong><a href="Docs/IR.md">Universal IR</a></strong><br>Architecture-independent operation contracts</td></tr>
  <tr><td colspan="3" align="center">↓</td></tr>
  <tr><td colspan="3" align="center"><strong><a href="Docs/CPUToCPU.md">CPUToCPU</a></strong><br>Bidirectional communication · Coordination · Execution dispatch</td></tr>
  <tr><td colspan="3" align="center">↓</td></tr>
  <tr>
    <td align="center" width="33%"><strong>Reference execution</strong><br>Semantic model</td>
    <td align="center" width="34%"><strong><a href="Docs/TRANSMacHOST.md">TRANSMacHOST</a></strong><br>Host translation</td>
    <td align="center" width="33%"><strong>Native / hybrid</strong><br>Where compatible</td>
  </tr>
  <tr><td colspan="3" align="center">↓</td></tr>
  <tr><th colspan="3">HOST ARCHITECTURE · x86-64</th></tr>
</table>

<sub>Conceptual architecture — not a claim of complete end-to-end implementation.</sub>

</div>

### Supporting infrastructure

| Subsystem | Architectural responsibility |
|---|---|
| [ArmitoBoot](Docs/BOOT-EFI.md) | EFI bootstrap, initialization and boot handoff |
| [Core](Docs/CORE.md) | Central orchestration, lifecycle and subsystem contracts |
| [GUESTSpecHOST](Docs/GUESTSpecHOST.md) | Guest/host capability correlation and adaptive execution planning |
| [FIRMFixIMP](Docs/FIRMFixIMP.md) | Firmware inventory, preparation and adaptation |
| [Apple architectural models](Docs/T8122-INTEGRATION.md) | CPU state, registers, memory, interrupts and platform behavior |
| [Armito Infrastructure](Docs/ARMITO-INFRASTRUCTURE.md) | Planned persistent infrastructure, firmware state and translation caches |

<!-- ARMITO-CONSOLIDATION-BEGIN -->

## Development Status

<div align="center">

<img src="https://img.shields.io/badge/Stage-Experimental%20Alpha-00B8E6?style=for-the-badge&amp;labelColor=101B2B" alt="Stage: experimental alpha">
<img src="https://img.shields.io/badge/macOS%20Boot-Not%20Demonstrated-40576D?style=for-the-badge&amp;labelColor=101B2B" alt="macOS boot not demonstrated">

</div>

| Development parameter | Current public baseline |
|---|---|
| Latest versioned source commit | [v0.1.04-alpha](https://github.com/SoulDotPrime/Armito/commit/847a92d150a5d391be6c013c0ef75222857ead21) |
| Documented foundation | v0.1.0-alpha — Architectural Foundation |
| Primary guest | Apple M3 / T8122 |
| Compatibility reference | Apple M2 / T8112 |
| Guest instruction architecture | AArch64 / ARM64e |
| Initial host | x86-64 |
| Primary compiler | GCC |
| Development focus | Controlled semantic execution, translation and firmware preparation |

### Implementation snapshot

| Engineering layer | Published state |
|---|---|
| EFI bootstrap, guest memory, capability discovery and execution planning | Integrated foundation |
| Apple CPU state, SysReg, MMU, SMP and FastIPI | Architectural infrastructure integrated or validated within documented scope |
| AppleAIC, AppleTimer and HostClock | EFI runtime validation recorded |
| Universal IR and CPUToCPU communication | Foundation validation recorded |
| Reference semantic execution | Controlled execution implementation and host/EFI self-test paths present |
| TRANSMacHOST x86-64 backend | Initial lowering, decoder binding and native execution components present |
| Firmware runtime | Staging and preparation code present; unrestricted firmware execution not demonstrated |
| JIT, AOT and adaptive optimization | Broader integration remains a roadmap objective |
| macOS BaseSystem, XNU, graphical interface and installed macOS | Not demonstrated in the published baseline |

Source code inspection confirms the presence of initial execution components in v0.1.04-alpha; it does not establish complete instruction coverage or successful execution on every host. The public EFI entry still reports firmware execution as pending. Unpublished development checkpoints are not represented as released capabilities.

### Engineering evidence

<details>
<summary><strong>Recorded foundation validation — expand</strong></summary>

<br>

<table>
  <tr><th align="left">Subsystem</th><th align="right">Documented checks</th></tr>
  <tr><td>Universal IR — host + EFI</td><td align="right"><strong>33,308,035</strong></td></tr>
  <tr><td>CPUToCPU — host + EFI</td><td align="right"><strong>763</strong></td></tr>
  <tr><td>CPUToCPU reported failures</td><td align="right">0</td></tr>
</table>

These figures are recorded local results from the v0.1.0-alpha foundation, not independent CI results, instruction-coverage percentages or evidence of a complete macOS boot. See [STATUS.md](Docs/STATUS.md) for scope, GCC builds, sanitizers and EFI integration records.

</details>

### Development path

| Milestone | Direction |
|---|---|
| Foundation | EFI architectural infrastructure, Universal IR and CPUToCPU communication |
| Reference execution | Architectural semantics and controlled execution |
| Host translation | TRANSMacHOST lowering, executable host blocks and integration |
| Firmware execution | Firmware preparation, device behavior and guest execution validation |
| Runtime optimization | JIT, AOT, persistent cache and adaptive execution |
| Operating system integration | Recovery / BaseSystem, installation, runtime and graphics |

The sequence represents development direction, not a completion schedule. See [MASTER](Docs/MASTER.md), [STATUS](Docs/STATUS.md), [M3ROADMAP](Docs/M3ROADMAP.md) and the latest commits for technical boundaries.

<!-- ARMITO-CONSOLIDATION-END -->

> [!IMPORTANT]
> Armito is experimental research software. A decoder test, EFI initialization, reference execution or firmware staging result does not by itself establish full guest execution or macOS compatibility. GPU acceleration and Apple Intelligence are not demonstrated capabilities.

---

## Documentation Navigator

Start with **MASTER**, **STATUS** and the latest source changes. Historical records are retained for traceability; documentation baselines may lag behind the source tree.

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
| [CPUToCPU](Docs/CPUToCPU.md) | Interarchitecture communication and execution dispatch |
| [TRANSMacHOST](Docs/TRANSMacHOST.md) | Translation engine, host backends and optimization |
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
| [APPLE-BOOT-GRAPHICS](Docs/APPLE-BOOT-GRAPHICS.md) | Apple boot graphics research and integration |

### Historical engineering records

| Document | Purpose |
|---|---|
| [APPLE_M2_COVERAGE](Docs/APPLE_M2_COVERAGE.md) | Historical Apple M2 architectural coverage |
| [APPLE_M2_COVERAGE_RECONCILIATION](Docs/APPLE_M2_COVERAGE_RECONCILIATION.md) | Reconciliation of historical M2 coverage |
| [CORE-CLOSURE](Docs/CORE-CLOSURE.md) | Core closure engineering record |
| [PHASE_35_CLOSURE](Docs/PHASE_35_CLOSURE.md) | Phase 35 closure engineering record |


---

## Development and Validation

Armito prioritizes reproducible engineering evidence, scoped validation and clear separation between architectural recognition, semantics, translation and full system execution.

### Repository layout

- `Boot/` — firmware entry and boot handoff.
- `Core/` — module lifecycle, configuration, dispatch, and coordination.
- `Architecture/AARCH64/` — source-architecture CPU state and architecture-specific behavior.
- `Formats/MachO/` — Mach-O container parsing for architecture identification.
- `Decoder/` — instruction recognition, validation, and operand decoding.
- `IR/` — the universal intermediate representation.
- `CPUToCPU/` — reference execution and interarchitecture communication.
- `CPUToCPU/TRANSMacHOST/` — host translation backend and lowering infrastructure.
- `Translator/JIT/` — JIT translation area under development.
- `Hardware/` — device identification, descriptions, and capabilities.
- `Platform/` — machine models (Mac14_3, FX8320E).
- `Compatibility/` — CPU and GPU adaptation mechanisms (logic separated from hardware descriptions).
- `Tools/Catalog/` — catalog maintenance and generation tooling.
- `Tests/` — host tests grouped by subsystem; AArch64 fixtures are in `Tests/Fixtures/AARCH64/`.
- `Docs/` — architecture, compatibility, status, decisions, and roadmap documentation.

### Host tests

Run the host suite from the repository root:

```sh
make test
```

The catalog-specific structural and differential checks can also be run with:

```sh
make catalog-test
```

Catalog data remains with the AArch64 decoder (`Decoder/AARCH64/Catalog/`); the generation tool lives in `Tools/Catalog/catalog_tool.py`. Test-only samples are kept under `Tests/Fixtures/`.

## Community

Armito welcomes constructive technical discussion, reproducible reports and international collaboration. Please use the [issue tracker](https://github.com/SoulDotPrime/Armito/issues) for project-relevant reports.

The [official Armito Discord community](https://discord.gg/f5JBzyFqWE) is now open in Public Beta. Join technical discussions, submit issues through VALIDTICKET and contribute solutions to the project.

Choose one permanent community: GLOBAL (English), BR (Brazilian Portuguese), CHINA (Mandarin), RUSSIAN (Russian) or EUA (English). GLOBAL access is included with every selection.

Community membership does not automatically grant repository or development branch access.

**[Join the official Armito Discord →](https://discord.gg/f5JBzyFqWE)**

## License

Copyright © 2026 SoulDotPrime.

Armito is licensed under the GNU General Public License v2.0 only (GPL-2.0-only).

Armito is an original project developed by SoulDotPrime. Independent forks are encouraged to clearly identify themselves as unofficial derivatives and preserve the original attribution.

See [LICENSE](LICENSE) for the full license terms.


---

<div align="center">
  <strong>ARMITO</strong><br>
  <sub>Independent engineering · Brazilian origin · Open research</sub>
</div>
