#!/usr/bin/env python3

from pathlib import Path
import hashlib
import json
import struct
import subprocess
import tempfile
import sys

root = Path(sys.argv[1])
checkpoint = Path(sys.argv[2])
lzfse = sys.argv[3]

prepared = root / "Prepared"
original = root / "Original"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def inspect(data):
    result = {
        "format": "RAW_UNRESOLVED",
        "architecture": "UNVERIFIED",
        "executable_regions": []
    }

    if data.startswith(b"iBootIm"):
        result["format"] = "IBOOT_IMAGE_CANDIDATE"
        return result

    if data[:4] != b"\xcf\xfa\xed\xfe":
        return result

    if len(data) < 32:
        raise ValueError("Truncated Mach-O header")

    _, cpu, subtype, kind, count, size, _, _ = \
        struct.unpack_from("<8I", data)

    limit = 32 + size

    if limit > len(data):
        raise ValueError("Invalid load commands")

    result.update({
        "format": "MACHO64_LE",
        "architecture": "ARM64" if cpu == 0x0100000c else "OTHER",
        "cpu_subtype": hex(subtype),
        "file_type": hex(kind)
    })

    pos = 32

    for _ in range(count):
        if pos + 8 > limit:
            raise ValueError("Truncated command")

        cmd, length = struct.unpack_from("<II", data, pos)

        if length < 8 or pos + length > limit:
            raise ValueError("Invalid command")

        if cmd == 0x19:
            if length < 72:
                raise ValueError("Invalid segment")

            name, va, vs, off, fs, maximum, initial, ns, fl = \
                struct.unpack_from("<16sQQQQiiII", data, pos + 8)

            if fs and off + fs > len(data):
                raise ValueError("Invalid segment range")

            if 72 + ns * 80 > length:
                raise ValueError("Invalid section table")

            for index in range(ns):
                section = pos + 72 + index * 80

                sn, sg, addr, ssize, offset, align, roff, nr, flags, r1, r2, r3 = \
                    struct.unpack_from("<16s16sQQ8I", data, section)

                instructions = flags & 0x80000400

                if not (initial & 4 and instructions and ssize):
                    continue

                if offset + ssize > len(data):
                    raise ValueError("Invalid instruction section")

                if offset < off or offset + ssize > off + fs:
                    raise ValueError("Section outside segment")

                result["executable_regions"].append({
                    "segment": sg.rstrip(b"\0").decode("ascii", "replace"),
                    "section": sn.rstrip(b"\0").decode("ascii", "replace"),
                    "virtual_address": hex(addr),
                    "file_offset": offset,
                    "file_size": ssize
                })

        pos += length

    return result

inventory = []
decoded_count = 0
raw_count = 0

graphics = json.loads(
    (prepared / "AppleBootGraphics.json").read_text()
)

graphics_by_path = {
    item["payload"]: item
    for item in graphics["resources"]
}

for p in sorted(prepared.rglob("*.payload")):
    data = p.read_bytes()
    relative = str(p.relative_to(prepared))

    if relative in graphics_by_path:
        item = graphics_by_path[relative]

        assert digest(data) == item["payload_sha256"]
        assert digest(
            (original / item["source"]).read_bytes()
        ) == item["source_sha256"]

    entry = {
        "payload": relative,
        "payload_sha256": digest(data),
        "payload_bytes": len(data),
        "execution_validated": False
    }

    if data[:4] in (b"bvx1", b"bvx2", b"bvxn", b"bvx-"):
        target = p.with_suffix(".decoded")

        with tempfile.NamedTemporaryFile(
            dir=p.parent,
            delete=False
        ) as temp:
            temporary = Path(temp.name)

        try:
            subprocess.run([
                lzfse, "-decode",
                "-i", str(p),
                "-o", str(temporary)
            ], check=True)

            decoded = temporary.read_bytes()

            if not decoded:
                raise ValueError("Empty decoded payload")

            temporary.replace(target)

        finally:
            temporary.unlink(missing_ok=True)

        entry.update({
            "decoded": str(target.relative_to(prepared)),
            "decoded_bytes": len(decoded),
            "decoded_sha256": digest(decoded)
        })

        decoded_count += 1

    else:
        decoded = data
        raw_count += 1

        entry["preserved_raw"] = True

    try:
        entry.update(inspect(decoded))
    except ValueError as exc:
        entry.update({
            "format": "MACHO_INVALID_OR_UNSUPPORTED",
            "architecture": "UNVERIFIED",
            "executable_regions": [],
            "error": str(exc)
        })

    entry["header_hex"] = decoded[:64].hex()

    if relative in graphics_by_path:
        entry["apple_resource_type"] = graphics_by_path[relative]["type"]

    inventory.append(entry)

    print(
        f"FIRMWARE={p.name}\n"
        f"  BYTES={len(decoded)}\n"
        f"  FORMAT={entry['format']}\n"
        f"  ARCH={entry['architecture']}\n"
        f"  HEADER={decoded[:32].hex()}"
    )

    for region in entry["executable_regions"]:
        print(
            f"  EXEC={region['segment']}/{region['section']} "
            f"VA={region['virtual_address']} "
            f"OFFSET={region['file_offset']} "
            f"SIZE={region['file_size']}"
        )

assert len(inventory) == 20, len(inventory)

report = {
    "target": "T8122/j615ap",
    "build": "25F80",
    "firmware": inventory,
    "native_graphics_required": True,
    "synthetic_graphics_allowed": False
}

(checkpoint / "FirmwareExecutionMap.json").write_text(
    json.dumps(report, indent=2) + "\n"
)

print(f"FIRMWARE_PAYLOADS={len(inventory)}")
print(f"FIRMWARE_LZFSE_DECODED={decoded_count}")
print(f"FIRMWARE_RAW_PRESERVED={raw_count}")
print(f"FIRMWARE_ARM64_MACHO={sum(x['architecture'] == 'ARM64' for x in inventory)}")
print(f"FIRMWARE_EXECUTABLE_REGIONS={sum(len(x['executable_regions']) for x in inventory)}")
print("APPLE_GRAPHICS_ORIGINAL_INTEGRITY=PASS")
print("FIRMWARE_PREPARATION=PASS")
