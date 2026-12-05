import collections
import csv
import hashlib
import io
import json
import os
import shutil
import subprocess
import sys

import control_flow_validation as branch
import integer_form_differential as differential
import llvm_toolchain

CATALOG = "Decoder/AARCH64/Catalog/AARCH64InstructionCatalog.json"
REPORT = "Tests/Decoder/AARCH64/Results/memory_operand_validation.csv"
REPORT_SHA256 = "a3087fc955be4c947ed34c747dfa6377f20169704eacc41097ac66254b4d5ff9"
PINNED = {
    "integer_register_baseline.csv": "7156484eacd4113dd191f8e55f4bb2a7f16fcb0ed09dd58e0351b821d4aec108",
    "integer_immediate_all_candidates.csv": "fd2a654f7ddb8f100a49bbbee94bf2596aac30c2620fd60d01e68439caf792fa",
    "integer_immediate_rejections.csv": "e69673e8a6a9d008010d35b796885601c32c3f4f64d9addc7e2fac8380b79aa0",
    "integer_register_rejections.csv": "1cc6898c5dcfdccdf58582ea273177bae69e9723106f4eef8f64b42be9cbd1d3",
    "bitmask_exhaustive.csv": "f081eaa60ad172281ca89812a188a54184f61e9a804c60bf0e0034bfbe3bd154",
    "integer_condition_audit.csv": "76cd208f040804ccec1a9e25e49c560379aaf691310f0bb35b350d99f8866133",
    "integer_alias_predicates.csv": "3ac4d1eef9554319ad003e0f9abc12d18ba8df9b700dc6616d3a22e48a8948b0",
    "integer_alias_coverage.csv": "64094d01d7869f263d6c79c3d91557b657de205f2517fee8a37e1750d808b4ac",
    "integer_implicit_operands.csv": "a3678afae9313f6cef84ee0b9f7de73abbaad9773ac00a0d3179ec037aff03da",
    "integer_invalid_encodings.csv": "d78759f42181fdea44df1d283fbb12da358c83649f064f44053aa0560da3d15c",
    "integer_comprehensive_validation.csv": "9954e297b89b02a42c3ed3abc6de46e2bd325cbc2aa86f28e62fdf1b9818b657",
    "control_flow_validation.csv": "1ffd8b9babf78a579d07fbc3fcac6faad78b38ea448284ef4f2e0179c8b2bcc4",
    "authenticated_control_flow_validation.csv": "700dfb83070143c9f9cd7a840a005cd7156876a91de65b0cf7f1d47ac2a78d5d",
    "control_flow_comprehensive_validation.csv": "c37dbb2bde4df4bd61dc1905556cba898322b04cd98f61266c723d60f4bedeef",
}
CONVENTIONAL = frozenset((
    "ldst_pos", "ldst_regoff", "ldst_immpost", "ldst_immpre", "ldst_unscaled",
    "loadlit", "ldstpair_off", "ldstpair_post", "ldstpair_pre",
    "ldstnapair_offs"))
FORWARD = frozenset((
    "ldstexclr", "ldstexclp", "ldstexclr_unpriv", "ldstord",
    "comswap", "comswappr", "comswap_unpriv", "comswappr_unpriv",
    "memop", "memop_128", "rcwcomswap", "rcwcomswappr",
    "ldst_pac", "ldst_gcs", "ldapstl_unscaled", "ldapstl_simd",
    "ldapstl_writeback", "ldiappstilp"))
PC = 0x1000000000004000
MASK64 = (1 << 64) - 1
FEATURES = "+cmpbr,+hbc,+pauth,+pauth-lr,+tme,+el3"


def verify_pinned():
    root = "Tests/Decoder/AARCH64/Results/"
    for name, expected in PINNED.items():
        digest = hashlib.sha256()
        with open(root + name, "rb") as stream:
            for chunk in iter(lambda: stream.read(65536), b""):
                digest.update(chunk)
        if digest.hexdigest() != expected:
            raise RuntimeError(f"historical report changed: {name}")


def field(word, lsb, width):
    return (word >> lsb) & ((1 << width) - 1)


def sxt(value, bits):
    return value - (1 << bits) if value & (1 << (bits - 1)) else value


