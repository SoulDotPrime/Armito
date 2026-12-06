<!-- ARMITO-CONSOLIDATION-BEGIN -->

# Current M3 Integration Priority

**Baseline:** Armito v0.1.0-alpha
**Release identity:** Architectural Foundation
**Primary guest:** Apple M3 / T8122
**Compatibility baseline:** Apple M2 / T8112
**Guest ABI:** AArch64 / ARM64e
**Initial host:** x86-64
**Primary compiler:** GCC
**Development policy:** macOS-first
**Current priority:** C2 — Reference Semantic Execution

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

<details>
<summary>Previous consolidation baseline</summary>

## Current execution priority

The detailed M3-0005D checkpoints below remain valid historical
records. The immediate integration priority is B2.5.6 —
AppleAIC EFI Integration.

The latest architectural checkpoint is M3-0005D.7E.

Architectural reference tests and EFI integration are separate
development tracks. Completion of reference tests does not
automatically close an EFI integration stage.

See [BOOT-EFI.md](BOOT-EFI.md) for the current EFI boundary.

</details>


---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Armito — Apple M3 Architectural Roadmap

## Primary objective

Execute macOS on non-Apple host hardware through Armito.

Primary guest: Apple M3 / T8122.
Compatibility baseline: Apple M2 / T8112.
ABI: Apple ARM64e.
Primary implementation compiler: GCC.
Reference toolchain: LLVM.

The universal AArch64 catalog is infrastructure, not the
current implementation scope.

Universal LLVM/AArch64 expansion is deferred until macOS
is fully functional.

## Development policy

- macOS-first.
- Apple architectural behavior first.
- Preserve existing M2 compatibility.
- Reuse the universal AArch64 decoder.
- Preserve catalog IDs and historical validation evidence.
- Preserve Docs/ROADMAP.md.
- Preserve Darwin-M3 as a read-only reference.
- No macOS application binary modifications.
- No fabricated Apple proprietary behavior.
- No unnecessary implementation of non-Apple extensions.
- No coverage claims based solely on assembler acceptance.
- No automatic commit or push.

## Triple architectural comparison

Every relevant instruction form must be evaluated against
three independent reference dimensions.

### C1 — ARM64e LLVM

- Existing LLVM encoding and operand evidence.
- Apple ARM64e ABI contracts.
- Instruction recognition.
- Operand extraction.
- Aliases and feature requirements.
- Architectural restrictions.

LLVM universal coverage expansion is DEFERRED.

LLVM is a differential reference, not the authority
for proprietary Apple silicon behavior.

### C2 — Apple M2 / T8112

- Existing Apple M2 coverage evidence.
- Existing reconciliation evidence.
- Shared architectural capabilities.
- Compatibility preservation.
- Existing implementation reuse.

LLVM apple-m2 acceptance is inferred applicability,
not physical silicon confirmation.

### C3 — Apple M3 / T8122

- M3-specific architectural applicability.
- M2-to-M3 architectural differences.
- Apple proprietary system registers.
- ARM64e and pointer authentication.
- Privileged architectural behavior.
- macOS kernel and firmware requirements.

LLVM apple-m3 acceptance is inferred applicability,
not physical silicon confirmation.

## Independent coverage dimensions

- Architectural applicability.
- macOS relevance.
- Instruction recognition.
- Operand extraction.
- Semantic implementation.
- Runtime integration.
- Reference execution validation.
- Physical hardware validation.

Unknown applicability must remain UNKNOWN.
Unverified implementation must remain UNVERIFIED.

## macOS relevance classifications

- REQUIRED_CONFIRMED
- REQUIRED_INFERRED
- POTENTIALLY_REQUIRED
- NOT_REQUIRED_CONFIRMED
- UNKNOWN

Absence from an observed firmware corpus does not prove
that an instruction is unnecessary for macOS.

## Implementation priorities

P0: Required Apple M3 behavior.
P1: Shared Apple M2/M3 behavior.
P2: Relevant ARM64e LLVM differential validation.
P3: Optional Apple architectural capabilities.

DEFERRED:
Universal non-Apple ISA expansion.

## M3.00 — Existing architectural baseline

- [x] T8122 platform profile.
- [x] T8122 CPU execution planning.
- [x] AppleSysReg.
- [x] AppleCPUState.
- [x] AppleFastIPI.
- [x] AppleSMP.
- [x] AppleAIC.
- [x] AppleMMU.
- [x] AppleMemoryBus.
- [x] GCC host validation.
- [x] ASAN and UBSAN validation.
- [x] Existing ARM64e regression.
- [ ] Current integrated EDK2 validation.
- [ ] Physical hardware differential validation.

### Existing host validation

| Component | PASS | FAIL |
|---|---:|---:|
| AppleSysReg | 1348 | 0 |
| AppleCPUState | 53 | 0 |
| AppleFastIPI | 908 | 0 |
| AppleSMP | 169 | 0 |
| AppleAIC | 53300 | 0 |
| AppleMMU | 4132 | 0 |
| AppleMemoryBus | 57424 | 0 |
| T8122 | 39 | 0 |
| ARM64e | 514 | 0 |

Validation date: 2026-12-05.

These results validate the existing host test scope.
They do not establish complete instruction execution,
hardware fidelity or macOS boot readiness.

## M3.01 — Triple comparison

- [ ] Preserve existing LLVM reference evidence.
- [ ] Preserve existing Apple M2 evidence.
- [ ] Establish Apple M3 applicability evidence.
- [ ] Compare stable instruction form IDs.
- [ ] Separate confirmed and inferred applicability.
- [ ] Separate Apple proprietary behavior.
- [ ] Produce deterministic comparison reports.
- [ ] Identify macOS-relevant implementation gaps.

## M3.02 — Coverage reconciliation

- [ ] Reuse Phase 3.2 integer evidence.
- [ ] Reuse Phase 3.3 control-flow evidence.
- [ ] Reuse Phase 3.4 memory evidence.
- [ ] Reuse Phase 3.5 security evidence.
- [ ] Reuse Apple M2 reconciliation evidence.
- [ ] Distinguish strict decoder from operand extraction.
- [ ] Classify historical 506 REJECT discrepancy.
- [ ] Classify Phase 3.4.R E-I backlog.
- [ ] Separate validation gaps from implementation gaps.

## M3.03 — Apple decoder closure

- [ ] Complete applicable integer forms.
- [ ] Complete applicable control-flow forms.
- [ ] Complete applicable memory forms.
- [ ] Complete applicable atomic forms.
- [ ] Complete applicable exclusive forms.
- [ ] Complete applicable barrier forms.
- [ ] Complete applicable FP forms.
- [ ] Complete applicable SIMD/NEON forms.
- [ ] Complete applicable cryptographic forms.
- [ ] Complete applicable system/security forms.
- [ ] Validate operands and feature gates.

