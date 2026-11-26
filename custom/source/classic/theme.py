from pathlib import Path
import re
import sys


def update_version(root, version):
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+(?:-[a-z0-9.]+)?", version):
        raise SystemExit(f"Invalid Classic version: {version!r}")
    path = root / "usr/resource/product_config.ini"
    data = path.read_bytes()
    old = "<version>V2.3</version>".encode("utf-16-le")
    new = f"<version>V2.3 C{version}</version>".encode("utf-16-le")
    assert data.startswith(b"\xff\xfe") and data.count(old) == 1
    path.write_bytes(data.replace(old, new))


if __name__ == "__main__":
    update_version(Path(sys.argv[1]), sys.argv[2])
