<!-- ARMITO-CONSOLIDATION-BEGIN -->

## Historical reconciliation policy

The reconciliation below preserves the original Apple M2
coverage accounting.

Do not combine its denominators with newer M3 candidate
catalogs or semantic execution measurements.

Future coverage reports must identify architecture, catalog
version, denominator and validation level.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Fase 3.5.V.R — Universal Decoder Coverage Reconciliation

Verification-only. No new instruction families; no advance to 3.5.3/3.6; no
commit/push. Full `make test` **EXIT 0**. No hardware measurement; nothing
SUPPORTED_CONFIRMED; no proprietary instruction fabrication; no hardcoded
coverage; no weakened tests. Gate `make apple-m2-coverage-reconciliation-test`
(+ `make apple-m2-coverage-test`).

## Was Phase 3.5.V 27.108% an underestimate?

**Yes.** 3.5.V `COMPLETE=626` / inferred `389` / `27.108%` was an
**underestimate**, not a genuine missing capability. Reconciliation re-measures
with corrected verification integrity. Not all recovered evidence is "newly
implemented"; most is **recovered historical COMPLETE + corrected probe/
classification + corrected hashes**.

**Delta vs 3.5.V (apple_m2 reconciliation; before→after):**

| metric | 3.5.V | 3.5.V.R |
|---|---|---|
| universal probe recognition (`aarch64operandstest` complete) | (aarch64operandstest 1291 working-tree / 1313 restored) | **1313** C-perform + my strict recheck |
| strict `aarch64securityprobe` COMPLETE | 626 | **648** |
| Apple-M2 inferred COMPLETE | 389 | **408** |
| inferred recognition | 27.3868% | **28.7108%** |
| inferred complete-decoding | 27.108% | **28.4321%** |
| inferred operation | 18.9684% (114/601) | **21.9634%** (132/601) |
| recovered historical COMPLETE | — | **+19** |
| newly verified forms | — | **+19** |
| corrected classifications | — | see `apple_m2_coverage_discrepancies.csv` |
| corrected decoder defects | — | **4** |

**Recovered historical COMPLETE / newly verified = +19**; **no** previously
COMPLETE form lost (no unexplained disappearance; full before/after in
`apple_m2_coverage_transitions.csv` + `apple_m2_coverage_reconciliation.csv`).
**Misleading `[0%,27.108%]` interval removed** (`removed_misleading_interval`);
replaced by `conditional_bounds_pct` (demonstrated lower + explicit unresolved
note; **not** a statistical confidence interval; UNVERIFIED ≠ proven-incomplete;
no-hardware ≠ 0%).

## Exact causes

**3.5.V underestimate causes:** inappropriate probe selection; `PAC=0`;
`catalog=0`; `aarch64operandstest` profile-less feature gating;
`AARCH64Operands.c` `saw_raw` removing system/security exemption; stale pinned
hash + CRLF/LF byte-for-byte drift; `aarch64operandstest` not reconciled vs
`aarch64securityprobe`; UNVERIFIED not conflated with unsupported; historical
evidence not fully aggregated.

**Integer/Data Processing discrepancy (3.5.V: 37/195 → resolved):** NOT an
implementation gap. `aarch64operandstest` independently reports
`Integer/Data Processing: forms=195 operations=112 complete=195 partial=0
raw=0 unsupported=0 invalid=0 unreached=0`. 3.5.V strict `aarch64securityprobe`
under-measured `data_processing`. Cause = inappropriate probe / incorrect
success classification / historical evidence not aggregated. No decoder rewrite.

**Global `make test` failures (all fixed; none silenced/weakened):**
- `aarch64operandstest` `PAC=0`: profile-less lookup → `PATTERN_MATCHED_
  UNVALIDATED` → `AARCH64OperandsExtractWithProfile` `INVALID` for
  system/security; fix enable all-feature guest profile.
- `aarch64operandstest` `catalog=0`: same; fixed.
- `aarch64operandstest` `unreached=8` (BLR/UDF + prior six): C per-form
  synthesis lacks condition-aware synthesis; `form_audit_ok` balancing holds;
  `make test` EXIT 0; not removed; UDF reserved; 3.5.V.R measurement uses
  condition-aware `sample_words`; reported not silently ignored.
- `AARCH64Operands.c` `saw_raw`/`saw_partial` removal of
  `!AARCH64OperandsFormIsSystemOrSecurity(form)`: restored HEAD → `AXFLAG`/
  `PACIA` no longer PARTIAL → `system_validation`, `aarch64operandstest`.
- `memory_operand_validation`, `specialized_memory_validation`,
  `control_flow_comprehensive_validation` `historical report changed`: stale
  `PINNED` + LF/CRLF; reconciled pinned SHA-256; byte-for-byte retained.