Non-Apple forms remain outside the active scope unless
new evidence establishes macOS relevance.

## M3.04 — Architectural execution

- [ ] Integer execution.
- [ ] NZCV and condition execution.
- [ ] SP/ZR and register width semantics.
- [ ] Branch, call and return execution.
- [ ] Floating-point execution.
- [ ] SIMD/NEON execution.
- [ ] Cryptographic execution.
- [ ] Atomic execution.
- [ ] Exclusive monitor execution.
- [ ] Memory ordering.

## M3.05 — Apple ARM64e execution

- [ ] Audit existing pointer-authentication implementation.
- [ ] Instruction and data key handling.
- [ ] Pointer signing.
- [ ] Pointer authentication.
- [ ] Authenticated branches and returns.
- [ ] Authenticated loads.
- [ ] Authentication failure behavior.
- [ ] Apple ABI integration.
- [ ] Reference-backed PAC behavior.

## M3.06 — Apple proprietary architectural state

- [ ] T8122-specific SysReg applicability.
- [ ] Decoder profile-aware SysReg resolution.
- [ ] Register access permissions.
- [ ] Per-vCPU architectural integration.
- [ ] Apple register side effects.
- [ ] Resolve or document encoding conflicts.
- [ ] SPTM/TXM architectural requirements.
- [ ] Provenance and license review.

## M3.07 — Memory architecture

- [ ] Integrate instruction execution with AppleMMU.
- [ ] Integrate AppleMemoryBus.
- [ ] Integrate TLB invalidation.
- [ ] Integrate memory permissions.
- [ ] Integrate alignment and translation faults.
- [ ] Integrate atomic memory operations.
- [ ] Integrate exclusive monitors.
- [ ] Integrate cache maintenance.
- [ ] Validate guest memory ordering.

## M3.08 — Privilege and exceptions

- [ ] Exception level transitions.
- [ ] PSTATE updates.
- [ ] Exception entry.
- [ ] Exception return.
- [ ] Synchronous exception delivery.
- [ ] IRQ/FIQ delivery.
- [ ] System instruction execution.
- [ ] Architectural timer integration.

## M3.09 — Multiprocessor execution

- [ ] Integrate eight T8122 CPU contexts.
- [ ] Integrate AppleSMP.
- [ ] Integrate AppleFastIPI.
- [ ] Integrate AppleAIC.
- [ ] WFE/WFI and wakeup behavior.
- [ ] Concurrent guest execution.
- [ ] ThreadSanitizer validation.

## M3.10 — Universal IR integration

- [ ] Apple integer lowering.
- [ ] Apple control-flow lowering.
- [ ] Apple memory lowering.
- [ ] Apple FP/SIMD lowering.
- [ ] ARM64e security lowering.
- [ ] Privileged instruction lowering.
- [ ] Architectural state synchronization.
- [ ] Semantic differential validation.

## M3.11 — HOSTSpecGUEST and CPUToCPU

- [ ] Host capability discovery.
- [ ] Host architectural capability matrix.
- [ ] Native operation selection.
- [ ] Binary translation selection.
- [ ] Semantic emulation selection.
- [ ] Adaptive execution planning.
- [ ] Unsupported capability fallback.

## M3.12 — x86_64 backend

- [ ] Register allocation.
- [ ] Instruction emission.
- [ ] Control-flow emission.
- [ ] Memory access emission.
- [ ] Exception-safe execution.
- [ ] JIT execution.
- [ ] AOT execution.
- [ ] Translation cache.
- [ ] Cache invalidation.
- [ ] Reference execution comparison.

## M3.13 — Bare Armito

- [ ] EDK2 GCC DEBUG build.
- [ ] EDK2 GCC RELEASE build.
- [ ] Freestanding compatibility.
- [ ] EFI runtime integration.
- [ ] Host resource ownership.
- [ ] Guest execution from Armito.efi.

## M3.14 — Apple platform integration

- [ ] Firmware loading.
- [ ] DeviceTree integration.
- [ ] PMGR.
- [ ] DART.
- [ ] ANS.
- [ ] PCIe.
- [ ] SPTM/TXM.
- [ ] DCP.
- [ ] Storage and filesystem access.
- [ ] GPU and ANE integration.
- [ ] Required peripheral models.

## M3.15 — macOS boot

- [ ] Required Apple boot stages.
- [ ] Kernelcache execution.
- [ ] SPTM/TXM initialization.
- [ ] XNU initialization.
- [ ] Device initialization.
- [ ] BaseSystem initialization.
- [ ] Installer functionality.
- [ ] Installed macOS boot.
- [ ] launchd functionality.
- [ ] WindowServer functionality.

## M3.16 — macOS functional closure

- [ ] Stable CPU execution.
- [ ] Stable memory management.
- [ ] Stable graphics.
- [ ] Storage.
- [ ] Networking.
- [ ] Input devices.
- [ ] Audio.
- [ ] Application execution.
- [ ] Required Apple system services.
- [ ] Sleep, shutdown and restart.
- [ ] Reproducible installation.
- [ ] Performance and stability validation.
- [ ] Document remaining limitations.

## M3.17 — Post-macOS expansion

BLOCKED until M3.16 functional closure.

- [ ] Expand universal LLVM comparison coverage.
- [ ] Expand non-Apple AArch64 capabilities.
- [ ] Resume universal architecture backlog.

## Patch policy

Every implementation patch must:

1. Identify a demonstrated gap.
2. Identify its macOS relevance.
3. Reuse existing architecture where possible.
4. Implement the smallest coherent architectural change.
5. Add positive and negative tests.
6. Preserve existing regression evidence.
7. Update this roadmap.
8. Document unresolved behavior.

## Patch history

- M3-0001: macOS-first roadmap foundation.
- M3-0002: NEXT — Triple architectural comparison.


## M3-0002 — Comparison inventory

- [x] Historical LLVM reference imported.
- [x] Existing M2 evidence imported.
- [x] Independent M3 candidate inventory created.
- [x] Stable form IDs preserved.
- [x] Triple comparison matrix generated.
- [x] Deterministic report reproduction.
- [x] M2 evidence integrity verified.
- [ ] M3-specific applicability evidence.
- [ ] macOS firmware instruction relevance.
- [ ] Confirmed implementation gaps.

LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.

M2 support is not automatically promoted to M3 support.
Decoder evidence gaps are not automatically implementation gaps.

Next patch: M3-0003 — macOS-oriented M3 evidence.


## M3-0003A — Historical evidence reconciliation

- [x] Existing family evidence imported where schema permits.
- [x] Strict decoder evidence preserved.
- [x] Historical evidence classified separately.
- [x] Deterministic reports verified.
- [x] M2 evidence preserved.
- [ ] Resolve remaining evidence and schema gaps.
- [ ] Establish M3-specific applicability.

Original candidate review: 1027
Historical evidence recovered: 0
Remaining candidate review: 1027

