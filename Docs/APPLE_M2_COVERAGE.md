<!-- ARMITO-CONSOLIDATION-BEGIN -->

## Historical Apple M2 baseline

The Apple M2 coverage baseline remains preserved.

Apple M3/T8122 is now the immediate development target.
M2 evidence remains useful for shared architectural behavior,
regression testing and future compatibility.

M2 coverage must not be automatically promoted to M3 semantic
execution coverage.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Fase 3.5.V — Apple M2 Architectural Coverage Verification

Verification-only phase. No runtime decoder semantics are modified; no new
instruction families are added; Phase 3.5.3 and Phase 3.6 are not started; no
commit/push. All numbers below are recomputed from repository artifacts by
`Tests/Decoder/AARCH64/Validation/apple_m2_coverage_validation.py` and checked
by `apple_m2_coverage_check.py` (`make apple-m2-coverage-test`). Nothing is
hardcoded; no coverage percentage is fixed in source.

## Target & evidence

- Target SoC **Apple T8112 (M2)**: Avalanche (performance) + Blizzard
  (efficiency); cores evaluated independently where evidence differs.
- **AArch64**; **Apple ARM64e ABI** (`AARCH64_CATALOG_ABI_APPLE_ARM64E`;
  pointer-auth keys IA/IB/DA/DB; `AARCH64PointerAuthSelectAppleABIKey`).
- ARM64e is **not** counted as an independent instruction architecture.
- Evidence (no physical M2 attached; **no hardware measurements**):
  Arm A-profile AARCHMRS pinned catalog; **LLVM MC 21.1.8 `-mcpu=apple-m2`**
  (also 18.1.3/18.1.8 qualified); existing Armito regression baselines
  (3.4/3.5.1/3.5.2); repository research. Asahi/Linux/XNU sources not
  re-derived here. **LLVM assembler acceptance is not proof physical M2
  executes an instruction.** Confidence + evidence type per form in
  `apple_m2_evidence.json` / inventory.
- Distinction kept: architectural instruction support vs OS feature exposure
  vs privilege-dependent availability vs ABI behavior vs Apple-proprietary
  extension vs microarchitecture vs implementation-defined. Non-CPU
  (GPU/ANE/AMX/SoC/firmware) excluded from denominator.
- Proprietary inventory separate; **no proprietary instruction encodings
  fabricated**; proprietary CPU instructions = **UNKNOWN**.

## Catalog baseline (re-derived)

| metric | value |
|---|---|
| instruction forms | **4296** |
| operation IDs (referenced) | **2095** |
| operation definitions | 2262 |
| operation-alias definitions | 167 |
| encoding patterns | **3099** |
| aliases | **288** (counted separately; not independent ops) |
| conditions | 599 |
| feature identifiers | 99 |
| known encoding overlaps | **177** |
| unresolved lookup ties | **0** |
| instruction sets | 1 |

Phase 3.5.2 baseline re-checked (not assumed): **103 COMPLETE / 0 MISSING /
0 PARTIAL / 9 DEFERRED / 4 NOT_APPLICABLE** (116 total).

## Applicability (Apple M2), independent of Armito decoding

`SUPPORTED_CONFIRMED`=0 (no hardware); **`SUPPORTED_INFERRED`=1435**;
`UNSUPPORTED_CONFIRMED`=0; `UNSUPPORTED_INFERRED`=2373; **`UNKNOWN`=487**;
`NOT_APPLICABLE`=1. Unsupported is **inferred**, not hardware-proven; not
flagged merely because Armito cannot decode. Unsupported-inferred =
`-mcpu=apple-m2` rejects a canonical condition-synthesized seed while a
`+all` reference accepts it; UNKNOWN = invalid under both / insufficient
evidence. SVE/SME (and most non-base extensions) land unsupported-inferred
for M2 via LLVM apple-m2, not proven-on-silicon.

## Decoder coverage (Armito, condition-aware witness + `aarch64securityprobe`)

**COMPLETE=626, PARTIAL=4, RECOGNIZED_ONLY=0, MISSING=0, UNVERIFIED=3665,
DEFERRED=0, NOT_APPLICABLE=1** (total 4296).

`COMPLETE` requires exact form, operation, registers+widths, immediates,
signedness, shift/extend, conditions, addressing, memory width, implicit
operands, feature requirements, alias, security/system metadata,
`AARCH64_OPERAND_EXTRACTION_COMPLETE`, `match.form->id`, `operands.form`.
**No execution semantics required**; execution-semantic coverage is a separate
metric, **not measured** here. `UNVERIFIED` = candidates synthesized but
rejected / no condition-synthesizable witness; **not** proof of M2
unsupported. Decoding ≠ M2 support; recognition ≠ complete decoding.

## Apple M2 coverage metrics (denominators explicit)

No hardware confirmation → **confirmed denominator = 0; confirmed pct = n/a**
(JSON `null`); **not** 0% of M2. Conservative interval **[0%, 27.108%]**.

### Confirmed (SUPPORTED_CONFIRMED)
n/a (denominator 0).

