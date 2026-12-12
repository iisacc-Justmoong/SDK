#!/usr/bin/env python3
"""Pass an initialized Windows x64 SDK environment to iiSDKBuilder.

The source manifest remains unchanged. A uniquely named manifest beside it
preserves relative paths and is removed after the child exits. The helper does
not install, launch, or update an application.
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def main() -> int:
    """Build the selected product using the caller's explicit target prefixes."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path, help="Product Windows iiSDKBuilder manifest")
    parser.add_argument("--builder", help="Path to iisdk-builder.exe (default: PATH)")
    args = parser.parse_args()

    if os.name != "nt":
        parser.error("Run this helper on Windows in an initialized x64 MSVC environment")
    arch = os.environ.get("VSCMD_ARG_TGT_ARCH", "").lower()
    if arch and arch not in {"x64", "amd64"}:
        parser.error("The initialized MSVC target must be x64")
    for command in ("cl.exe", "cmake.exe", "ninja.exe"):
        if not shutil.which(command):
            parser.error(f"{command} is not on PATH; initialize the x64 development environment")
    builder = args.builder or shutil.which("iisdk-builder.exe")
    if not builder:
        parser.error("Set --builder or add the installed iisdk-builder.exe to PATH")

    manifest_path = args.manifest.resolve(strict=True)
    with manifest_path.open(encoding="utf-8-sig") as source:
        manifest = json.load(source)
    kits = manifest.get("kits", [])
    if len(kits) != 1 or kits[0].get("platform") != "windows":
        parser.error("The manifest must select exactly one Windows kit")

    prefixes = []
    for item in os.environ.get("CMAKE_PREFIX_PATH", "").split(os.pathsep):
        if not item:
            continue
        prefix = Path(item)
        if not prefix.is_absolute():
            parser.error(f"CMAKE_PREFIX_PATH entries must be absolute: {item}")
        prefixes.append(prefix.as_posix())
    if not prefixes:
        parser.error("CMAKE_PREFIX_PATH must list the Windows x64 Qt and SDK installation prefixes")

    kit = kits[0]
    kit["prefixes"] = prefixes
    environment = kit.setdefault("environment", {})
    # iiSDKBuilder clears inherited pkg-config search paths before invoking
    # CMake. Only the caller's target paths are restored for the selected kit.
    for key in ("PKG_CONFIG_PATH", "PKG_CONFIG_LIBDIR"):
        if os.environ.get(key):
            environment[key] = os.environ[key]
    cache = kit.setdefault("cache", {})
    cache["CMAKE_PROJECT_INCLUDE"] = (Path(__file__).resolve().parent / "WindowsMsvcPrefix.cmake").as_posix()
    vcpkg_root = os.environ.get("VCPKG_ROOT")
    if vcpkg_root:
        toolchain = Path(vcpkg_root) / "scripts/buildsystems/vcpkg.cmake"
        if toolchain.is_file():
            kit["toolchain"] = toolchain.resolve().as_posix()
            cache["VCPKG_TARGET_TRIPLET"] = "x64-windows"

    temporary = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", suffix=".json", prefix=".windows-kit-",
            dir=manifest_path.parent, delete=False, newline="\n"
        ) as output:
            temporary = Path(output.name)
            json.dump(manifest, output, ensure_ascii=False, indent=2)
            output.write("\n")
        completed = subprocess.run([builder, "build", "--manifest", str(temporary), "--platform", "windows"], check=False)
        return completed.returncode
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(f"Windows application build: {error}", file=sys.stderr)
        raise SystemExit(1)
