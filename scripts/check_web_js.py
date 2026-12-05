#!/usr/bin/env python3
"""Check JavaScript embedded in the C++ web UI using Node's parser."""
from __future__ import annotations

import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def main() -> None:
    source_path = Path(sys.argv[1] if len(sys.argv) > 1 else "src/web.cpp")
    source = source_path.read_text(encoding="utf-8")
    match = re.search(r"<script>\\s*(.*?)\\s*</script>", source, flags=re.DOTALL)
    if not match:
        raise SystemExit(f"No embedded <script> block found in {source_path}")

    node = shutil.which("node")
    if not node:
        raise SystemExit("Node.js is required for the embedded JavaScript syntax check")

    with tempfile.NamedTemporaryFile("w", suffix=".js", encoding="utf-8", delete=False) as temp:
        temp.write(match.group(1))
        temp_path = Path(temp.name)
    try:
        result = subprocess.run([node, "--check", str(temp_path)], text=True, capture_output=True)
        if result.returncode:
            sys.stderr.write(result.stdout)
            sys.stderr.write(result.stderr)
            raise SystemExit(result.returncode)
    finally:
        temp_path.unlink(missing_ok=True)

    print(f"Embedded JavaScript syntax OK: {source_path}")


if __name__ == "__main__":
    main()
