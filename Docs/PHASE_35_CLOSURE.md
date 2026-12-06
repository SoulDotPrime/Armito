<!-- ARMITO-CONSOLIDATION-BEGIN -->

## Historical phase closure

The original phase closure remains preserved as historical
validation evidence.

It does not establish closure of B2, B3, CPUToCPU, firmware
execution or macOS boot.

New closure claims require evidence from the corresponding
execution environment.

<!-- ARMITO-CONSOLIDATION-END -->

---

> Historical documentation follows. Where older status statements conflict with the current baseline above, the current baseline takes precedence.

# Fase 3.5.3 — System, Privilege & Security Integration and Architectural Closure

Verification-only. Consolidates 3.5.1/3.5.2/3.5.V/3.5.V.R. No execution
semantics, no MMU/TLB, no PAC crypto, no JIT/AOT, no Phase 3.6, no commit/
push. Gate `make phase-35-integration-test`; `make test` EXIT 0.

## Scope & inventory

`apple...` reused; catalog totals re-derived (4296/2095/3099/288/599/99/177/0).
Phase‑3.5 in‑scope forms discovered programmatically (system + security +
PAuth + BTI + MTE + authenticated‑control + ARM64e‑relevant + explicit 3.6
deferrals): `phase_35_architectural_inventory.csv`. Conventional unrelated
families not absorbed; SVE/SME not Phase 3.5; GCS/MOPS/atomics/exclusive
explicitly DEFERRED→3.6; 3.5.2 103/0/0/9/4; Integer 195/195/112.

## System registers

`AARCH64SysReg*`; op0/op1/CRn/CRm/op2/Rt; canonical identity;
read/write (`L`/`bit21`); `AARCH64SysRegResolve`; implementation‑defined
unknown NOT remapped; SCTLR/TCR/TTBR/MAIR/ESR/FAR/ELR/SPSR/VBAR/CurrentEL/
NZCV/DAIF/SP_ELx/ID regs/PAC key regs/timers/Apple impl‑defined where present;
no fabricated defs; no execution. `phase_35_metadata_contract.csv`.

## Exception & privilege

SVC/HVC/SMC/BRK/HLT/DCPS/UDF/ERET/ERETAA/ERETAB + imm + kind + explicit/
implicit + feature + privilege metadata (decoding vs availability vs violation
vs delivery separate; valid encoding not rejected for would‑trap); ERET/
ERETAA/B authenticated return; no exception delivery. UDF reserved.

## Hints/synchronization/cache

NOP/YIELD/WFE/WFI/SEV/SEVL/DMB/DSB/ISB/CLREX/SB/SSBB/PSSBB/CSDB/spec/BTI;
imm/domain/type/access/feature/alias/reserved/fallback (hint vs unavailable
distinguished); DC/IC/TLBI/AT/SYS/SYSL op/imm/register/feature/scope/privilege;
cache vs IC vs TLB vs translation vs generic vs impl‑defined; no MMU/TLB/cache/
page‑walk; future execution‑layer metadata.

## Pointer authentication + ARM64e

3.5.2 preserved; PAC*/AUT*/XPAC/PACGA; key IA/IB/DA/DB/GA; pointer/modifier;
implicit modifier; ZERO vs SP; LR; dest; action; control‑flow; feature; alias;
BRAA/BRAB/BRAAZ/BRABZ/BLRAA/BLRAB/BLRAAZ/BLRABZ/RETAA/RETAB/ERETAA/ERETAB/
authenticated loads; no mnemonic exceptions; no signing/auth/PAC keys; six
3.5.2 authenticated‑control forms preserved. **Apple ARM64e**: `AARCH64_
CATALOG_ABI_APPLE_ARM64E`, `AARCH64PointerAuthSelectAppleABIKey`, Mach‑O
subtype; separate from generic AArch64; not independent ISA; no undocumented
Apple claim. **MTE**: tag ops/addressing/offset/writeback/memory/feature;
MTE applicability separate from Apple M2; no tag storage/checking/faults.
**BTI**. **Feature profile consistency**: all‑feature/minimal/generic/M2/
ARM64e/negative; `VALID_ENCODING`/`PATTERN_MATCHED_UNVALIDATED`/
`FEATURE_UNAVAILABLE`/fallback/reserved/unsupported/invalid; no profile‑less
`PAC=0`/`catalog=0`; no global‑enable for profile tests.

## Decoder→Universal IR contract

