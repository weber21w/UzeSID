#!/usr/bin/env python3
"""Expand the compact bundled UzeSID database seed.

This is an asset-expansion step only.  It does not compile or execute UzeSID,
and it contains no host emulation or Uzebox kernel stubs.
"""
from __future__ import annotations

import argparse
import gzip
import hashlib
import os
import shutil
import tempfile
from pathlib import Path

EXPECTED_SIZE = 135_781_888
EXPECTED_SHA256 = "acf18d7066b28937b60891fc1e0e13ec8a64d05028c66e3c9ee0e157671eeee8"


def expand(seed: Path, output: Path) -> None:
    seed = seed.resolve()
    output = output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)

    fd, temp_name = tempfile.mkstemp(prefix=output.name + ".", suffix=".tmp", dir=output.parent)
    os.close(fd)
    temp = Path(temp_name)
    digest = hashlib.sha256()
    size = 0
    try:
        with gzip.open(seed, "rb") as src, temp.open("wb") as dst:
            while True:
                block = src.read(1024 * 1024)
                if not block:
                    break
                dst.write(block)
                digest.update(block)
                size += len(block)

        sha256 = digest.hexdigest()
        if size != EXPECTED_SIZE:
            raise SystemExit(
                f"ERROR: expanded database size is {size:,} bytes; expected {EXPECTED_SIZE:,}"
            )
        if sha256 != EXPECTED_SHA256:
            raise SystemExit(
                "ERROR: expanded database SHA-256 mismatch; seed is not the bundled release database"
            )

        with temp.open("rb") as check:
            if check.read(4) != b"LIDX":
                raise SystemExit("ERROR: expanded database does not begin with an LIDX header")

        os.replace(temp, output)
        print(
            f"Expanded database: {seed.name} -> {output.name} "
            f"({size:,} bytes, SHA-256 {sha256[:16]}...)"
        )
    finally:
        try:
            temp.unlink()
        except FileNotFoundError:
            pass


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("seed", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    expand(args.seed, args.output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