def reserved_phase(form):
    group = form["family_path"][1]
    if group not in FORWARD:
        return "specialized-3.4.2"
    if group in ("ldst_pac", "ldst_gcs"):
        return "forward-3.5-3.6-pac-gcs"
    if group in ("comswap", "comswappr", "comswap_unpriv",
                 "comswappr_unpriv", "memop", "memop_128",
                 "rcwcomswap", "rcwcomswappr"):
        return "forward-3.6-atomic"
    return "forward-3.6-exclusive-ordering"


def probe_rows(probe, cases):
    source = "".join(f"{fid} {word:08X} {PC:016X} {disabled}\n"
                     for fid, word, _, disabled in cases)
    process = subprocess.run([probe, "--mem"], input=source, text=True,
                             capture_output=True, check=True)
    lines = process.stdout.splitlines()
    if len(lines) != len(cases):
        raise RuntimeError(f"probe returned {len(lines)}/{len(cases)}")
    results = []
    for (fid, word, _, _), line in zip(cases, lines):
        parts = line.split("\t")
        if parts[:2] != [fid, f"{word:08X}"]:
            raise RuntimeError(f"probe misalign: {line[:120]}")
        if parts[2] == "REJECT":
            results.append(None)
            continue
        if parts[2] != "COMPLETE" or not parts[3].startswith("MEM:"):
            raise RuntimeError(f"unexpected probe: {line[:120]}")
        mem = tuple(map(int, parts[3][4:].split(":")))
        if len(mem) < 15:
            raise RuntimeError("memory metadata layout changed")
        mx = None
        operands = {}
        for item in parts[4:]:
            data = item.split(":")
            if data[0] == "MX":
                mx = tuple(map(int, data[1:]))
                continue
            operands[data[0]] = tuple(map(int, data[1:]))
        if mx is None or len(mx) != 19:
            raise RuntimeError("memory extended metadata layout changed")
        results.append((mem, mx, operands))
    return results