Historical COMPLETE evidence does not establish M3 hardware
applicability or semantic execution.

LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.


## M3-0003B — Schema-aware reconciliation

- [x] Seven explicit historical report contracts.
- [x] Stable form ID reconciliation.
- [x] Historical witness encoding compatibility checks.
- [x] Strict and historical evidence kept separate.
- [x] Deterministic reproduction.
- [x] Existing M2 evidence preserved.

Shared candidate forms: 1435
Strict complete: 408
Historical evidence recovered: 119
Remaining review: 908
Combined candidate evidence coverage: 36.7247%

This percentage represents inherited decoder evidence,
not confirmed M3 hardware or execution coverage.

LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.

## M3-0004 — Priority architectural inventory

- [x] Seven priority memory instruction families identified.
- [x] 225 candidate forms classified by required feature.
- [ ] Confirm T8122-specific feature applicability.

## M3-0005A — Atomic value semantics

- [x] Host-independent scalar atomic value transformations.
- [x] ADD, CLR, EOR, SET, SMAX, SMIN, UMAX, UMIN, SWP, CAS.
- [x] 8/16/32/64-bit operand widths.
- [x] Exhaustive 8-bit operand-pair validation.
- [x] GCC optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Memory bus regression validation.
- [x] EDK2 source registration.
- [ ] Decoder operand integration.
- [ ] Atomic memory transactions.
- [ ] CASP pair semantics.
- [ ] Exclusive reservation monitor.
- [ ] Acquire/release memory ordering.
- [ ] Concurrent SMP execution validation.
- [ ] EDK2 compilation validation.

LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.

## M3-0005B.1 — Scalar LSE execution descriptor

- [x] Scalar RMW and CAS encoding interpretation.
- [x] 160 scalar encoding combinations.
- [x] Exhaustive register combinations.
- [x] SP and zero-register distinctions.
- [x] Acquire/release metadata.
- [x] GCC optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Atomic value semantics regression.
- [ ] Architectural catalog cross-validation.
- [ ] Active T8122 profile integration.
- [ ] Public decoder operand integration.
- [ ] Atomic memory execution.

The descriptor does not independently authorize execution.
The existing architectural catalog remains authoritative.

LLVM live invocations: 0.


## M3-0005B.2A — Catalog-gated scalar LSE

- [x] Explicit guest profile required.
- [x] Architectural catalog validity required.
- [x] Scalar RMW and CAS group restrictions.
- [x] Invalid and unavailable encodings rejected by contract.
- [x] GCC compilation.
- [x] Atomic regression tests.
- [x] Firmware source registration.
- [ ] Linked catalog differential validation.
- [ ] Public decoder operand integration.
- [ ] Atomic memory execution.

LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.

## M3-0005B.2B — Linked catalog validation

- [x] Historical catalog encoding cross-check.
- [x] 160 unique scalar LSE forms.
- [x] 1280 catalog-gated encoding samples.
- [x] FEAT_LSE disabled-profile rejection.
- [x] Invalid instruction rejection.
- [x] GCC linked validation.
- [x] ASAN and UBSAN validation.
- [x] Makefile target.
- [ ] T8122-specific feature confirmation.
- [ ] Public decoder operand integration.
- [ ] Atomic memory transactions.

The validation profile is synthetic ARM64e,
not a hardware-confirmed T8122 feature profile.

LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.


## M3-0005B.3A — Scalar LSE register widths

- [x] Scalar LSE register width correction.
- [x] Preserve 64-bit address base.
- [x] GCC operand compilation.
- [x] Catalog regression.
- [x] Existing forwarding restrictions preserved.
- [ ] Public operand extraction validation.
- [ ] Register access roles.
- [ ] Atomic memory operand metadata.
- [ ] Selective public decoder activation.

LLVM live invocations: 0.

## M3-0005B.3BC — Scalar LSE operand metadata

- [x] Scalar LSE classification.
- [x] Atomic read-modify-write memory metadata.
- [x] Access widths and total bytes.
- [x] Acquire/release metadata.
- [x] SP and zero-register normalization.
- [x] CAS comparison register read/write annotation.
- [x] GCC compilation and host regression.
- [ ] Independent LSE operand validation.
- [ ] READ_WRITE dependency consumption by downstream IR.
- [ ] Selective public decoder activation.
- [ ] Atomic memory execution.

LLVM live invocations: 0.

## M3-0005B.3D — Scalar LSE operand validation

- [x] 160 scalar LSE forms.
- [x] 20000 complete operand extractions.
- [x] 760003 optimized GCC assertions.
- [x] 760003 ASAN/UBSAN assertions.

## M3-0005B.4R — Public scalar LSE decoder

- [x] Selective scalar LSE activation.
- [x] 20000 complete public decoder samples.
- [x] Nine explicit forwarded-instruction rejection samples.
- [x] Catalog and operand regressions.
- [x] Reusable operand validation target.
- [x] Previous empty-witness validation failure resolved.
- [ ] Independent CAS ordering specification review.
- [ ] T8122 hardware feature confirmation.
- [ ] Atomic MemoryBus transactions.
- [ ] IR dependency consumption.
- [ ] Architectural execution and concurrency.

Public decoding does not imply execution support.
LLVM live invocations: 0.
Universal LLVM expansion: DEFERRED.

## M3-0005C — Scalar atomic physical memory

- [x] Shared RAM access serialization.
- [x] Indivisible physical read-modify-write transactions.
- [x] Scalar LSE semantic integration.
- [x] Natural alignment validation.
- [x] Read/write permission validation.
- [x] Region boundary validation.
- [x] ROM and MMIO rejection.
- [x] Rejected transaction leaves memory unchanged.
- [x] Coherent backing validation.
- [x] Concurrent ADD and CAS tests.
- [x] Mixed ordinary and atomic memory access tests.
- [x] GCC optimized and ASAN/UBSAN validation.
- [x] Existing MemoryBus and LSE regressions.
- [ ] Virtual-address MMU integration.
- [ ] Architectural exception delivery.
- [ ] CASP and exclusive monitor.
- [ ] Guest memory ordering and barriers.
- [ ] ThreadSanitizer validation.
- [ ] IR and CPU execution integration.
- [ ] Firmware build validation.
- [ ] Lock contention optimization.

LLVM live invocations: 0.

## M3-0005D.1 — Physical CASP transactions

- [x] 64-bit pair compare-and-exchange.
- [x] 128-bit pair compare-and-exchange.
- [x] Shared RAM serialization.
- [x] Both elements compared before modification.
- [x] Failed comparisons preserve both elements.
- [x] Natural pair alignment.
- [x] Permission and region boundary validation.
- [x] ROM/MMIO rejection.
- [x] Eight-thread concurrent pair validation.
- [x] GCC optimized and ASAN/UBSAN validation.
- [x] Existing scalar atomic memory regressions.
- [ ] CASP architectural descriptor.
- [ ] Register-pair constraints and operand extraction.
- [ ] Catalog and public decoder activation.
- [ ] Guest acquire/release ordering.
- [ ] Virtual MMU execution.
- [ ] UIR lowering.

