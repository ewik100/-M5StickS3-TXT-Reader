#!/usr/bin/env python3
"""Package StickS3 app-only and full-flash images from PlatformIO outputs."""
from __future__ import annotations

import argparse
import shutil
import zipfile
from pathlib import Path

VERSION = "1.1.0"
FLASH_SIZE = 8 * 1024 * 1024
OFFSETS = {
    "bootloader.bin": 0x0000,
    "partitions.bin": 0x8000,
    "firmware.bin": 0x10000,
}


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

    firmware = sources["firmware.bin"].read_bytes()
    if len(firmware) > 0x300000:
        raise SystemExit(f"App image is too large for the 3 MiB app partition: {len(firmware)} bytes")
    if not firmware or firmware[0] != 0xE9:
        raise SystemExit("firmware.bin does not have the expected ESP image magic byte 0xE9")

    image = bytearray(b"\xFF") * FLASH_SIZE
    for name, offset in OFFSETS.items():
        data = sources[name].read_bytes()
        end = offset + len(data)
        if end > FLASH_SIZE:
            raise SystemExit(f"{name} extends past 8 MiB flash")
        image[offset:end] = data
        shutil.copy2(sources[name], out_dir / name)

    full_name = f"M5StickS3-TXT-Reader-v{VERSION}-full-8MB.bin"
    app_name = f"M5StickS3-TXT-Reader-v{VERSION}-M5Launcher.bin"
    (out_dir / full_name).write_bytes(image)
    shutil.copy2(sources["firmware.bin"], out_dir / app_name)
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

    archive = out_dir / f"M5StickS3-TXT-Reader-v{VERSION}.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for path in sorted(out_dir.iterdir()):
            if path.is_file() and path != archive:
                zf.write(path, arcname=path.name)

    print(f"Created {out_dir / full_name} ({FLASH_SIZE} bytes)")
    print(f"Created {out_dir / app_name} ({len(firmware)} bytes)")
    print(f"Created {archive}")


if __name__ == "__main__":
    main()
