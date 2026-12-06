#!/usr/bin/env python3

from pathlib import Path
import hashlib
import json
import plistlib
import re
import sys

root = Path(sys.argv[1])
metadata = Path(sys.argv[2])
checkpoint = Path(sys.argv[3])

pattern = re.compile(
    r"logo|applelogo|boot.?image|boot.?graphic|"
    r"display|framebuffer|dcp|iboot|llb|"
    r"devicetree|recoverymode|"
    r"battery(low|charging|full)|glyph",
    re.IGNORECASE
)

def digest(path):
    h = hashlib.sha256()

    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)

    return h.hexdigest()

def category(name):
    name = name.lower()

    if "logo" in name or "glyph" in name:
        return "GRAPHICS_RESOURCE_CANDIDATE"

    if "dcp" in name:
        return "DISPLAY_COPROCESSOR_CANDIDATE"

    if "devicetree" in name:
        return "PLATFORM_CONFIGURATION"

    if "iboot" in name or "llb" in name:
        return "BOOT_FIRMWARE"

    return "DISPLAY_RELATED_CANDIDATE"

files = []

for p in sorted(root.rglob("*")):
    if not p.is_file():
        continue

    relative = str(p.relative_to(root))

    if not pattern.search(relative):
        continue

    with p.open("rb") as f:
        header = f.read(64)

    entry = {
        "path": relative,
        "bytes": p.stat().st_size,
        "sha256": digest(p),
        "category": category(relative),
        "header_hex": header.hex()
    }

    files.append(entry)

    print(
        f"LOCAL_RESOURCE={relative}\n"
        f"  CATEGORY={entry['category']}\n"
        f"  BYTES={entry['bytes']}"
    )

manifests = sorted(set(
    list(root.rglob("BuildManifest.plist")) +
    list(metadata.rglob("BuildManifest.plist"))
))

if not manifests:
    raise SystemExit("BLOCKER=BUILDMANIFEST_NOT_FOUND")

components = []
identities = []

for manifest in manifests:

    with manifest.open("rb") as f:
        document = plistlib.load(f)

    for index, identity in enumerate(
        document.get("BuildIdentities", [])
    ):
        info = identity.get("Info", {})
        device = str(info.get("DeviceClass", "")).lower()

        if device != "j615ap":
            continue

        identity_info = {
            "index": index,
            "device": device,
            "variant": info.get("Variant", ""),
            "restore_behavior": info.get("RestoreBehavior", "")
        }

        identities.append(identity_info)

        print(
            f"\nIDENTITY={index} "
            f"DEVICE={device} "
            f"VARIANT={identity_info['variant']}"
        )

        for name, component in identity.get(
            "Manifest", {}
        ).items():

            if not isinstance(component, dict):
                continue

            component_info = component.get("Info", {})

            if not isinstance(component_info, dict):
                continue

            path = str(component_info.get("Path", ""))

            if not pattern.search(name + " " + path):
                continue

            present = bool(path) and (root / path).is_file()

            entry = {
                "identity": index,
                "component": name,
                "path": path,
                "present": present,
                "category": category(name + " " + path)
            }

            components.append(entry)

            print(
                f"  COMPONENT={name}\n"
                f"  PATH={path}\n"
                f"  PRESENT={'YES' if present else 'NO'}"
            )

assert identities, "No j615ap identities found"

missing = sorted({
    x["path"] for x in components
    if x["path"] and not x["present"]
})

report = {
    "target": "T8122/j615ap",
    "local_resources": files,
    "identities": identities,
    "manifest_components": components,
    "missing_resources": missing,
    "native_rendering_validated": False,
    "native_progress_validated": False,
    "synthetic_logo_allowed": False
}

(checkpoint / "BootGraphicsInventory.json").write_text(
    json.dumps(report, indent=2) + "\n"
)

(checkpoint / "MissingBootGraphicsResources.txt").write_text(
    "\n".join(missing) + ("\n" if missing else "")
)

print("\n========== GRAPHICS INVENTORY ==========")
print(f"LOCAL_GRAPHICS_CANDIDATES={len(files)}")
print(f"J615AP_IDENTITIES={len(identities)}")
print(f"MANIFEST_GRAPHICS_COMPONENTS={len(components)}")
print(f"MISSING_RESOURCE_PATHS={len(missing)}")

for path in missing:
    print(f"MISSING={path}")

print("APPLE_NATIVE_BOOT_GRAPHICS=REQUIRED")
print("APPLE_NATIVE_RENDERING=NOT_VALIDATED")
print("APPLE_NATIVE_PROGRESS=NOT_VALIDATED")
print("SYNTHETIC_LOGO_ALLOWED=NO")
print("BOOT_GRAPHICS_DISCOVERY=PASS")