## UniversalIR architectural direction

- Evolve existing IR infrastructure into UniversalIR.
- Preserve architectural types and register dependencies.
- Represent atomic transactions as indivisible UIR operations.
- Preserve ordering, privilege and exception semantics.
- Introduce AARCH64-to-UIR semantic lowering.
- Use HOSTSpecGUEST to guide backend selection.
- Support native lowering, translation and emulation.
- Keep an interpreter as the reference execution backend.
- Introduce JIT/AOT and persistent cache after semantic validation.
- Prioritize macOS ARM64e and Apple M2/M3 requirements.
- Defer universal LLVM expansion until macOS functional closure.

LLVM live invocations: 0.

## M3-0005D.2R — CASP descriptor and exact inventory

- [x] Eight architectural CASP forms.
- [x] Exact canonical encoding and catalog mask matching.
- [x] 65536 valid register combinations.
- [x] 196608 invalid register combinations rejected.
- [x] Even register-pair constraints.
- [x] SP and ZR metadata.
- [x] Acquire/release metadata.
- [x] Scalar LSE separation.
- [x] GCC optimized validation.
- [x] ASAN/UBSAN validation.
- [x] Scalar decoder and catalog regressions.
- [x] Broad inventory-filter failure corrected.
- [ ] Runtime catalog-aware CASP validation.
- [ ] CASP operand extraction.
- [ ] Public decoder activation.
- [ ] UIR ATOMIC_CAS_PAIR lowering.
- [ ] Architectural memory ordering.

LLVM live invocations: 0.

## M3-0005D.3A — CASP catalog-aware descriptor

- [x] CASP runtime catalog bridge.
- [x] Exact comswappr architectural group.
- [x] Guest feature-profile validation.
- [x] 65536 valid CASP encodings accepted.
- [x] 196608 invalid register pairs rejected.
- [x] 65536 encodings rejected with FEAT_LSE disabled.
- [x] Architectural descriptor consistency.
- [x] GCC optimized and ASAN/UBSAN validation.
- [x] Scalar LSE catalog regression.
- [ ] CASP public operand extraction.
- [ ] Implicit register-pair dependencies.
- [ ] CASP public decoder activation.
- [ ] UIR ATOMIC_CAS_PAIR lowering.

LLVM live invocations: 0.

## M3-0005D.3A-FIX — Strict CASP test hygiene

- [x] Removed inherited unused test declarations.
- [x] GCC -Wall -Wextra -Werror validation.
- [x] CASP catalog regression preserved.
- [x] No architectural semantic changes.
- [x] No LLVM invocation.

## M3-0005D.3B.1 — CASP operand normalization

- [x] Exact CASP family recognition.
- [x] Explicit register normalization.
- [x] Implicit Rs2 and Rt2 representation.
- [x] Duplicate operand prevention.
- [x] Comparison register read/write dependencies.
- [x] SP/ZR differentiation.
- [x] Pair transaction metadata.
- [x] Strict scalar operand regression.
- [x] Strict CASP catalog regression.
- [ ] Dedicated exhaustive CASP operand validation.
- [ ] CASP public decoder activation.
- [ ] UIR ATOMIC_CAS_PAIR lowering.

LLVM live invocations: 0.

## M3-0005D.3B.2R — Exhaustive CASP operand validation

- [x] Existing validated header contracts reused.
- [x] Eight CASP architectural forms.
- [x] 65536 valid register combinations.
- [x] Complete operand extraction.
- [x] Explicit and implicit register dependencies.
- [x] Comparison register read/write semantics.
- [x] SP/ZR differentiation.
- [x] Atomic transaction metadata.
- [x] Acquire/release metadata.
- [x] Register overlap metadata.
- [x] GCC strict optimized validation.
- [x] ASAN/UBSAN validation.
- [ ] Public decoder activation.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.3C — CASP public decoder activation

- [x] Selective CASP decoder activation.
- [x] All eight CASP architectural forms.
- [x] 65536 valid public decoder extractions.
- [x] 196608 invalid register combinations rejected.
- [x] Unimplemented exclusive and ordered families protected.
- [x] Scalar LSE regression.
- [x] GCC strict validation.
- [ ] ExclusiveMonitor implementation.
- [ ] Guest memory ordering.
- [ ] Virtual MMU atomic execution.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.4AR — Exclusive reservation infrastructure

- [x] Global 64-bit RAM write generation.
- [x] Shared RAM lock protection.
- [x] Normal RAM write instrumentation.
- [x] Scalar LSE write instrumentation.
- [x] CASP write instrumentation.
- [x] Cross-bus alias invalidation.
- [x] ABA detection.
- [x] Previous GCC and ASAN/UBSAN validation preserved.
- [x] Recovered implementation GCC validation.
- [x] Memory subsystem regressions.
- [ ] Atomic load-and-reserve.
- [ ] Conditional store-and-clear.
- [ ] Per-CPU reservation state.
- [ ] Configurable reservation granules.
- [ ] Guest memory ordering.
- [ ] UniversalIR lowering.

Global generation is a conservative coherence baseline,
not an exact Apple M3 reservation-granule model.

LLVM live invocations: 0.

## M3-0005D.4B — Atomic load-and-reserve

- [x] Independent local reservation tokens.
- [x] Atomic RAM load and generation capture.
- [x] Scalar widths 8, 16, 32 and 64 bits.
- [x] Eight independent reservation slots validated.
- [x] Backing identity and alias detection.
- [x] Reservation clear primitive.
- [x] Alignment and access rejection.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] Exclusive generation regression.
- [ ] Conditional store-and-clear.
- [ ] Architectural CPU-state integration.
- [ ] Pair exclusive transactions.
- [ ] Guest acquire/release ordering.
- [ ] Public decoder activation.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.4C — Conditional store-and-clear

- [x] Atomic exclusive reservation validation.
- [x] Conditional RAM write under shared lock.
- [x] Scalar widths 8, 16, 32 and 64 bits.
- [x] Success and reservation-failure status.
- [x] Reservation consumption.
- [x] Address, width and backing identity validation.
- [x] Alias and ABA invalidation.
- [x] CASP interference validation.
- [x] Eight concurrent host workers.
- [x] 800000 successful exclusive stores per execution.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] Existing exclusive and memory regressions.
- [ ] Pair exclusive transactions.
- [ ] AppleCPUState integration.
- [ ] Guest acquire/release ordering.
- [ ] Configurable reservation granules.
- [ ] Architectural exception delivery.
- [ ] Public decoder activation.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.4D — Pair exclusive transactions