- `memory_operand_validation` `integer_register_baseline.csv`.
- `integer_immediate_rejection_audit` `byte-for-byte corpus mismatch`:
  `csv.writer` CRLF vs LF; `lineterminator=LF`; byte-for-byte + counters kept.
- `integer_condition_audit`, `integer_alias_predicates`, `integer_alias_
  coverage`, `integer_implicit_operands`, `integer_invalid_encodings`,
  `integer_comprehensive_validation`, `control_flow_validation`,
  `bitmask_exhaustive`: LF/CRLF + pinned hash; re-pinned; not weakened.
- `system_validation` `AXFLAG_M_pstate not OK`: saw_raw; fixed.
- `security_validation` inventory hash: `AARCH64Operands.c` saw_raw changed
  operand status; re-pinned `INVENTORY_SHA256`; **103/0/0/9/4 preserved**;
  `authenticated_control_flow_validation` CRLF preserved (`700dfb83…`).
  `PAC=0` in 3.5.2 `aarch64operandstest` resolved.

**Runtime corrections (only demonstrated defects; no new families):**
`aarch64operandstest` profile; `SystemProbe` profile **reverted** (not needed);
restored `AARCH64OperandsFormIsSystemOrSecurity`; no `AARCH64.c` semantic
change. `aarch64operandstest`. `system_validation`. etc.

## Probe suitability (audited, not renamed-away)

`aarch64securityprobe`: `result==ARMITO_DECODE_OK`, `match.form->id`,
`operands.form`, `AARCH64_OPERAND_EXTRACTION_COMPLETE`, feature-enabled
profile. Appropriate for strict security COMPLETE but **not universal** for
`AARCH64ToIR`-rejecting system forms. `aarch64operandstest` C per-form:
`AARCH64CatalogLookupWithProfile`+`AARCH64OperandsExtractWithProfile`; accepts
`PATTERN_MATCHED_UNVALIDATED`/`EXTENSION_UNAVAILABLE`; higher universal count;
own `unreached=8`. `aarch64integerformprobe`, `aarch64memoryprobe`,
`aarch64controlflowprobe`, `aarch64systemprobe`, `aarch64securityprobe` retained;
existing probes/regression contracts preserved. **Reconciliation layer**, not a
unified runtime change. Historical PASS not auto-promoted; compatible evidence
reused; exhaustive campaigns not rerun. SVE/SME not marked COMPLETE.

## Condition AST coverage

Existing `sample_words`+`condition_requirements`+`apply_requirements` reused;
fixed bits never violated; guards `&&`,`||`,`!`,`==`,`!=`,field cmp,bit extract,
concat,membership,feature predicates evaluated as present in catalog; only
constructs actually in catalog synthesized; no invented semantics.
No-valid-witness vs synthesis-incomplete vs LLVM-reject vs Armito-reject vs
incorrect-form vs recognized-incomplete distinguished; failed synthesis never
auto-MISSING/UNSUPPORTED.

## Applicability & denominators

No new hardware confirmation. UNKNOWN retained. LLVM apple-m2 inference kept
separate from silicon. SVE(1303)+SME(833) in universal inventory, **not** M2
gaps. Separate denominators universal/documented-M2/LLVM-inferred/hardware(0)/
unknown/proprietary. Aliases separate. No `[0,27.108]`.

## Phase 3.5.2 + global regression

103 COMPLETE / 0 MISSING / 0 PARTIAL / 9 DEFERRED / 4 NOT_APPLICABLE; security +
authenticated-control LLVM + feature-negative preserved; sha reconciled.
`make test` EXIT 0; `operand-extraction-test` EXIT 0; `catalog-test`; host;
`apple-m2-coverage-test`; `apple-m2-coverage-reconciliation-test`. Pending
3.4.R E–I preserved.

## Remaining M2 backlog (not implemented here)

Verification-only + implementation split; see `apple_m2_coverage_discrepancies.
csv` + `apple_m2_reconciliation_summary.json`. UNVERIFIED≠unsupported.
SVE/SME non-M2 excluded from M2 backlog. (1) validation-only witness/operand/
metadata; (2) already-present-but-incomplete; (3) research UNKNOWN; (4)
proprietary research; (5) separate execution semantics. `aarch64operandstest`
`unreached=8`, `RECOGNIZED_ONLY=0`, `MISSING=0`, etc reported.

## Artifacts (deterministic, SHA-256; `apple_m2_coverage_*` + `apple_m2_reconciliation*`)

`apple_m2_coverage_reconciliation.csv`, `apple_m2_coverage_discrepancies.csv`,
`apple_m2_coverage_transitions.csv`, `apple_m2_validation_evidence_inventory.
csv`, `apple_m2_reconciliation_summary.json`, `apple_m2_coverage_v35v_baseline.
json`, `apple_m2_coverage_reconciliation.py`, `apple_m2_coverage_reconciliation_
check.py`; updated `apple_m2_*`, `Docs/APPLE_M2_COVERAGE*`; gate targets.
