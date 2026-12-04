#!/usr/bin/env python3
"""Package and validate StickS3 app-only and full-flash images."""
from __future__ import annotations

import argparse
import hashlib
import shutil
import zipfile
from pathlib import Path

VERSION = "1.5.0"
FLASH_SIZE = 8 * 1024 * 1024
APP_PARTITION_SIZE = 3 * 1024 * 1024
OFFSETS = {
    "bootloader.bin": 0x0000,
    "partitions.bin": 0x8000,
    "firmware.bin": 0x10000,
}


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--build-dir", default=".pio/build/m5stack-sticks3")
    parser.add_argument("--out-dir", default="dist")
    args = parser.parse_args()

    build_dir = Path(args.build_dir)
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    sources = {name: build_dir / name for name in OFFSETS}
    missing = [str(path) for path in sources.values() if not path.is_file()]
    if missing:
        raise SystemExit("Missing build outputs:\n" + "\n".join(missing))

    data = {name: path.read_bytes() for name, path in sources.items()}
    for name, blob in data.items():
        if not blob:
            raise SystemExit(f"{name} is empty")
    if data["bootloader.bin"][0] != 0xE9:
        raise SystemExit("bootloader.bin does not have the expected ESP image magic byte 0xE9")
    if data["partitions.bin"][0] not in (0xAA, 0xEB):
        raise SystemExit("partitions.bin does not have the expected ESP partition-table magic")
    firmware = data["firmware.bin"]
    if firmware[0] != 0xE9:
        raise SystemExit("firmware.bin does not have the expected ESP image magic byte 0xE9")
    if len(firmware) > APP_PARTITION_SIZE:
        raise SystemExit(
            f"App image is too large for the 3 MiB app partition: {len(firmware)} bytes"
        )
    if len(data["bootloader.bin"]) > 0x8000:
        raise SystemExit("bootloader.bin overlaps the partition table at 0x8000")
    if len(data["partitions.bin"]) > 0x8000:
        raise SystemExit("partitions.bin is larger than its reserved 0x8000-byte region")

    image = bytearray(b"\xFF") * FLASH_SIZE
    for name, offset in OFFSETS.items():
        blob = data[name]
        end = offset + len(blob)
        if end > FLASH_SIZE:
            raise SystemExit(f"{name} extends past 8 MiB flash")
        image[offset:end] = blob
        shutil.copy2(sources[name], out_dir / name)

    full_name = f"M5StickS3-TXT-Reader-v{VERSION}-full-8MB.bin"
    app_name = f"M5StickS3-TXT-Reader-v{VERSION}-M5Launcher.bin"
    full_path = out_dir / full_name
    app_path = out_dir / app_name
    full_path.write_bytes(image)
    shutil.copy2(sources["firmware.bin"], app_path)

    if full_path.stat().st_size != FLASH_SIZE:
        raise SystemExit("Full flash image is not exactly 8 MiB")
    if app_path.read_bytes()[0] != 0xE9:
        raise SystemExit("Packaged M5Launcher image failed its ESP image check")

    (out_dir / "flash-layout.txt").write_text(
        f"M5StickS3 TXT Reader v{VERSION} — flash layout\n"
        "Target: ESP32-S3-PICO-1-N8R8 / 8 MiB Flash\n"
        f"M5Launcher app image: {app_name} (application partition image; install from Launcher).\n"
        f"Full image: write {full_name} at offset 0x000000.\n"
        "Separate files: bootloader.bin @ 0x000000; partitions.bin @ 0x008000; "
        f"{app_name} @ 0x010000 when using a manual multi-file flash.\n"
        "Do not flash the M5Launcher app image at offset zero.\n",
        encoding="utf-8",
    )

    checksums = out_dir / "SHA256SUMS.txt"
    checksums.write_text(
        "".join(f"{sha256(path)}  {path.name}\n" for path in (app_path, full_path)),
        encoding="ascii",
    )

    archive = out_dir / f"M5StickS3-TXT-Reader-v{VERSION}.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for path in sorted(out_dir.iterdir()):
            if path.is_file() and path != archive:
                zf.write(path, arcname=path.name)

    with zipfile.ZipFile(archive, "r") as zf:
        bad_member = zf.testzip()
        if bad_member:
            raise SystemExit(f"Archive integrity check failed for {bad_member}")

    print(f"Validated app image: {app_path} ({app_path.stat().st_size} bytes)")
    print(f"Validated full image: {full_path} ({full_path.stat().st_size} bytes)")
    print(f"Created checksums: {checksums}")
    print(f"Created archive: {archive}")


if __name__ == "__main__":
    main()