- [x] Atomic pair load-and-reserve.
- [x] Conditional pair store-and-clear.
- [x] 2x32-bit and 2x64-bit physical transactions.
- [x] Scalar/pair reservation identity separation.
- [x] Adjacent memory preservation.
- [x] Alias and ABA invalidation.
- [x] CASP interference validation.
- [x] Competing reservation validation.
- [x] Eight concurrent workers per width.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] Scalar exclusive regressions.
- [ ] AppleCPUState and SMP integration.
- [ ] Architectural CLREX.
- [ ] Guest memory ordering.
- [ ] Exclusive instruction decoder integration.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.4E.1R — Per-CPU exclusive state

- [x] Exclusive reservation embedded in AppleCPUState.
- [x] Explicit reservation initialization.
- [x] Reservation reset during CPU reinitialization.
- [x] Eight independent SMP reservation owners.
- [x] Scalar and pair exclusive interfaces.
- [x] CPU-local CLREX primitive.
- [x] CLREX isolation.
- [x] Competing CPU reservation validation.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] CPU, FastIPI, SMP and MemoryBus regressions.
- [ ] CPU lifecycle reservation policy.
- [ ] Exception and context-switch integration.
- [ ] Architectural CLREX decoding.
- [ ] Guest memory ordering.
- [ ] UniversalIR lowering.

The original D4E1 validation exposed 16 initialization
failures. Explicit reservation initialization resolves
the missing state initialization.

LLVM live invocations: 0.

## M3-0005D.4E.2 — CPU lifecycle reservation management

- [x] Reservation cleanup during CPU initialization.
- [x] Reservation cleanup during failed initialization.
- [x] Reservation cleanup during CPU start.
- [x] Reservation cleanup during CPU stop.
- [x] RUNNING and WAITING stop paths.
- [x] Rejected lifecycle transition preservation.
- [x] WAIT and WAKE reservation preservation.
- [x] Pending IRQ and timer reservation preservation.
- [x] CPU-local reservation isolation.
- [x] No RAM generation mutation during lifecycle operations.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] CPU, SMP, FastIPI and MemoryBus regressions.
- [ ] Concurrent lifecycle controller synchronization.
- [ ] Architectural exception entry and return integration.
- [ ] Exclusive instruction decoding.
- [ ] Guest memory ordering.
- [ ] UniversalIR lowering.

Lifecycle controller must serialize operations and quiesce
the target vCPU before stopping or reinitializing it.
STOPPED alone is not a concurrent cleanup barrier.

LLVM live invocations: 0.

## M3-0005D.4F.1 — Exclusive semantic decoder

- [x] Scalar exclusive load decoding.
- [x] Scalar exclusive store decoding.
- [x] Pair exclusive load decoding.
- [x] Pair exclusive store decoding.
- [x] CLREX immediate decoding.
- [x] Register width and identity metadata.
- [x] Acquire and release metadata.
- [x] Constrained overlap identification.
- [x] Exhaustive register combination testing.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] Atomic and lifecycle regressions.
- [x] Firmware source registration.
- [ ] Independent catalog reconciliation.
- [ ] Catalog-aware exclusive decoder.
- [ ] Public operand normalization.
- [ ] Public decoder activation.
- [ ] Architectural overlap resolution.
- [ ] Guest memory ordering.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.4F.2BR — Exclusive catalog integration

- [x] Independent reconciliation of 25 catalog forms.
- [x] All 4595728 catalog encodings reconciled.
- [x] Catalog-aware exclusive semantic decoder.
- [x] Correct guest profile initialization API.
- [x] Guest profile validation.
- [x] Scalar and pair group validation.
- [x] CLREX barriers group validation.
- [x] Canonical form validation.
- [x] Register matrix validation.
- [x] Invalid encoding rejection.
- [x] GCC strict and ASAN/UBSAN validation.
- [x] Scalar LSE and CASP catalog regressions.
- [x] Firmware source registration.
- [ ] Public operand normalization.
- [ ] Public decoder activation.
- [ ] Architectural overlap resolution.
- [ ] MMU and exception integration.
- [ ] Guest memory ordering.
- [ ] UniversalIR lowering.

The original D4F2B attempt failed due to an incorrect
test-side guest profile initialization function name.

The synthetic all-features ARM64e profile is a
catalog validation fixture, not physical M3 evidence.

LLVM live invocations: 0.

## M3-0005D.4F.3A — Exclusive operand normalization

- [x] Baseline scalar and pair exclusive recognition.
- [x] Explicit base and data register normalization.
- [x] W32 exclusive store status register.
- [x] SP and zero register differentiation.
- [x] Exclusive access width and element metadata.
- [x] Acquire and release metadata.
- [x] Static register overlap tracking.
- [x] GCC strict compilation.
- [x] Existing scalar LSE and CASP operand regressions.
- [ ] Dedicated exclusive operand matrix validation.
- [ ] Exclusive memory kind reconciliation.
- [ ] CLREX operand validation.
- [ ] Public decoder activation.
- [ ] Architectural overlap resolution.
- [ ] UniversalIR lowering.

This stage does not claim complete exclusive operand
coverage or architectural execution.

LLVM live invocations: 0.

## M3-0005D.4F.3B — Exclusive operand validation

- [x] All 24 baseline exclusive memory forms exercised.
- [x] Scalar register matrix.
- [x] Systematic pair register matrix.
- [x] All 16 CLREX immediate values.
- [x] Explicit operand roles and register widths.
- [x] Exclusive store status register.
- [x] SP and zero register differentiation.
- [x] Memory width and transaction size.
- [x] Acquire and release metadata.
- [x] Complete operand extraction validation.
- [x] GCC strict and ASAN/UBSAN validation.
- [ ] Exclusive memory kind reconciliation.
- [ ] Architectural overlap resolution.
- [ ] Public decoder activation.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.4F.3CR — Exclusive metadata closure

- [x] Dedicated AARCH64_MEMORY_KIND_EXCLUSIVE.
- [x] Existing memory kind identifiers preserved.
- [x] Static overlap aligned with semantic descriptor.
- [x] All 24 exclusive memory forms validated.
- [x] All 16 CLREX immediates validated.
- [x] GCC strict validation.
- [x] ASAN and UBSAN validation.
- [x] Scalar LSE and CASP operand regressions.
- [ ] Public decoder activation.
- [ ] Architectural constrained-overlap execution policy.
- [ ] MMU and exception integration.
- [ ] Guest memory ordering.
- [ ] UniversalIR lowering.

The original D4F3C attempt was rolled back because
the exclusive memory kind did not exist.

LLVM live invocations: 0.

## M3-0005D.4GR — Exclusive public decoder activation

- [x] All 24 baseline exclusive memory forms activated.
- [x] 405504 public decoder samples validated.
- [x] Forwarding regression validation.
- [x] CLREX public status measured.
- [x] Scalar LSE and CASP operand regressions.
- [x] Deduplicated M3 candidate witness coverage report.
- [ ] Physical M3 applicability confirmation.
- [ ] Architectural execution and UniversalIR lowering.