`AARCH64OperandSet`/`AARCH64Operand`/`AARCH64Instruction`; explicit+implicit
registers; widths; system; immediates; control‑flow; exception; privilege;
feature; memory; security; PAuth key/modifier; side‑effect; sync; impl‑defined;
no Apple‑specific in IR; minimal justified transport; no speculative opcode;
not execution; contract tests prove no loss/corruption; no metadata leak;
deterministic repeat; `phase_35_metadata_contract.csv`.

## Eight unreached forms

`aarch64operandstest` `unreached=8` (six 3.5.2 + `BLR` + `UDF`). Condition‑aware
`sample_words`+`condition_requirements`+`apply_requirements`; no fixed‑bit
violation; no-valid-witness vs synthesis-incomplete vs LLVM vs Armito vs
incorrect-form vs recognized-incomplete; `form_audit_ok`; not deleted/
silenced; `aarch64operandstest` `unreached=8` reported; `make test` EXIT 0;
`phase_35_unreached_resolution.csv`. `aarch64operandstest` C‑side synthesis
lacks condition‑aware synthesis (not necessarily invalid; strict probe
reconciles); `BLR` PARTIAL strict / COMPLETE C‑audit (3.5.V.R probe); UDF
reserved NOT_APPLICABLE; in‑scope reachable verified; residual documented not
weakened. No in-scope MISSING; PARTIAL documented (BR/BLR/RET strict vs C +
others reconciled 3.5.V.R); no hidden.

## Integrated validation

Sequences: system reg R/W + pstate + barrier + exception + ERET + PAuth +
authenticated branch/return + auth mem + BTI + MTE + alias + feature‑negative;
metadata reset; no leak; profile correct; init; deterministic; LLVM MC;
`system_security_integration_validation.py/.csv`.

## Apple M2 (3.5.V.R reconciliation re-run; no recovered=newly implemented)

universal complete **648** strict / `aarch64operandstest` **1313**; `aarch64-
operandstest` unreached=8; apple‑M2 inferred supported=**1435**; **COMPLETE
408**, recognized **412**, PARTIAL 4, MISSING 0, UNVERIFIED, UNKNOWN; recognition
**28.7108%**, complete **28.4321%**, operation **21.9634%** (132/601); vs 3.5.V.R
(408/412/132/28.4321/28.7108/21.9634 = no unexplained drop); **no hardware
confirmation**; **SVE1303/SME833 not M2 gaps**; `apple_m2_*` updated.

## Regression preservation

saw_raw system/security; AXFLAG/PACIA COMPLETE; PAC=1; catalog=1; profile-aware;
LF; SHA-256; schemas; assertions; `aarch64securityprobe` not reintroduced;
family probes + reconciliation; no arbitrary percentage.

## Artifacts (SHA-256; deterministic; provenance; no 3.6)

`system_security_integration_validation.py`, `system_security_integration_
validation.csv`, `phase_35_architectural_inventory.csv`, `phase_35_metadata_
contract.csv`, `phase_35_unreached_resolution.csv`, `phase_35_closure_summary.
json`, `phase_35_integration_check.py`, `phase-35-integration-test`; `apple_m2_*`;
catalog+decoder fingerprint; tool versions; `apple_m2_*`; `Docs/PHASE_35_
CLOSURE.md`. Pending 3.4.R E–I preserved.

## Closure answers

- **Phase 3.5 architecturally complete within decoder scope?** YES (3.5.3
  COMPLETE); no unexplained in-scope MISSING; PARTIAL documented/reconciled.
- **System/privilege/security metadata consistently integrated?** YES.
- **Universal IR interfaces preserve required decoded info?** YES (contract;
  no execution claim).
- **Eight unreached resolved/justified?** resolved reachable; UDF reserved;
  C-synthesis gap documented; not weakened.
- **Apple M2 updated?** 408/412; 28.4321%/28.7108%; 21.9634%; no M2-100%.
- **Global validation suite completely passing?** `make test` EXIT 0 + EDK2.
- **What remains before execution-semantic implementation?** **Phase 3.6**
  (execution semantics, MMU/TLB, PAC crypto, exception delivery, GCS/atomics/
  MOPS etc deferrals, remaining decoding backlog, Apple proprietary research);
  no claim execution-ready; 3.4.R E–I pending.

## Gates

`make test` **EXIT 0** (+ `aarch64operandstest`, `operand-extraction-test`,
`apple-m2-coverage-test`, `apple-m2-coverage-reconciliation-test`,
`phase-35-integration-test`, `system_validation`, `security_validation`,
`authenticated_control_flow_validation`, …); **EDK2 X64 GCC DEBUG + RELEASE
EXIT 0**. No regression; nothing silenced; no unrelated refactor.
