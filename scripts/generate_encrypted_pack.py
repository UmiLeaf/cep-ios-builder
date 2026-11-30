#!/usr/bin/env python3
"""
Maintainer packager for cep-ios-builder.

Generates:
  1. patches/locale_mobile_overrides.json
     Compact JSON diff mapping PC Lang/EN.json and Lang/ru-RU.json keys to
     their mobile UI wording overrides.
  2. patches/managed_ios_pack.enc
     Zlib-compressed archive containing:
       - custom_dlls: the adapted/rebuilt mobile assemblies that differ from
         vanilla Unity iOS Support and vanilla Steam Managed DLLs
       - steam_managed_files: filenames copied verbatim from the user's
         legitimate Steam PC Managed/ directory
       - ios_support_dll_map: filename -> relative path inside official
         Unity 2022.3.62f3 iOS Support (downloaded directly from Unity CDN)
       - manifest_sha256: SHA-256 verification table for all 118 Managed DLLs

The archive is encrypted with PBKDF2-HMAC-SHA256 (200,000 iterations) +
BLAKE2b stream cipher + HMAC-SHA256 using key material derived exclusively
from the raw SHA-256 digests of 4 unmodified Valve-signed / Unity Steam PC
binaries:
  1. CasualtiesUnknown_Data/Plugins/x86_64/steam_api64.dll
  2. CasualtiesUnknown_Data/Managed/com.rlabrecque.steamworks.net.dll
  3. CasualtiesUnknown.exe
  4. UnityPlayer.dll
"""

from __future__ import annotations

import argparse
import hashlib
import hmac
import io
import json
import os
import secrets
import struct
import zipfile
import zlib
from pathlib import Path
from typing import Dict, Tuple

MAGIC = b"CEPPACK1"
PBKDF2_ITERS = 200_000
KEY_BINARIES = (
    "CasualtiesUnknown_Data/Plugins/x86_64/steam_api64.dll",
    "CasualtiesUnknown_Data/Managed/com.rlabrecque.steamworks.net.dll",
    "CasualtiesUnknown.exe",
    "UnityPlayer.dll",
)


def sha256_bytes(path: Path) -> bytes:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.digest()


def derive_keys(pc_dir: Path, salt: bytes) -> Tuple[bytes, bytes]:
    parts = []
    for rel in KEY_BINARIES:
        p = pc_dir / rel
        if not p.is_file():
            raise FileNotFoundError(f"Missing official Steam binary for key derivation: {p}")
        parts.append(sha256_bytes(p))
    key_material = b"".join(parts)
    master = hashlib.pbkdf2_hmac("sha256", key_material, salt, PBKDF2_ITERS, dklen=64)
    return master[:32], master[32:]


def blake2b_keystream(enc_key: bytes, nonce: bytes, length: int) -> bytes:
    out = bytearray()
    counter = 0
    while len(out) < length:
        block = hashlib.blake2b(
            struct.pack("<Q", counter),
            key=enc_key,
            person=b"CEP_IOS1",
            salt=nonce,
            digest_size=64,
        ).digest()
        out.extend(block)
        counter += 1
    return bytes(out[:length])


def encrypt_blob(plaintext: bytes, pc_dir: Path) -> bytes:
    salt = secrets.token_bytes(16)
    nonce = secrets.token_bytes(16)
    enc_key, mac_key = derive_keys(pc_dir, salt)
    header = MAGIC + salt + nonce
    ks = blake2b_keystream(enc_key, nonce, len(plaintext))
    ciphertext = bytes(a ^ b for a, b in zip(plaintext, ks))
    tag = hmac.new(mac_key, header + ciphertext, hashlib.sha256).digest()
    return header + ciphertext + tag