### Inferred (SUPPORTED_CONFIRMED + SUPPORTED_INFERRED; denominator 1435)

| metric | value |
|---|---|
| **inferred recognition coverage** | **27.3868%** (393 / 1435) |
| **inferred complete decoding coverage** | **27.108%** (389 / 1435) |
| complete forms | 389 |
| **inferred operation coverage** | **18.9684%** (114 / 601 ops fully COMPLETE) |

(See `apple_m2_coverage.json`; `apple_m2_coverage_check.py` recomputes and
asserts these.)

## Coverage by family (decoder_module; total / COMPLETE / supported-inferred)

| family | total | COMPLETE | supported-inferred |
|---|---|---|---|
| control_system | 129 | 58 | 84 |
| data_processing | 195 | 37 | 151 |
| load_store_atomic | 996 | 531 | 542 |
| simd_fp_crypto | 839 | 0 | 658 |
| vector_sve (SVE) | 1303 | 0 | 0 |
| matrix_sme (SME) | 833 | 0 | 0 |
| reserved_or_unallocated | 1 | 0 | 0 |

Detailed per-group table in `apple_m2_architectural_inventory.csv`.
**Largest remaining gaps**: **SME (833)** + **SVE/SVE2 (1303)** not COMPLETE;
**FP/SIMD** partially complete; **MTE/GCS** separate; **SVE/SME not
M2-applicable** but still in full catalog denominator; `memop*`/`comswap*`
privileged; PAuth/BTI/LSE/PMULL/etc partially complete. Pointer-auth + BTI +
arm64e + LSE + LRCPC + DotProd + FP16 + FCMA + JSCVT + CRC32 + AES + SHA
forms in `branch_reg`, `dp_1src`, `hints`, `ldst_pac`, `ldsttags`, `ldstord`
are COMPLETE.

## Pre-existing `make test` failures (do not silently ignore)

Phase 3.5.2 flagged `aarch64operandstest`, `memory_operand_validation`,
`integer_immediate_rejection_audit`. In 3.5.V:

- **`aarch64operandstest`** (`operand-extraction-test`): pre-existing
  `PAC=0`, `catalog=0`, `unreached=8`; reproducible without 3.5.V changes.
  It does **not** feed 3.5.V measurement; 3.5.V uses `aarch64securityprobe`.
  **Does not invalidate** 3.5.V COMPLETE forms; such forms are not marked
  COMPLETE on its evidence. Coverage-framework result unaffected. `make test`
  still reports `operand-extraction-test` nonzero; not silently passed.
- **`memory_operand_validation`**: pre-existing `integer_register_baseline.csv`
  drift; does not invalidate `aarch64securityprobe` COMPLETE for memory forms;
  memory forms rely on `aarch64securityprobe`.
- **`integer_immediate_rejection_audit`**: pre-existing `byte-for-byte corpus
  mismatch`; does not invalidate `aarch64securityprobe` operand COMPLETE;
  immediate-correctness beyond a witness is out of scope. Forms not marked
  COMPLETE on its evidence.
- Pending Phase 3.4.R E–I preserved, scope not expanded.

## Apple-specific / proprietary

Separate `apple_m2_proprietary_inventory.csv`. Apple ARM64e ABI + Apple
pointer-auth key selection are Apple-specific but **not** extra instructions.
Documented proprietary CPU-accessible instructions: **UNKNOWN**. Not counted
in CPU denominator.

## Methodology & reproducibility

Condition-aware witness synthesis (`sample_words` + `condition_requirements`
+ `apply_requirements`; fixed mask + per-form guard AST; `op`/`A`/`M`/`Z`/
`Rm==11111`/`Rn==11111`; no mnemonic hardcoding). Batched `aarch64securityprobe`
+ LLVM MC. Stable ordering; explicit schemas; no timestamps in hashed
artifacts; SHA-256 of catalog + each artifact; `apple-m2-coverage-test`.

## Artifacts (SHA-256 in `apple_m2_evidence` / gate output)

- `apple_m2_architectural_inventory.csv`
- `apple_m2_operation_coverage.csv`
- `apple_m2_feature_matrix.csv`
- `apple_m2_proprietary_inventory.csv`
- `apple_m2_coverage.json`
- `apple_m2_evidence.json`
- generator `Tests/Decoder/AARCH64/Validation/apple_m2_coverage_validation.py`
- gate `apple_m2_coverage_check.py`; `make apple-m2-coverage-test`

## What prevents a defensible 100% Apple M2 claim

No physical M2 hardware measurement; LLVM `-mcpu=apple-m2` is inference not
silicon proof; no authoritative proprietary instruction list; OS/privilege/
feature exposure not measured; `UNKNOWN`=487 + `UNSUPPORTED_INFERRED`=2373
applicability; Armito `UNVERIFIED`=3665 decoding; SVE/SME not M2-applicable
yet counted in full catalog denominator; execution semantics out of scope;
pre-existing `make test` failures above; total proprietary denominator
unknowable. **Total Apple M2 instruction coverage is conditional, not 100%;
confirmed=0 (no hardware); inferred ≤27.108% complete-decoding.**
