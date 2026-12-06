#!/usr/bin/env python3

from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import sys

def sha256(data):
    return hashlib.sha256(data).hexdigest()

def tlv(data, offset, limit):
    if offset + 2 > limit:
        raise ValueError("Truncated DER header")

    tag = data[offset]
    length = data[offset + 1]
    offset += 2

    if length & 0x80:
        count = length & 0x7f

        if not 1 <= count <= 8:
            raise ValueError("Invalid DER length")

        if offset + count > limit:
            raise ValueError("Truncated DER length")

        length = int.from_bytes(
            data[offset:offset + count], "big"
        )

        offset += count

    end = offset + length

    if end > limit:
        raise ValueError("DER object outside container")

    return tag, offset, end

def parse_im4p(data):
    tag, start, end = tlv(data, 0, len(data))

    if tag != 0x30:
        raise ValueError("Expected DER sequence")

    fields = []
    pos = start

    while pos < end:
        tag, begin, finish = tlv(data, pos, end)
        fields.append((tag, data[begin:finish]))
        pos = finish

    if len(fields) < 4:
        raise ValueError("Incomplete IM4P")

    if fields[0] != (0x16, b"IM4P"):
        raise ValueError("Not an IM4P container")

    if fields[1][0] != 0x16:
        raise ValueError("Invalid payload type")

    if fields[2][0] != 0x16:
        raise ValueError("Invalid description")

    if fields[3][0] != 0x04:
        raise ValueError("Missing payload octet string")

    return (
        fields[1][1].decode("ascii"),
        fields[2][1].decode("ascii", errors="replace"),
        fields[3][1],
        fields[4:]
    )

def identify(data):
    if data.startswith(b"\xcf\xfa\xed\xfe"):
        return "MACHO64_LE"

    if data.startswith(b"\xfe\xed\xfa\xcf"):
        return "MACHO64_BE"

    if data[:4] in (
        b"bvx1", b"bvx2", b"bvxn", b"bvx-"
    ):
        return "LZFSE"

    if data.startswith(b"complzss"):
        return "LZSS"

    if data.startswith(b"AEA1"):
        return "AEA"

    return "RAW_OR_UNRESOLVED"

def main():
    root = Path(sys.argv[1]).resolve()
    output = Path(sys.argv[2]).resolve()
    report = Path(sys.argv[3])

    if output == root or root in output.parents:
        raise ValueError("Output must be outside Original")

    names = [
        "Firmware/all_flash/LLB.j615.RELEASE.im4p",
        "Firmware/all_flash/iBoot.j615.RELEASE.im4p",
        "Firmware/all_flash/iBootData.j615.RELEASE.im4p",
        "Firmware/all_flash/DeviceTree.j615ap.im4p",
        "Firmware/sptm.t8122.release.im4p",
        "Firmware/txm.macosx.release.im4p",
        "kernelcache.release.mac15g"
    ]

    inventory = []

    for name in names:
        source = root / name
        original = source.read_bytes()

        kind, description, payload, extra = parse_im4p(original)

        target = output / (name + ".payload")
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(payload)

        assert target.read_bytes() == payload

        entry = {
            "source": name,
            "source_sha256": sha256(original),
            "type": kind,
            "description": description,
            "payload": str(target),
            "payload_bytes": len(payload),
            "payload_sha256": sha256(payload),
            "format": identify(payload),
            "additional_der_fields": len(extra),
            "header_hex": payload[:64].hex(),
            "execution_authorized": False
        }

        if entry["format"] == "LZFSE" and shutil.which("lzfse"):
            decoded = target.with_suffix(".decoded")
            temporary = decoded.with_suffix(".tmp")

            result = subprocess.run([
                "lzfse", "-decode",
                "-i", str(target),
                "-o", str(temporary)
            ], capture_output=True)

            if result.returncode == 0 and temporary.is_file():
                content = temporary.read_bytes()

                if content:
                    temporary.replace(decoded)

                    entry["decoded"] = str(decoded)
                    entry["decoded_bytes"] = len(content)
                    entry["decoded_sha256"] = sha256(content)
                    entry["decoded_format"] = identify(content)

            if temporary.exists():
                temporary.unlink()

        assert sha256(source.read_bytes()) == entry["source_sha256"]

        inventory.append(entry)

        print(
            f"IM4P={kind} "
            f"BYTES={len(payload)} "
            f"FORMAT={entry['format']} "
            f"EXTRA_FIELDS={len(extra)}"
        )

        print(f"  HEADER={payload[:32].hex()}")

        if "decoded" in entry:
            print(
                f"  DECODED_BYTES={entry['decoded_bytes']} "
                f"FORMAT={entry['decoded_format']}"
            )

    report.write_text(json.dumps(inventory, indent=2) + "\n")

    print(f"FIRMWARE_PAYLOADS_EXTRACTED={len(inventory)}")
    print("FIRMWARE_ORIGINAL_INTEGRITY=PASS")
    print("FIRMWARE_IM4P_EXTRACTION=PASS")

if __name__ == "__main__":
    main()