def validate(form, word, result):
    mem, mx, operands = result
    (access, count, direction, writeback, base, data, pair, sxt_flag,
     zxt_flag, literal, base_sp, base_zero, data_sp, data_zero, offset) = mem
    (element_width, vector_width, lane, register_count, wraparound,
     nontemporal, unprivileged, acquire, release, exclusive, atomic, tagged,
     phase, offset_register, offset_extend, offset_scale,
     expression_resolved, static_overlap, execution_overlap) = mx
    group = form["family_path"][1]
    name = form["id"]
    is_store = name.startswith(("STR", "STUR", "STP", "STNP"))
    is_prefetch = name.startswith("PRFM")
    exp_dir = 2 if is_store else 3 if is_prefetch else 1
    if direction != exp_dir:
        raise RuntimeError(f"direction mismatch {name} {word:08X}")
    is_pair = group in ("ldstpair_off", "ldstpair_post", "ldstpair_pre",
                        "ldstnapair_offs")
    exp_count = 0 if is_prefetch else 2 if is_pair else 1
    if count != exp_count:
        raise RuntimeError(f"element count mismatch {name}")
    if group == "loadlit":
        if not literal or base != 255:
            raise RuntimeError(f"literal metadata mismatch {name}")
        imm19 = field(word, 5, 19)
        exp = (PC + sxt(imm19, 19) * 4) & MASK64
        if offset != sxt(imm19, 19) * 4 & MASK64:
            raise RuntimeError(f"literal offset mismatch {name}")
        if not expression_resolved or wraparound != (
                1 if (sxt(imm19, 19) >= 0 and exp < PC) or
                (sxt(imm19, 19) < 0 and exp > PC) else 0):
            raise RuntimeError(f"literal expression mismatch {name}")
    else:
        if literal:
            raise RuntimeError(f"unexpected literal {name}")
        if base != field(word, 5, 5):
            raise RuntimeError(f"base register mismatch {name}")
        if base_sp != (1 if field(word, 5, 5) == 31 else 0):
            raise RuntimeError(f"base SP flag mismatch {name}")
        if expression_resolved:
            raise RuntimeError(f"runtime base address marked resolved {name}")
        if group == "ldst_pos":
            imm12 = field(word, 10, 12)
            exp_off = imm12 * (8 if is_prefetch else access // 8)
            if offset != exp_off:
                raise RuntimeError(f"imm12 offset mismatch {name} {word:08X}")
        elif group in ("ldst_unscaled", "ldst_immpost", "ldst_immpre"):
            imm9 = field(word, 12, 9)
            if offset != sxt(imm9, 9) & MASK64:
                raise RuntimeError(f"imm9 offset mismatch {name}")
        elif is_pair:
            imm7 = field(word, 15, 7)
            if offset != (sxt(imm7, 7) * (access // 8)) & MASK64:
                raise RuntimeError(f"imm7 offset mismatch {name}")
        elif group == "ldst_regoff":
            exp_scale = (8 if is_prefetch else access // 8) if field(word, 12, 1) else 0
            if (offset_register, offset_extend, offset_scale) != (
                    field(word, 16, 5), field(word, 13, 3), exp_scale):
                raise RuntimeError(f"register offset expression mismatch {name}")
    exp_wb = 1 if group == "ldst_immpre" else 2 if group == "ldst_immpost" else 0
    if writeback != exp_wb:
        raise RuntimeError(f"writeback mismatch {name}")
    if is_prefetch:
        if data != 255 or data_sp or data_zero:
            raise RuntimeError(f"PRFM exposes data register {name}")
        prfop = operands["Rt"]
        if (prfop[0], prfop[1], prfop[4], prfop[9]) != (
                6, 5, field(word, 0, 5), 0):
            raise RuntimeError(f"PRFM operation mismatch {name}")
    else:
        if data != field(word, 0, 5):
            raise RuntimeError(f"data register mismatch {name}")
        if data_sp or (data_zero != (1 if field(word, 0, 5) == 31 else 0)):
            raise RuntimeError(f"data ZR flag mismatch {name}")
    rt = operands["Rt"]
    exp_rt_w = 64 if (name.startswith(("LDR_64", "STR_64", "LDRSW", "LDPSW",
                                        "LDUR_64", "STUR_64", "LDP_64", "STP_64",
                                        "LDNP_64", "STNP_64"))
                      or (name.startswith(("LDRSB", "LDRSH")) and
                          field(word, 30, 2) == 1)) else 32
    if not is_prefetch and rt[9] != exp_rt_w:
        raise RuntimeError(f"Rt width mismatch {name} {word:08X}: {rt[9]}!={exp_rt_w}")
    if is_pair and operands["Rt2"][9] != exp_rt_w:
        raise RuntimeError(f"Rt2 width mismatch {name}")
    if "Rn" in operands and operands["Rn"][9] != 64:
        raise RuntimeError(f"Rn width mismatch {name}")
    for op_name, op in operands.items():
        if op[2] != 1 or (op[0] == 0 and not op[8] & 0x80):
            raise RuntimeError(f"uninterpreted operand {name} {op_name}")
    exp_overlap = int(not literal and not is_prefetch and
                      field(word, 5, 5) in (
                          field(word, 0, 5),
                          field(word, 10, 5) if is_pair else -1))
    if (static_overlap, execution_overlap) != (
            exp_overlap, int(exp_overlap and writeback != 0)):
        raise RuntimeError(f"overlap classification mismatch {name}")
    return access


def main(probe):
    verify_pinned()
    with open(CATALOG, encoding="utf-8") as stream:
        catalog = json.load(stream)
    patterns = {p["id"]: p for p in catalog["encodings"]}
    groups = {g["id"]: g for g in catalog["groups"]}
    sets = {s["id"]: s for s in catalog["instruction_sets"]}
    ldst = [f for f in catalog["instruction_forms"]
            if f["family_path"][0] == "ldst"]
    if len(ldst) != 996 or len(catalog["encodings"]) != 3099 or \
            len(catalog["instruction_forms"]) != 4296:
        raise RuntimeError("catalog baseline changed")
    conv = []
    spec = []
    for form in ldst:
        fid = form["id"]
        is_gpr = "32" in fid or "64" in fid or fid.startswith("PRFM_")
        feature_gated = bool(form.get("feature_identifiers"))
        if (form["family_path"][1] in CONVENTIONAL and is_gpr and
                not feature_gated):
            conv.append(form)
        else:
            spec.append(form)
    if len(conv) != 94 or len(spec) != 902:
        raise RuntimeError(f"split changed: {len(conv)} conv {len(spec)} spec")
    baseline = []
    for form in conv:
        pattern = patterns[form["encoding_id"]]
        baseline.append((form["id"], int(pattern["value"], 16)))
        fields = differential.bit_fields(form, groups, sets)
        for word in differential.sample_words(pattern, fields):
            baseline.append((form["id"], word))
    seed_rows = differential.probe_rows(
        "Build/Host/aarch64integerformprobe", baseline)
    complete = collections.defaultdict(list)
    for (fid, word), result in zip(baseline, seed_rows):
        if result is not None:
            complete[fid].append(word)
    if len(complete) != 94:
        raise RuntimeError(f"missing COMPLETE candidates: {94 - len(complete)}")
    exe = os.environ.get("LLVM_MC_CONTROL", shutil.which("llvm-mc-21") or
                         llvm_toolchain.executable())
    _, version = llvm_toolchain.require_qualified(exe)
    if version != "21.1.8":
        raise RuntimeError("qualified LLVM MC 21.1.8 required")
    seeds = {}
    for form in conv:
        fid = form["id"]
        words = complete[fid]
        texts = branch.llvm_rows(exe, [(fid, w, "seed", "-") for w in words],
                                 FEATURES)
        for word, text in zip(words, texts):
            if text != "<invalid>" and text.split()[0] == form["mnemonic"].lower():
                seeds[fid] = word
                break
        if fid not in seeds:
            raise RuntimeError(f"no LLVM-valid seed for {fid}")
    cases = []
    for form in conv:
        fid = form["id"]
        word = seeds[fid]
        pattern = patterns[form["encoding_id"]]
        mask = int(pattern["mask"], 16)
        cases.append((fid, word, "seed", "-"))
        group = form["family_path"][1]
        fields = differential.bit_fields(form, groups, sets)
        if "Rn" in fields:
            for value in (0, 31):
                cases.append((fid, (word & ~(31 << fields["Rn"]["lsb"])) |
                              value << fields["Rn"]["lsb"], "base-register", "-"))
        if "Rt" in fields:
            values = range(32) if fid.startswith("PRFM_") else (0, 31)
            for value in values:
                cases.append((fid, (word & ~(31 << fields["Rt"]["lsb"])) |
                              value << fields["Rt"]["lsb"],
                              "prefetch-operation" if fid.startswith("PRFM_")
                              else "data-register", "-"))
        if "Rt2" in fields:
            for value in (0, 31):
                cases.append((fid, (word & ~(31 << fields["Rt2"]["lsb"])) |
                              value << fields["Rt2"]["lsb"], "pair-register", "-"))
        if group == "ldst_pos" and "imm12" in fields:
            for value in (0, 1, 0xfff):
                cases.append((fid, (word & ~(0xfff << fields["imm12"]["lsb"])) |
                              value << fields["imm12"]["lsb"], "imm12-boundary", "-"))
        elif group in ("ldst_unscaled", "ldst_immpost", "ldst_immpre"):
            for value in range(512):
                cases.append((fid, (word & ~(0x1ff << fields["imm9"]["lsb"])) |
                              value << fields["imm9"]["lsb"], "imm9-exhaustive", "-"))
        elif group in ("ldstpair_off", "ldstpair_post", "ldstpair_pre",
                       "ldstnapair_offs"):
            for value in range(128):
                cases.append((fid, (word & ~(0x7f << fields["imm7"]["lsb"])) |
                              value << fields["imm7"]["lsb"], "imm7-exhaustive", "-"))
        elif group == "loadlit":
            for value in (0, 1, 0x3ffff, 0x40000, 0x7ffff):
                cases.append((fid, (word & ~(0x7ffff << fields["imm19"]["lsb"])) |
                              value << fields["imm19"]["lsb"], "imm19-boundary", "-"))
        for index in range(32):
            if mask & (1 << index):
                cases.append((fid, word ^ (1 << index), "fixed-bit-negative", "-"))
        for feature in form.get("feature_identifiers", []):
            cases.append((fid, word, "feature-negative", feature))
    cases = list(dict.fromkeys(cases))
    results = probe_rows(probe, cases)
    exe = os.environ.get("LLVM_MC_CONTROL", shutil.which("llvm-mc-21") or
                         llvm_toolchain.executable())
    _, version = llvm_toolchain.require_qualified(exe)
    if version != "21.1.8":
        raise RuntimeError("qualified LLVM MC 21.1.8 required")
    ref_cases = [c for c in cases if c[2] in (
        "seed", "imm12-boundary", "imm19-boundary",
        "prefetch-operation")]
    ref_text = branch.llvm_rows(exe, ref_cases, FEATURES)
    reference = {c: t for c, t in zip(ref_cases, ref_text)}
    if len(ref_cases) != len(ref_text):
        raise RuntimeError(f"llvm ref count {len(ref_cases)}!={len(ref_text)}")
    output = io.StringIO(newline="")
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(("class", "form", "operation", "group", "feature", "variant",
                     "word", "result", "access_width", "elements", "direction",
                     "writeback", "base", "data", "pair", "sign", "zero",
                     "literal", "base_sp", "data_zero", "offset",
                     "offset_register", "offset_extend", "offset_scale",
                     "expression_resolved", "static_overlap",
                     "execution_overlap", "wraparound", "llvm"))
    counts = collections.Counter()
    witnesses = set()
    access_by_form = {}
    for case, result in zip(cases, results):
        fid, word, variant, disabled = case
        form = next(f for f in conv if f["id"] == fid)
        text = reference.get(case, "-")
        if variant in ("fixed-bit-negative", "feature-negative"):
            if result is not None:
                raise RuntimeError(f"undue accept {fid} {word:08X} {variant}")
            state = "rejected-by-form"
        elif result is None and variant == "prefetch-operation" and \
                text == "<invalid>":
            state = "globally-invalid"
        elif result is None and variant == "prefetch-operation" and \
                text != "-" and text.split()[0] != form["mnemonic"].lower():
            state = "sibling-form"
        else:
            if result is None:
                raise RuntimeError(f"valid rejected {fid} {word:08X}: {text}")
            if case in reference and text.split()[0] != form["mnemonic"].lower():
                raise RuntimeError(f"LLVM mismatch {fid}: {text}")
            access_by_form[fid] = validate(form, word, result)
            state = "complete"
            if variant == "seed":
                witnesses.add(fid)
        counts[(variant, state)] += 1
        mem = result[0] if result is not None else (0,) * 15
        mx = result[1] if result is not None else (0,) * 19
        writer.writerow(("conventional", fid, form["operation_id"],
                         form["family_path"][1],
                         disabled if disabled != "-" else
                         ",".join(form.get("feature_identifiers", [])) or "-",
                         variant, f"{word:08X}", state, mem[0], mem[1], mem[2],
                         mem[3], mem[4], mem[5], mem[6], mem[7], mem[8], mem[9],
                         mem[10], mem[13], mem[14], mx[13], mx[14], mx[15],
                         mx[16], mx[17], mx[18], mx[4],
                         "llvm-verified" if case in reference and
                         state == "complete" else
                         "runtime-verified" if state == "complete" else text))
    reservation_counts = collections.Counter(reserved_phase(form) for form in spec)
    for form in spec:
        writer.writerow((reserved_phase(form), form["id"], form["operation_id"],
                         form["family_path"][1],
                         ",".join(form.get("feature_identifiers", [])) or "-",
                         *(["-"] * 24)))
    if len(witnesses) != 94:
        raise RuntimeError(f"COMPLETE witnesses missing: {94 - len(witnesses)}")
    lengths = {len(row) for row in csv.reader(io.StringIO(output.getvalue()))}
    if lengths != {29}:
        raise RuntimeError(f"CSV columns misaligned: {lengths}")
    data = output.getvalue().encode("utf-8")
    digest = hashlib.sha256(data).hexdigest()
    print("Memory validation", len(witnesses), "COMPLETE", len(spec),
          "reserved", dict(reservation_counts), len(cases), "cases",
          dict(counts), "sha256", digest)
    if REPORT_SHA256 != "PENDING" and digest != REPORT_SHA256:
        raise RuntimeError(f"memory report hash changed: {digest}")
    if os.environ.get("ARMITO_WRITE_REPORT") == "1":
        with open(REPORT, "wb") as stream:
            stream.write(data)
    else:
        with open(REPORT, "rb") as stream:
            if stream.read() != data:
                raise RuntimeError("memory report mismatch")


if __name__ == "__main__":
    try:
        if len(sys.argv) != 2:
            raise ValueError("usage: memory_operand_validation.py PROBE")
        main(sys.argv[1])
    except (RuntimeError, OSError, ValueError, KeyError, IndexError,
            subprocess.CalledProcessError) as error:
        print("Memory validation failed:", error, file=sys.stderr)
        raise SystemExit(1)