def build_locale_overrides(pc_data_dir: Path, ios_data_dir: Path, out_path: Path) -> None:
    overrides: Dict[str, dict] = {}
    for lang_file in ("EN.json", "ru-RU.json", "zh-CN.json"):
        pc_path = pc_data_dir / "Lang" / lang_file
        ios_path = ios_data_dir / "Lang" / lang_file
        if not pc_path.is_file() or not ios_path.is_file():
            continue
        pc_obj = json.loads(pc_path.read_text(encoding="utf-8"))
        ios_obj = json.loads(ios_path.read_text(encoding="utf-8"))
        diff = _diff_json_dict(pc_obj, ios_obj)
        if diff:
            overrides[lang_file] = diff
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(overrides, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    total_keys = sum(_count_leaf_keys(v) for v in overrides.values())
    print(f"[pack] Wrote {out_path} ({len(overrides)} locale files, {total_keys} key overrides)")


def _diff_json_dict(pc_val: dict, ios_val: dict) -> dict:
    delta = {}
    for k, v in ios_val.items():
        if k not in pc_val:
            delta[k] = v
        elif isinstance(v, dict) and isinstance(pc_val[k], dict):
            sub = _diff_json_dict(pc_val[k], v)
            if sub:
                delta[k] = sub
        elif v != pc_val[k]:
            delta[k] = v
    return delta


def _count_leaf_keys(node) -> int:
    if isinstance(node, dict):
        return sum(_count_leaf_keys(v) for v in node.values())
    return 1


def build_managed_pack(
    pc_dir: Path,
    unified_managed_dir: Path,
    ios_support_dir: Path,
    out_path: Path,
) -> None:
    support_by_sha: Dict[str, str] = {}
    for root, _, files in os.walk(ios_support_dir):
        for fn in files:
            if fn.endswith(".dll"):
                full = Path(root) / fn
                h = sha256_bytes(full).hex()
                support_by_sha.setdefault(h, os.path.relpath(full, ios_support_dir).replace("\\", "/"))

    steam_managed_dir = pc_dir / "CasualtiesUnknown_Data" / "Managed"
    steam_by_sha: Dict[str, str] = {}
    for p in steam_managed_dir.glob("*.dll"):
        steam_by_sha[sha256_bytes(p).hex()] = p.name

    ios_support_dll_map: Dict[str, str] = {}
    steam_managed_files: list[str] = []
    manifest_sha256: Dict[str, str] = {}
    custom_dlls: list[Path] = []

    for dll in sorted(unified_managed_dir.glob("*.dll")):
        h = sha256_bytes(dll).hex()
        manifest_sha256[dll.name] = h
        if h in support_by_sha:
            ios_support_dll_map[dll.name] = support_by_sha[h]
        elif h in steam_by_sha and steam_by_sha[h] == dll.name:
            steam_managed_files.append(dll.name)
        else:
            custom_dlls.append(dll)

    metadata = {
        "format": "CEP_IOS_MANAGED_V1",
        "unity_version": "2022.3.62f3",
        "total_dlls": len(manifest_sha256),
        "ios_support_dll_map": ios_support_dll_map,
        "steam_managed_files": steam_managed_files,
        "custom_dll_names": [p.name for p in custom_dlls],
        "manifest_sha256": manifest_sha256,
    }

    zip_buf = io.BytesIO()
    with zipfile.ZipFile(zip_buf, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        zf.writestr("manifest.json", json.dumps(metadata, indent=2, sort_keys=True))
        for dll in custom_dlls:
            zf.write(dll, arcname=f"custom/{dll.name}")

    compressed = zlib.compress(zip_buf.getvalue(), level=9)
    encrypted = encrypt_blob(compressed, pc_dir)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(encrypted)

    print(
        f"[pack] Built {out_path} ({len(encrypted):,} bytes):\n"
        f"       Unity iOS Support refs: {len(ios_support_dll_map)}\n"
        f"       Steam Managed refs    : {len(steam_managed_files)}\n"
        f"       Encrypted custom DLLs : {len(custom_dlls)}\n"
        f"       Total manifest DLLs   : {len(manifest_sha256)}"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate encrypted mobile patch pack and locale diff.")
    parser.add_argument("--pc-dir", type=Path, default=Path("/mnt/data/workspaces/scav_pc_run/Casualties Unknown"))
    parser.add_argument("--ios-app-dir", type=Path, default=Path("/mnt/data/workspaces/scav_ios_port/clean_ipa_stage/Payload/CasualtiesUnknown.app"))
    parser.add_argument("--unified-managed", type=Path, default=Path("/mnt/data/workspaces/scav_ios_port/ios_build_stage/managed/unified"))
    parser.add_argument("--ios-support", type=Path, default=Path("/mnt/data/workspaces/scav_ios_port/tools/unity_ios_support"))
    parser.add_argument("--repo-root", type=Path, default=Path(__file__).resolve().parent.parent)
    args = parser.parse_args()

    build_locale_overrides(
        args.pc_dir / "CasualtiesUnknown_Data",
        args.ios_app_dir / "Data",
        args.repo_root / "patches" / "locale_mobile_overrides.json",
    )
    build_managed_pack(
        args.pc_dir,
        args.unified_managed,
        args.ios_support,
        args.repo_root / "patches" / "managed_ios_pack.enc",
    )


if __name__ == "__main__":
    main()