D4G was rolled back after a probe response parsing failure.
D4GR standardizes probe identifiers and response handling.

LLVM live invocations: 0.

## M3-0005D.5A.1 — Baseline ordered memory normalization

- [x] Eight baseline LDAR/STLR forms recognized.
- [x] Dedicated ordered memory kind.
- [x] Existing memory kind identifiers preserved.
- [x] Explicit base and data register normalization.
- [x] Acquire/release metadata.
- [x] SP/ZR differentiation.
- [x] All 8192 baseline register encodings checked by mask.
- [x] All 8192 corresponding LOR encodings excluded.
- [x] GCC strict compilation.
- [x] Scalar LSE, CASP and Exclusive operand regressions.
- [ ] Dedicated ordered operand validation.
- [ ] Public decoder activation.
- [ ] Guest memory ordering execution.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.5A.2 — Baseline ordered public decoder

- [x] Eight LDAR/STLR forms validated.
- [x] All 8192 register combinations.
- [x] Register roles, widths and SP/ZR semantics.
- [x] Ordered memory metadata.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Public decoder activation.
- [x] All 8192 public decoder samples complete.
- [x] LOR and LRCPC forwarding preserved.
- [x] Previous public atomic/exclusive regressions.
- [x] Persistent apple-ordered-operands-test target.
- [ ] FEAT_LOR.
- [ ] FEAT_LRCPC.
- [ ] FEAT_LRCPC2.
- [ ] Architectural memory ordering execution.
- [ ] UniversalIR lowering.

Priority decoder coverage: 200/225 forms (88.8889%).
LLVM live invocations: 0.

## M3-0005D.5B — Limited Ordering Regions decoder

- [x] Eight LDLAR/STLLR forms.
- [x] Existing ordered register normalization reused.
- [x] Distinct LIMITED_ORDERED memory kind.
- [x] All 8192 operand combinations.
- [x] All 8192 feature-disabled rejections.
- [x] GCC strict validation.
- [x] ASAN and UBSAN validation.
- [x] Public decoder activation.
- [x] Baseline ordered public regressions.
- [x] Scalar LSE, CASP and Exclusive regressions.
- [x] Persistent apple-lor-operands-test target.
- [ ] Physical M3 FEAT_LOR confirmation.
- [ ] Limited Ordering Regions execution semantics.
- [ ] LRCPC and LRCPC2.
- [ ] UniversalIR lowering.

Priority decoder coverage: 208/225 (92.4444%).
LLVM live invocations: 0.

## M3-0005D.6A — RCpc acquire load decoder

- [x] Four LDAPR forms.
- [x] Dedicated RCPC_ORDERED memory kind.
- [x] Existing ordered normalization reused.
- [x] Explicit load-only direction.
- [x] All 4096 register combinations.
- [x] All 4096 feature-disabled rejections.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Public decoder activation.
- [x] All 13 LRCPC2 forms remain forwarded.
- [x] 16384 previous ordered public regressions.
- [x] Previous atomic and exclusive operand regressions.
- [x] Persistent apple-lrcpc-operands-test target.
- [ ] LRCPC2 signed/unscaled memory forms.
- [ ] RCpc execution ordering.
- [ ] Physical M3 applicability confirmation.
- [ ] UniversalIR lowering.

Priority decoder coverage: 212/225 (94.2222%).
LLVM live invocations: 0.

## M3-0005D.6B.1 — RCpc2 unscaled memory normalization

- [x] Thirteen exact catalog forms.
- [x] Existing ordered normalization reused.
- [x] Explicit load/store direction.
- [x] Correct signed-load destination widths.
- [x] Signed nine-bit unscaled immediate normalization.
- [x] Signed and unsigned load metadata.
- [x] RCpc acquire and release-store distinction.
- [x] 6815744 independent encoding combinations.
- [x] GCC strict compilation.
- [x] Previous ordered, atomic and exclusive regressions.
- [ ] Dedicated RCpc2 operand validation.
- [ ] Feature-disabled validation.
- [ ] ASAN and UBSAN validation.
- [ ] Public decoder activation.
- [ ] Architectural memory ordering execution.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.6B.2 — Priority memory decoder closure

- [x] Thirteen RCpc2 scalar forms.
- [x] 346112 dedicated operand samples.
- [x] All signed immediate values represented.
- [x] All base and data registers represented.
- [x] FEAT_LRCPC2 disabled rejection.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Public decoder activation.
- [x] 212992 public decoder samples.
- [x] Previous ordered, atomic and exclusive regressions.
- [x] Priority decoder coverage: 225/225 forms.
- [ ] Architectural memory ordering execution.
- [ ] Physical M3 feature confirmation.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7A — Memory ordering semantic contract

- [x] Host-independent ordering classification.
- [x] Seven memory ordering classes.
- [x] Five active memory access classes.
- [x] RCsc and RCpc distinction.
- [x] Limited acquire and release distinction.
- [x] Atomic and exclusive access distinction.
- [x] Scalar and pair access metadata.
- [x] Sign and zero extension preservation.
- [x] GCC strict and sanitizer validation.
- [ ] Integration with actual decoded instructions.
- [ ] DMB, DSB and ISB semantic contract.
- [ ] Memory ordering execution.
- [ ] Architectural litmus tests.
- [ ] UniversalIR lowering.

Priority memory decoder coverage: 225/225.
LLVM live invocations: 0.

## M3-0005D.7B — Decoded memory ordering integration

- [x] Catalog to operand extraction to ordering contract.
- [x] Twenty-four representative instruction variants.
- [x] 792 decoded samples.
- [x] Seven ordering classes represented.
- [x] Five memory access classes represented.
- [x] Scalar and pair access metadata.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Persistent integration test.
- [ ] Barrier semantic contract.
- [ ] Architectural ordering execution.
- [ ] Concurrent litmus tests.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7C.1 — Memory barrier semantic foundation

- [x] DMB, DSB and ISB recognition.
- [x] Four shareability domains.
- [x] Load, store and all-access classes.
- [x] Ordering and completion distinction.
- [x] Instruction-stream synchronization distinction.
- [x] Complete baseline immediate-option matrix.
- [x] Twenty-five supported operation/option combinations.
- [x] Reserved and extension-specific options deferred.
- [x] GCC strict and sanitizer validation.
- [x] Previous ordering regressions.
- [ ] Catalog and operand integration.
- [ ] Reserved-option architectural behavior.
- [ ] Extension-specific barrier variants.
- [ ] Architectural barrier execution.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7C.2 — Barrier decoder integration

