#!/usr/bin/env python3
"""
ARM64 Mach-O post-link binary patcher for Unity 2022.3.62f3 iOS.

Resolves SerializedFile::ReadMetadata<false> and SerializedFile::ReadMetadata<true>
via nm / xcrun nm / llvm-nm, translates their virtual addresses using the Mach-O
64-bit LC_SEGMENT_64 table, and replaces the target-platform mismatch branches
(+0xd4: 41390054 -> 1f2003d5 NOP, +0xdc: 213b0054 -> 1f2003d5 NOP) so Unity
loads iOS-repacked game assets cleanly alongside il2cpp metadata.
"""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Tuple

MH_MAGIC_64 = 0xFEEDFACF
LC_SEGMENT_64 = 0x19
ARM64_NOP = b"\x1F\x20\x03\xD5"

EXPECTED_PATCHES = (
    ("SerializedFile12ReadMetadataILb0EEE", 0xD4, b"\x41\x39\x00\x54", "ReadMetadata<false>"),
    ("SerializedFile12ReadMetadataILb1EEE", 0xDC, b"\x21\x3B\x00\x54", "ReadMetadata<true>"),
)


def parse_macho_segments_64(bin_path: Path) -> List[Tuple[str, int, int, int]]:
    """Return list of (segname, vmaddr, vmsize, fileoff) from a 64-bit Mach-O."""
    data = bin_path.read_bytes()
    if len(data) < 32:
        raise RuntimeError(f"File too small for Mach-O 64 header: {bin_path}")

    magic, _cputype, _cpusubtype, _filetype, ncmds, _sizeofcmds, _flags, _reserved = struct.unpack_from(
        "<IIIIIIII", data, 0
    )
    if magic != MH_MAGIC_64:
        raise RuntimeError(f"Unsupported Mach-O magic 0x{magic:08x} in {bin_path} (expected 0x{MH_MAGIC_64:08x})")

    segments: List[Tuple[str, int, int, int]] = []
    offset = 32
    for _ in range(ncmds):
        if offset + 8 > len(data):
            break
        cmd, cmdsize = struct.unpack_from("<II", data, offset)
        if cmd == LC_SEGMENT_64 and cmdsize >= 56:
            raw_name = data[offset + 8 : offset + 24]
            segname = raw_name.split(b"\x00", 1)[0].decode("ascii", errors="replace")
            vmaddr, vmsize, fileoff, _filesize = struct.unpack_from("<QQQQ", data, offset + 24)
            segments.append((segname, vmaddr, vmsize, fileoff))
        offset += cmdsize

    if not segments:
        raise RuntimeError(f"No LC_SEGMENT_64 commands found in {bin_path}")
    return segments


def va_to_fileoff(va: int, segments: List[Tuple[str, int, int, int]]) -> int:
    for segname, vmaddr, vmsize, fileoff in segments:
        if vmaddr <= va < vmaddr + vmsize:
            return fileoff + (va - vmaddr)
    raise RuntimeError(f"Virtual address {hex(va)} is outside all LC_SEGMENT_64 ranges: {segments}")


def resolve_symbols(bin_path: Path) -> Dict[str, int]:
    candidates = [
        ["xcrun", "nm", "-n", str(bin_path)],
        ["llvm-nm", "-n", str(bin_path)],
        ["nm", "-n", str(bin_path)],
    ]
    last_err = ""
    stdout_text = ""
    for cmd in candidates:
        exe = shutil.which(cmd[0])
        if not exe:
            continue
        proc = subprocess.run(cmd, capture_output=True, text=True)
        if proc.returncode == 0 and proc.stdout:
            stdout_text = proc.stdout
            break
        last_err = proc.stderr.strip()

    if not stdout_text:
        raise RuntimeError(f"Unable to inspect Mach-O symbols with nm/llvm-nm: {last_err}")

    found: Dict[str, int] = {}
    for line in stdout_text.splitlines():
        parts = line.split()
        if len(parts) < 3:
            continue
        addr_str, _symtype, sym_name = parts[0], parts[1], parts[2]
        for target_sub, _off, _exp, _label in EXPECTED_PATCHES:
            if target_sub in sym_name and target_sub not in found:
                try:
                    found[target_sub] = int(addr_str, 16)
                except ValueError:
                    pass

    missing = [sub for sub, _, _, _ in EXPECTED_PATCHES if sub not in found]
    if missing:
        raise RuntimeError(f"Required IL2CPP/Unity symbols missing in {bin_path}: {missing}")
    return found


def patch_macho_binary(bin_path: Path) -> None:
    segments = parse_macho_segments_64(bin_path)
    symbols = resolve_symbols(bin_path)

    with bin_path.open("r+b") as f:
        for sym_sub, delta, expected, label in EXPECTED_PATCHES:
            va = symbols[sym_sub] + delta
            foff = va_to_fileoff(va, segments)
            f.seek(foff)
            cur = f.read(4)
            if cur == ARM64_NOP:
                print(f"[macho] {label} @ VA {hex(va)} (file {hex(foff)}): already NOP (1f2003d5)")
            elif cur == expected:
                f.seek(foff)
                f.write(ARM64_NOP)
                f.flush()
                f.seek(foff)
                verify = f.read(4)
                if verify != ARM64_NOP:
                    raise RuntimeError(f"Write verification failed at {hex(foff)}")
                print(
                    f"[macho] Patched {label} @ VA {hex(va)} (file {hex(foff)}): "
                    f"{cur.hex()} -> {verify.hex()} (NOP)"
                )
            else:
                raise RuntimeError(
                    f"Unexpected instruction at {label} VA {hex(va)} (file {hex(foff)}): "
                    f"got {cur.hex()}, expected {expected.hex()}"
                )


def main() -> int:
    parser = argparse.ArgumentParser(description="Patch Unity iOS ARM64 Mach-O SerializedFile checks.")
    parser.add_argument("--binary", type=Path, required=True, help="Path to linked CasualtiesUnknown Mach-O binary")
    args = parser.parse_args()

    bin_path = args.binary.resolve()
    if not bin_path.is_file():
        print(f"ERROR: Mach-O binary not found: {bin_path}", file=sys.stderr)
        return 1

    patch_macho_binary(bin_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
