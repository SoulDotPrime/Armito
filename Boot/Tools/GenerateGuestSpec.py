from pathlib import Path
import hashlib
import plistlib
import json
import sys

root = Path(sys.argv[1]).resolve()
output = Path(sys.argv[2])
report = Path(sys.argv[3])

original = root / "Original"
metadata = root / "Metadata"

manifest_path = original / "BuildManifest.plist"
inventory_path = metadata / "FirmwareInventory.json"

manifest = plistlib.loads(manifest_path.read_bytes())
inventory = json.loads(inventory_path.read_text())

version = manifest["ProductVersion"]
build = manifest["ProductBuildVersion"]

assert version == "26.5.1", version
assert build == "25F80", build

def number(value):
    if isinstance(value, str):
        return int(value, 0)
    return int(value)

identities = [
    identity
    for identity in manifest["BuildIdentities"]
    if identity.get("Info", {}).get(
        "DeviceClass", ""
    ).lower() == "j615ap"
    and number(identity.get("ApChipID", 0)) == 0x8122
]

assert identities, "J615AP/T8122 identity not found"

if isinstance(inventory, dict):
    candidates = [
        value for value in inventory.values()
        if isinstance(value, list)
        and value
        and isinstance(value[0], dict)
        and "sha256" in value[0]
    ]

    assert len(candidates) == 1, \
        "Unrecognized inventory structure"

    inventory = candidates[0]

assert isinstance(inventory, list)
assert inventory

files = {}

for record in inventory:

    relative = record["path"]
    path = (original / relative).resolve()

    assert path.is_relative_to(original.resolve())
    assert path.is_file(), relative

    digest = hashlib.sha256()

    with path.open("rb") as stream:
        while block := stream.read(8 * 1024 * 1024):
            digest.update(block)

    actual = digest.hexdigest()

    assert actual.lower() == \
        record["sha256"].lower(), relative

    files[relative] = {
        "bytes": path.stat().st_size,
        "sha256": actual
    }

    print("INTEGRITY=PASS", relative)

required = {
    "LLB": "LLB.j615.RELEASE.im4p",
    "IBOOT": "iBoot.j615.RELEASE.im4p",
    "DEVICETREE": "DeviceTree.j615ap.im4p",
    "SPTM": "sptm.t8122.release.im4p",
    "TXM": "txm.macosx.release.im4p",
    "KERNEL": "kernelcache.release.mac15g",
    "AGX": "armfw_g15g.im4p",
    "ANE": "h15_ane_fw_themis_j51y.im4p",
    "ANS": "ansf.t8122.release.im4p",
    "DCP": "t8122dcp.im4p",
    "SEP": "sep-firmware.j615.RELEASE.im4p"
}

components = {}

for key, filename in required.items():

    matches = [
        path for path in files
        if Path(path).name == filename
    ]

    assert len(matches) == 1, (key, matches)

    path = matches[0]

    components[key] = {
        "path": path,
        **files[path]
    }

    print("GUEST_COMPONENT=" + key, path)

lines = [
    "#ifndef ARMITO_GUEST_SPEC_GENERATED_H",
    "#define ARMITO_GUEST_SPEC_GENERATED_H",
    "",
    "/* Generated from verified local firmware inventory. */",
    f'#define GUEST_MACOS_VERSION "{version}"',
    f'#define GUEST_MACOS_BUILD "{build}"',
    '#define GUEST_DEVICE_CLASS "j615ap"',
    '#define GUEST_SOC_NAME "T8122"',
    '#define GUEST_SOC_ID 0x8122u',
    f'#define GUEST_IDENTITY_COUNT {len(identities)}u',
    f'#define GUEST_FIRMWARE_COUNT {len(files)}u',
    f'#define GUEST_FIRMWARE_BYTES '
    f'{sum(f["bytes"] for f in files.values())}ULL',
    ""
]

for key, item in components.items():

    lines.extend([
        f'#define GUEST_{key}_PATH '
        + json.dumps(item["path"]),

        f'#define GUEST_{key}_BYTES '
        + str(item["bytes"]) + "ULL",

        f'#define GUEST_{key}_SHA256 '
        + json.dumps(item["sha256"])
    ])

lines.extend(["", "#endif", ""])

output.write_text("\n".join(lines))

report.write_text(json.dumps({
    "macos_version": version,
    "macos_build": build,
    "soc": "T8122",
    "soc_id": "0x8122",
    "device_class": "j615ap",
    "architecture_target": "ARM64e",
    "identity_count": len(identities),
    "firmware_count": len(files),
    "firmware_bytes": sum(
        f["bytes"] for f in files.values()
    ),
    "inventory_integrity": "PASS",
    "apple_signature_validation": "NOT_PERFORMED",
    "firmware_execution": "NOT_PERFORMED",
    "components": components
}, indent=2) + "\n")

print("GUEST_FIRMWARE_INTEGRITY=PASS")
print("GUEST_PROFILE_GENERATION=PASS")