- [x] Catalog and operand extraction integration.
- [x] DMB, DSB and ISB semantic integration.
- [x] Complete baseline immediate matrix.
- [x] Twenty-five supported public decoder combinations.
- [x] Twenty-three deferred combinations inventoried.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Previous semantic regressions.
- [ ] Deferred architectural behavior reconciliation.
- [ ] Extension-specific barrier execution.
- [ ] Host memory ordering execution.
- [ ] Concurrent litmus tests.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.1 — Host memory ordering primitives

- [x] Four host fence classes.
- [x] Seven guest ordering classes mapped.
- [x] Conservative before/after execution plans.
- [x] GCC atomic fence primitives.
- [x] DMB host-memory fence component.
- [x] Explicit DSB and ISB deferral.
- [x] 70000 ordering plan samples.
- [x] 12000 DMB host fence samples.
- [x] 13000 DSB and ISB deferral samples.
- [x] GCC strict and sanitizer validation.
- [x] Freestanding host object without undefined symbols.
- [x] Previous semantic regressions.
- [ ] MemoryBus execution integration.
- [ ] Guest memory-model litmus validation.
- [ ] MMIO and device ordering.
- [ ] DSB completion.
- [ ] ISB instruction synchronization.
- [ ] Optimized HOSTSpecGUEST lowering.
- [ ] UniversalIR lowering.
- [ ] EFI build validation.

LLVM live invocations: 0.

## M3-0005D.7D.2 — Ordered physical memory access

- [x] Ordered MemoryBus read wrapper.
- [x] Ordered MemoryBus write wrapper.
- [x] Four read ordering classes.
- [x] Three write ordering classes.
- [x] Four scalar access widths.
- [x] Conservative before/after fences.
- [x] Invalid ordering rejection.
- [x] MemoryBus fault propagation.
- [x] Failed write generation preservation.
- [x] 480000 ordered memory samples.
- [x] GCC strict and sanitizer validation.
- [x] MemoryBus and atomic regressions.
- [ ] Dedicated MMIO exclusion tests.
- [ ] Ordered atomic and exclusive wrappers.
- [ ] Virtual address and MMU integration.
- [ ] Architectural exception delivery.
- [ ] Device ordering and completion.
- [ ] Concurrent memory-model validation.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.3AR — Ordered scalar atomic and CASP

- [x] Explicit atomic operation inventory.
- [x] No dependency on an enum count sentinel.
- [x] Ordered scalar atomic execution.
- [x] Ordered CASP execution.
- [x] Four atomic ordering classes.
- [x] 180224 scalar samples per validation.
- [x] 16384 CASP samples per validation.
- [x] Successful and unsuccessful comparisons.
- [x] Conservative acquire and release fences.
- [x] Write generation consistency.
- [x] Invalid ordering rejection.
- [x] Alignment and mapping error propagation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Targeted regressions.
- [ ] Ordered exclusive execution.
- [ ] Concurrent ordering litmus tests.
- [ ] MMU and exception integration.
- [ ] HOSTSpecGUEST optimized lowering.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.3B — Ordered exclusive execution

- [x] Ordered scalar exclusive loads and stores.
- [x] Ordered pair exclusive loads and stores.
- [x] Relaxed and acquire exclusive loads.
- [x] Relaxed and release exclusive stores.
- [x] Existing reservation monitor reused.
- [x] 65536 scalar samples per validation.
- [x] 32768 pair samples per validation.
- [x] 98304 deterministic reservation conflicts.
- [x] Ordered write interference and ABA detection.
- [x] Invalid ordering rejection.
- [x] Invalid ordering preserves existing reservation.
- [x] Alignment and mapping error propagation.
- [x] Write generation consistency.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Targeted regressions.
- [ ] Ordered per-CPU execution integration.
- [ ] Concurrent ordering litmus tests.
- [ ] MMU and architectural exception integration.
- [ ] Optimized HOSTSpecGUEST lowering.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.3C — Per-CPU ordered exclusive execution

- [x] Ordered scalar load and store CPU wrappers.
- [x] Ordered pair load and store CPU wrappers.
- [x] Existing per-CPU reservation state reused.
- [x] Eight synthetic guest CPU states.
- [x] 10000 successful scalar transactions.
- [x] 10000 successful pair transactions.
- [x] 140000 deterministic reservation conflicts.
- [x] 10000 CLREX isolation rounds.
- [x] Invalid CPU state rejection.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] CPU lifecycle and ordering regressions.
- [ ] Concurrent ordered execution litmus tests.
- [ ] Architectural instruction dispatch.
- [ ] MMU and exception integration.
- [ ] DMB device ordering.
- [ ] DSB completion.
- [ ] ISB instruction synchronization.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.4A — DMB execution contract

- [x] Twelve standard DMB variants.
- [x] Four architectural domains.
- [x] Three access classes.
- [x] Canonical descriptor validation.
- [x] Existing host fence reused.
- [x] Explicit RAM-only execution mode.
- [x] Device-aware execution contract.
- [x] Device callback domain and access preservation.
- [x] Missing device implementation returns deferred.
- [x] Callback status propagation.
- [x] Invalid descriptors produce no device callbacks.
- [x] DSB and ISB remain isolated.
- [x] 120000 DMB samples per validation.
- [x] 360000 synthetic device callbacks per validation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Barrier regressions.
- [ ] Real device transaction ordering integration.
- [ ] DSB completion infrastructure.
- [ ] ISB instruction synchronization.
- [ ] Concurrent memory ordering litmus tests.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.4B — MemoryBus device ordering

- [x] Architecture-neutral device ordering interface.
- [x] Optional per-region MMIO ordering callback.
- [x] Four architectural ordering domains.
- [x] Three access classes.
- [x] Conservative domain broadcast.
- [x] MMIO permission filtering.
- [x] Missing callback preflight.
- [x] Explicit deferred status.
- [x] Apple DMB to MemoryBus adapter.
- [x] 120000 ordering samples per validation.
- [x] 280000 matrix callbacks per validation.
- [x] Callback RAM reentry without RAM lock deadlock.
- [x] Ordinary MMIO regression.
- [x] RAM write generation preservation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Targeted regressions.
- [ ] Real Apple device ordering implementations.
- [ ] Device synchronization and DMA integration.
- [ ] DSB completion infrastructure.
- [ ] ISB instruction synchronization.
- [ ] Concurrent memory ordering litmus tests.
- [ ] UniversalIR lowering.

LLVM live invocations: 0.

## M3-0005D.7D.4C — AppleAIC device ordering

- [x] Bridge-local controller serialization.
- [x] Serialized bridge MMIO reads and writes.
- [x] Serialized bridge hardware IRQ updates.
- [x] Serialized bridge IRQ synchronization.
- [x] AIC device ordering callback.
- [x] Conservative full host fence.
- [x] Twelve DMB variants.
- [x] 4096 IRQ routes.
- [x] 49152 ordering samples per validation.
- [x] Pending IRQ preservation.
- [x] AIC architectural state preservation.
- [x] RAM write generation preservation.
- [x] Lock release on tested error paths.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [ ] Concurrent AIC bridge stress validation.
- [ ] Global SMP controller synchronization.
- [ ] DSB completion.
- [ ] ISB synchronization.
- [ ] UniversalIR lowering.

