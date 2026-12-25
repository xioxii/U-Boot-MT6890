#!/usr/bin/env python3
"""Prepare an isolated MT6890 CPE ATF source tree from the pinned vendor baseline.

Usage:
    prepare-cpe-atf.py VENDOR_ATF PACKAGE_DIR BUILD_DIR

The reviewed vendor source is never modified in place. The output source tree
is staged at BUILD_DIR/source after verifying the baseline manifests, copying
the source without .git, applying only the reviewed
0005-mt6890-cpe-emi-rng.patch, and verifying the resulting patched manifest.
BUILD_DIR/out is cleared so every build starts from a clean output directory.
No signing keys are read, copied, created, or modified.
"""

from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) != 4:
        raise SystemExit(
            "usage: prepare-cpe-atf.py VENDOR_ATF PACKAGE_DIR BUILD_DIR"
        )

    vendor, package, build = (Path(p).resolve() for p in sys.argv[1:])
    if not vendor.is_dir():
        raise SystemExit(f"invalid vendor ATF source directory: {vendor}")
    if not package.is_dir():
        raise SystemExit(f"invalid ATF package directory: {package}")
    if build == Path("/") or build.is_relative_to(vendor) or build.is_relative_to(package):
        raise SystemExit(f"refusing unsafe ATF build directory: {build}")

    build.mkdir(parents=True, exist_ok=True)
    if not build.is_dir():
        raise SystemExit(f"ATF build path is not a directory: {build}")

    fixes = package / "source-fixes"
    subprocess.run(
        ["sh", str(package / "verify-mpu-source.sh"), str(vendor), str(package)],
        check=True,
    )
    subprocess.run(
        ["sha256sum", "--strict", "-c", str(fixes / "cpe-atf-base.sha256")],
        cwd=vendor,
        check=True,
    )

    for path in vendor.rglob("*"):
        if path.is_symlink():
            target = os.readlink(path)
            if os.path.isabs(target) or not path.resolve().is_relative_to(vendor):
                raise SystemExit(f"external vendor source symlink: {path}")
        elif not (path.is_dir() or path.is_file()):
            raise SystemExit(f"special vendor source file: {path}")

    with tempfile.TemporaryDirectory(prefix=".atf-stage-", dir=build) as tmp:
        staged = Path(tmp) / "source"
        shutil.copytree(
            vendor,
            staged,
            symlinks=True,
            ignore=shutil.ignore_patterns(".git"),
        )
        with (fixes / "0005-mt6890-cpe-emi-rng.patch").open("rb") as patch_file:
            subprocess.run(
                ["patch", "--batch", "--forward", "--fuzz=0", "-p1"],
                cwd=staged,
                stdin=patch_file,
                check=True,
            )
        subprocess.run(
            ["sha256sum", "--strict", "-c", str(fixes / "cpe-atf-source.sha256")],
            cwd=staged,
            check=True,
        )

        for name in ("source", "out"):
            target = build / name
            if target.is_symlink() or (target.exists() and not target.is_dir()):
                raise SystemExit(f"invalid generated ATF path: {target}")
            if target.exists():
                shutil.rmtree(target)
        staged.rename(build / "source")

    print("MT6890_CPE_ATF_SOURCE_READY")


if __name__ == "__main__":
    main()