Contract:
One bridge per AIC controller.
Attachment requires a quiescent controller.
Direct AIC access requires external serialization.
DMB ordering is not DSB completion.

LLVM live invocations: 0.

## M3-0005D.7D.4D — Concurrent AIC bridge validation

- [x] Eight concurrent host workers.
- [x] Shared AIC bitmap contention.
- [x] Concurrent hardware IRQ updates.
- [x] Concurrent software IRQ updates.
- [x] Concurrent MMIO mask operations.
- [x] Independent IRQ configuration registers.
- [x] Twelve DMB variants under contention.
- [x] 800000 transaction sequences per validation.
- [x] 800000 successful DMB calls per validation.
- [x] Final controller state verification.
- [x] IRQ visibility verification.
- [x] RAM write generation preservation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Integrated MemoryBus regression.
- [ ] ThreadSanitizer validation.
- [ ] Independent concurrent SMP lifecycle validation.
- [ ] DSB completion.
- [ ] ISB synchronization.
- [ ] UniversalIR lowering.

Production controller implementation unchanged.
LLVM live invocations: 0.

## M3-0005D.7D.5A — DSB completion contract

- [x] Twelve conventional DSB variants.
- [x] Four architectural domains.
- [x] Three access classes.
- [x] Canonical descriptor validation.
- [x] Explicit completion callback.
- [x] Conservative host fences.
- [x] Missing completion support returns deferred.
- [x] Outstanding operations return deferred.
- [x] Partial completion returns deferred.
- [x] Completed operations permit successful execution.
- [x] Repeated completion requests.
- [x] Backend fault propagation.
- [x] DMB and ISB isolation.
- [x] 120000 execution samples per validation.
- [x] 600000 synthetic completion callbacks.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Targeted barrier regressions.
- [ ] MemoryBus completion integration.
- [ ] AppleAIC completion integration.
- [ ] Asynchronous MMIO and DMA completion.
- [ ] Guest execution suspension and retry.
- [ ] ISB synchronization.
- [ ] UniversalIR lowering.

A successful host fence alone is insufficient to establish
guest DSB completion.

LLVM live invocations: 0.

## M3-0005D.7D.5B — MemoryBus completion

- [x] Independent device completion callback.
- [x] Conservative domain broadcast.
- [x] Read/write permission filtering.
- [x] Synchronous backing-store synchronization.
- [x] Missing completion support preflight.
- [x] Deferred and partial completion.
- [x] Repeated completion requests.
- [x] Backend fault propagation.
- [x] Deferred devices do not hide later faults.
- [x] Completion callbacks outside RAM lock.
- [x] DMB ordering independent from DSB completion.
- [x] RAM-only and ROM completion.
- [x] 120000 execution samples per validation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Targeted MemoryBus regressions.
- [ ] AppleAIC completion callback.
- [ ] Asynchronous device transaction tracking.
- [ ] DMA completion integration.
- [ ] Guest execution suspension and retry.
- [ ] ISB synchronization.
- [ ] UniversalIR lowering.

Completion callbacks include device ordering.
Unregistered DMA and direct backing accesses are not covered.
LLVM live invocations: 0.

## M3-0005D.7D.5C — AppleAIC completion

- [x] AIC completion callback registration.
- [x] Reuse existing controller serialization.
- [x] Synchronous bridge completion contract.
- [x] Twelve conventional DSB variants.
- [x] All 4096 IRQ routes.
- [x] 49152 DSB completion samples per validation.
- [x] 49152 repeated DSB completions.
- [x] Architectural AIC state preservation.
- [x] Pending IRQ preservation.
- [x] SMP IRQ level preservation.
- [x] SMP running phase preservation.
- [x] RAM write generation preservation.
- [x] Invalid callback contract rejection.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] DMB and DSB MemoryBus regressions.
- [x] Existing concurrent AIC regression.
- [ ] Concurrent DSB-specific validation.
- [ ] External asynchronous device completion.
- [ ] DMA completion integration.
- [ ] Guest suspension and retry.
- [ ] ISB synchronization.

AIC completion covers synchronous bridge-mediated operations.
External DMA and direct unsynchronized controller access
remain outside this contract.

LLVM live invocations: 0.

## M3-0005D.7D.6A — ISB execution contract

- [x] Canonical ISB descriptor validation.
- [x] Independent instruction synchronization callback.
- [x] Architectural context synchronization contract.
- [x] Execution block termination contract.
- [x] Deferred execution status.
- [x] Callback fault propagation.
- [x] Repeated synchronization safety.
- [x] DMB and DSB isolation.
- [x] 100000 synthetic context transitions.
- [x] 600000 synchronization callbacks per validation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [x] Targeted barrier regressions.
- [x] AIC DSB log formatting correction.
- [ ] CPU architectural context integration.
- [ ] Actual guest execution suspension.
- [ ] UniversalIR block termination.
- [ ] JIT/AOT synchronization integration.

ISB requires instruction-context synchronization.
A host memory fence alone is insufficient.

Synthetic callbacks validate the contract, not actual
translated instruction execution.

LLVM live invocations: 0.

## M3-0005D.7E — Concurrent memory message passing

- [x] Eight concurrent host workers.
- [x] Four independent producer-consumer pairs.
- [x] RCsc acquire/release.
- [x] RCpc acquire/release.
- [x] Conservative limited ordering.
- [x] DMB SY message passing.
- [x] DSB SY message passing.
- [x] Payload and complement validation.
- [x] Publication and consumption validation.
- [x] Two million messages per validation.
- [x] Four million worker iterations per validation.
- [x] GCC strict optimized validation.
- [x] ASAN and UBSAN validation.
- [ ] Concurrent AIC-specific DSB validation.
- [ ] Exact ARM weak-memory litmus coverage.
- [ ] CPU architectural ISB integration.
- [ ] UniversalIR execution integration.

Reference execution uses conservative host ordering.
Passing message-passing tests does not establish exact
ARM weak-memory equivalence.

LLVM live invocations: 0.


## Mandatory Apple Native Boot Graphics

Native Apple boot graphics are a mandatory macOS boot
acceptance criterion.

See [APPLE-BOOT-GRAPHICS.md](APPLE-BOOT-GRAPHICS.md).

- Original Apple firmware assets and rendering logic.
- Original boot progress and display transitions.
- Apple display interfaces and framebuffer continuity.
- No synthetic logo or artificial progress indication.
- No macOS software binary modification.

Firmware resource discovery and extraction alone do not
constitute successful native graphics execution.

Final macOS boot closure requires native graphics validation.
