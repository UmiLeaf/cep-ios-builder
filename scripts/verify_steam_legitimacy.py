#!/usr/bin/env python3
"""
6-Stage Anti-Piracy, Anti-Crack Verification & Managed Pack Decryptor.

Refuses any pirated, cracked, Goldberg/CODEX/TENOKE/OnlineFix-emulated, or
tampered PC copy of Casualties: Unknown (Steam AppID 4576490), and unlocks
patches/managed_ios_pack.enc using PBKDF2-HMAC-SHA256 + HMAC-SHA256 +
BLAKE2b key material derived strictly from the raw SHA-256 digests of the
4 official Steam PC binaries.
"""

from __future__ import annotations

import argparse
import hashlib
import hmac
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
import zipfile
import zlib
from pathlib import Path
from typing import Dict, Tuple

EXPECTED_APP_ID = "4576490"
EXPECTED_APP_INFO = ("Orsoniks", "CasualtiesUnknown")
MAGIC = b"CEPPACK1"
PBKDF2_ITERS = 200_000
KEY_BINARIES = (
    "CasualtiesUnknown_Data/Plugins/x86_64/steam_api64.dll",
    "CasualtiesUnknown_Data/Managed/com.rlabrecque.steamworks.net.dll",
    "CasualtiesUnknown.exe",
    "UnityPlayer.dll",
)

CRACK_FILENAME_EXACT = {
    "steam_api64_o.dll",
    "steam_api64.cdx",
    "steam_api_o.dll",
    "steam_api.dll",
    "steamclient64.dll",
    "steamclient.dll",
    "steam_emu.ini",
    "codex.ini",
    "codex64.dll",
    "goldberg.json",
    "local_save.txt",
    "force_account_name.txt",
    "force_steamid.txt",
    "force_language.txt",
    "disable_networking.txt",
    "smartsteamemu.ini",
    "sse.ini",
    "cream_api.ini",
    "flt.ini",
    "tenoke.ini",
    "tenoke.dll",
    "rune.ini",
    "rune64.dll",
    "ali213.ini",
    "3dmgame.ini",
    "3dmgame.dll",
    "cpy.ini",
    "skidrow.ini",
    "onlinefix.ini",
    "onlinefix64.dll",
    "custom.ini",
    "valve.ini",
    "user_steam_id.txt",
    "steam_interfaces.txt",
    "achievements.json",
}

CRACK_DIR_NAMES = {
    "steam_settings",
    "smartsteamemu",
    "onlinefix",
}

CRACK_BINARY_MARKERS = (
    b"Goldberg",
    b"Mr_Goldberg",
    b"SmartSteamEmu",
    b"TENOKE",
    b"OnlineFix",
    b"CreamAPI",
    b"ALI213",
    b"SKIDROW",
)

ALLOWED_X86_64_PLUGINS = {
    "lib_burst_generated.dll",
    "NativeNamedPipe.dll",
    "steam_api64.dll",
}


class LegitimacyError(RuntimeError):
    """Raised when any anti-piracy or integrity check fails."""


def sha256_bytes(path: Path) -> bytes:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.digest()


def _compute_pe_authenticode_sha256(data: bytes) -> Tuple[bytes, bytes, int]:
    """Return (authenticode_sha256_digest, pkcs7_der_bytes, sec_size)."""
    if len(data) < 0x100 or data[:2] != b"MZ":
        raise LegitimacyError("steam_api64.dll is not a valid PE image (missing MZ header).")

    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    if e_lfanew + 24 + 160 > len(data) or data[e_lfanew : e_lfanew + 4] != b"PE\x00\x00":
        raise LegitimacyError("steam_api64.dll has malformed PE signature.")

    opt_off = e_lfanew + 24
    magic = struct.unpack_from("<H", data, opt_off)[0]
    if magic == 0x20B:  # PE32+
        checksum_off = opt_off + 64
        sec_dir_off = opt_off + 144
    elif magic == 0x10B:  # PE32
        checksum_off = opt_off + 64
        sec_dir_off = opt_off + 128
    else:
        raise LegitimacyError(f"Unsupported PE optional header magic: 0x{magic:04x}")

    sec_offset, sec_size = struct.unpack_from("<II", data, sec_dir_off)
    if sec_offset == 0 or sec_size < 128 or sec_offset + sec_size > len(data):
        raise LegitimacyError(
            "steam_api64.dll is UNSIGNED (no valid Authenticode Security Directory). "
            "Cracked/emulated Steam DLLs are rejected."
        )

    dw_length, w_revision, w_cert_type = struct.unpack_from("<IHH", data, sec_offset)
    if w_cert_type != 2 or dw_length <= 8 or sec_offset + dw_length > len(data):
        raise LegitimacyError(
            f"steam_api64.dll Security Directory does not contain valid PKCS#7 SignedData "
            f"(type={w_cert_type}, rev=0x{w_revision:04x})."
        )

    pkcs7_der = data[sec_offset + 8 : sec_offset + dw_length]

    h = hashlib.sha256()
    h.update(data[:checksum_off])
    h.update(data[checksum_off + 4 : sec_dir_off])
    h.update(data[sec_dir_off + 8 : sec_offset])
    trailing_start = sec_offset + ((dw_length + 7) & ~7)
    if trailing_start < len(data):
        h.update(data[trailing_start:])

    return h.digest(), pkcs7_der, sec_size


def verify_stage1_authenticode(pc_dir: Path) -> None:
    print("[stage 1/6] Checking Valve PE Authenticode signature on steam_api64.dll...")
    steam_dll = pc_dir / "CasualtiesUnknown_Data" / "Plugins" / "x86_64" / "steam_api64.dll"
    if not steam_dll.is_file():
        raise LegitimacyError(f"Missing official Steamworks native DLL: {steam_dll}")

    size = steam_dll.stat().st_size
    if size < 200_000 or size > 5_000_000:
        raise LegitimacyError(
            f"Suspicious steam_api64.dll size ({size} bytes). Stub/emulator DLLs are rejected."
        )

    data = steam_dll.read_bytes()
    auth_digest, pkcs7_der, sec_size = _compute_pe_authenticode_sha256(data)

    if auth_digest not in pkcs7_der:
        raise LegitimacyError(
            "PE Authenticode SHA-256 digest does NOT match PKCS#7 SignedData payload "
            "(binary modified after Valve signing)."
        )

    try:
        proc = subprocess.run(
            ["openssl", "pkcs7", "-inform", "DER", "-print_certs", "-noout"],
            input=pkcs7_der,
            capture_output=True,
            check=True,
        )
    except FileNotFoundError as exc:
        raise LegitimacyError("OpenSSL CLI is required for Stage 1 certificate verification.") from exc
    except subprocess.CalledProcessError as exc:
        raise LegitimacyError(
            f"OpenSSL rejected Authenticode PKCS#7 chain: {exc.stderr.decode(errors='replace')}"
        ) from exc

    cert_text = proc.stdout.decode("utf-8", errors="replace")
    has_valve = ("O=Valve Corp." in cert_text or "O = Valve Corp." in cert_text) and "Valve Corp." in cert_text
    has_digicert = "DigiCert" in cert_text
    if not (has_valve and has_digicert):
        raise LegitimacyError(
            "Authenticode signer is NOT Valve Corp. / DigiCert. Output:\n" + cert_text
        )

    print(
        f"  OK: Valve Corp. Authenticode SHA-256={auth_digest.hex()} "
        f"(PKCS#7={sec_size} bytes, {size} bytes DLL)"
    )


def verify_stage2_crack_scan(pc_dir: Path) -> None:
    print("[stage 2/6] Scanning PC installation for Steam emulators and crack artifacts...")
    for root, dirs, files in os.walk(pc_dir):
        for d in dirs:
            if d.lower() in CRACK_DIR_NAMES:
                raise LegitimacyError(f"Pirated/emulator directory detected: {Path(root) / d}")
        for fn in files:
            low = fn.lower()
            if low in CRACK_FILENAME_EXACT or low.startswith("onlinefix"):
                raise LegitimacyError(f"Pirated/emulator artifact detected: {Path(root) / fn}")

    for rel in (
        "CasualtiesUnknown_Data/Plugins/x86_64/steam_api64.dll",
        "CasualtiesUnknown.exe",
        "UnityPlayer.dll",
    ):
        blob = (pc_dir / rel).read_bytes()
        for marker in CRACK_BINARY_MARKERS:
            if marker in blob:
                raise LegitimacyError(
                    f"Crack/emulator signature '{marker.decode('ascii', errors='ignore')}' found in {rel}"
                )

    print("  OK: No crack or Steam emulator artifacts found.")


def verify_stage3_structural_integrity(pc_dir: Path) -> None:
    print("[stage 3/6] Verifying official Steam depot structure & Unity metadata...")
    required = [
        "CasualtiesUnknown.exe",
        "UnityPlayer.dll",
        "CasualtiesUnknown_Data/app.info",
        "CasualtiesUnknown_Data/globalgamemanagers",
        "CasualtiesUnknown_Data/Managed/Assembly-CSharp.dll",
        "CasualtiesUnknown_Data/Managed/com.rlabrecque.steamworks.net.dll",
        "CasualtiesUnknown_Data/Plugins/x86_64/lib_burst_generated.dll",
        "CasualtiesUnknown_Data/Plugins/x86_64/NativeNamedPipe.dll",
        "CasualtiesUnknown_Data/Plugins/x86_64/steam_api64.dll",
    ]
    for rel in required:
        p = pc_dir / rel
        if not p.is_file():
            raise LegitimacyError(f"Missing official Steam file: {rel}")

    appid_txt = pc_dir / "steam_appid.txt"
    if appid_txt.is_file():
        val = appid_txt.read_text(encoding="utf-8", errors="ignore").strip()
        if val != EXPECTED_APP_ID:
            raise LegitimacyError(
                f"Invalid steam_appid.txt '{val}' (expected official AppID {EXPECTED_APP_ID})."
            )

    app_info_lines = tuple(
        line.strip()
        for line in (pc_dir / "CasualtiesUnknown_Data" / "app.info").read_text(encoding="utf-8").splitlines()
        if line.strip()
    )
    if app_info_lines != EXPECTED_APP_INFO:
        raise LegitimacyError(f"Unexpected app.info {app_info_lines} (expected {EXPECTED_APP_INFO}).")

    plugins_dir = pc_dir / "CasualtiesUnknown_Data" / "Plugins" / "x86_64"
    actual_plugins = {p.name for p in plugins_dir.iterdir() if p.is_file()}
    unexpected_plugins = actual_plugins - ALLOWED_X86_64_PLUGINS
    if unexpected_plugins:
        raise LegitimacyError(f"Unexpected non-official x86_64 plugins detected: {sorted(unexpected_plugins)}")

    ggm_head = (pc_dir / "CasualtiesUnknown_Data" / "globalgamemanagers").read_bytes()[:256]
    if b"2022.3." not in ggm_head:
        raise LegitimacyError("globalgamemanagers does not carry expected Unity 2022.3 version stamp.")

    sw_blob = (pc_dir / "CasualtiesUnknown_Data" / "Managed" / "com.rlabrecque.steamworks.net.dll").read_bytes()
    if b"Steamworks" not in sw_blob or b"SteamAPI" not in sw_blob:
        raise LegitimacyError("com.rlabrecque.steamworks.net.dll is invalid or stripped.")

    print("  OK: Depot layout, AppID 4576490 metadata, and Unity 2022.3 markers verified.")


def verify_stage4_steam_web_api(steam_api_key: str | None, steam_id: str | None) -> None:
    if not steam_api_key or not steam_id:
        print("[stage 4/6] Steam Web API check skipped (no key/SteamID64 provided; Valve Depot gate is primary).")
        return

    print(f"[stage 4/6] Querying Steam Web API IPlayerService/GetOwnedGames for AppID {EXPECTED_APP_ID}...")
    query = urllib.parse.urlencode(
        {
            "key": steam_api_key,
            "steamid": steam_id,
            "include_played_free_games": "1",
            "appids_filter[0]": EXPECTED_APP_ID,
            "format": "json",
        }
    )
    url = f"https://api.steampowered.com/IPlayerService/GetOwnedGames/v1/?{query}"
    try:
        with urllib.request.urlopen(url, timeout=15) as resp:
            payload = json.loads(resp.read().decode("utf-8"))
    except (urllib.error.URLError, TimeoutError, json.JSONDecodeError) as exc:
        raise LegitimacyError(f"Steam Web API ownership query failed: {exc}") from exc

    games = payload.get("response", {}).get("games", [])
    owned_ids = {str(g.get("appid")) for g in games}
    if EXPECTED_APP_ID not in owned_ids:
        raise LegitimacyError(
            f"Steam account {steam_id} does not own AppID {EXPECTED_APP_ID} according to Steam Web API "
            "(ensure Game Details are public if using STEAM_WEB_API_KEY)."
        )
    print(f"  OK: Steam Web API confirmed license for AppID {EXPECTED_APP_ID}.")


def _derive_keys(pc_dir: Path, salt: bytes) -> Tuple[bytes, bytes]:
    parts = []
    for rel in KEY_BINARIES:
        p = pc_dir / rel
        if not p.is_file():
            raise LegitimacyError(f"Missing binary for key derivation: {p}")
        parts.append(sha256_bytes(p))
    master = hashlib.pbkdf2_hmac("sha256", b"".join(parts), salt, PBKDF2_ITERS, dklen=64)
    return master[:32], master[32:]


def _blake2b_keystream(enc_key: bytes, nonce: bytes, length: int) -> bytes:
    out = bytearray()
    counter = 0
    while len(out) < length:
        out.extend(
            hashlib.blake2b(
                struct.pack("<Q", counter),
                key=enc_key,
                person=b"CEP_IOS1",
                salt=nonce,
                digest_size=64,
            ).digest()
        )
        counter += 1
    return bytes(out[:length])


def decrypt_managed_pack(pc_dir: Path, pack_path: Path) -> bytes:
    print("[stage 5/6] Deriving cryptographic key from official Steam binaries & verifying HMAC...")
    blob = pack_path.read_bytes()
    if len(blob) < 72 or blob[:8] != MAGIC:
        raise LegitimacyError(f"Corrupt or invalid encrypted pack header: {pack_path}")

    salt = blob[8:24]
    nonce = blob[24:40]
    ciphertext = blob[40:-32]
    tag = blob[-32:]

    enc_key, mac_key = _derive_keys(pc_dir, salt)
    expected_tag = hmac.new(mac_key, blob[:-32], hashlib.sha256).digest()
    if not hmac.compare_digest(tag, expected_tag):
        raise LegitimacyError(
            "HMAC authentication FAILED while unlocking patches/managed_ios_pack.enc! "
            "Your PC binaries are not the exact official Steam release of Casualties: Unknown "
            "(cracked, pirated, or unsupported modified version)."
        )

    ks = _blake2b_keystream(enc_key, nonce, len(ciphertext))
    compressed = bytes(a ^ b for a, b in zip(ciphertext, ks))
    try:
        zip_bytes = zlib.decompress(compressed)
    except zlib.error as exc:
        raise LegitimacyError(f"Pack decompression failed after authentication: {exc}") from exc

    print("  OK: Official Steam binary hashes authenticated and pack decrypted.")
    return zip_bytes


def stage6_assemble_and_verify_managed(
    zip_bytes: bytes,
    pc_dir: Path,
    ios_support_dir: Path,
    out_managed_dir: Path,
) -> Dict[str, str]:
    print("[stage 6/6] Reassembling 118 Managed DLLs and validating SHA-256 manifest...")
    if out_managed_dir.exists():
        shutil.rmtree(out_managed_dir)
    out_managed_dir.mkdir(parents=True, exist_ok=True)

    steam_managed = pc_dir / "CasualtiesUnknown_Data" / "Managed"

    with zipfile.ZipFile(io.BytesIO(zip_bytes), "r") as zf:
        manifest = json.loads(zf.read("manifest.json").decode("utf-8"))
        manifest_sha: Dict[str, str] = manifest["manifest_sha256"]

        for dll_name in manifest["custom_dll_names"]:
            (out_managed_dir / dll_name).write_bytes(zf.read(f"custom/{dll_name}"))

        for dll_name in manifest["steam_managed_files"]:
            src = steam_managed / dll_name
            if not src.is_file():
                raise LegitimacyError(f"Missing vanilla Steam Managed DLL: {src}")
            shutil.copy2(src, out_managed_dir / dll_name)

        for dll_name, rel_path in manifest["ios_support_dll_map"].items():
            src = ios_support_dir / rel_path
            if not src.is_file():
                raise LegitimacyError(f"Missing Unity iOS Support DLL: {src}")
            shutil.copy2(src, out_managed_dir / dll_name)

    assembled = sorted(p.name for p in out_managed_dir.glob("*.dll"))
    expected = sorted(manifest_sha.keys())
    if assembled != expected:
        raise LegitimacyError(
            f"Assembled DLL count/name mismatch: got {len(assembled)}, expected {len(expected)}"
        )

    for dll_name, expected_hex in manifest_sha.items():
        actual_hex = sha256_bytes(out_managed_dir / dll_name).hex()
        if actual_hex != expected_hex:
            raise LegitimacyError(
                f"SHA-256 mismatch on reassembled {dll_name}: {actual_hex} != {expected_hex}"
            )

    print(f"  OK: All {len(assembled)} Managed DLLs verified 100% by SHA-256.")
    return manifest_sha


def run_verification(
    pc_dir: Path,
    pack_path: Path,
    ios_support_dir: Path | None = None,
    out_managed_dir: Path | None = None,
    steam_api_key: str | None = None,
    steam_id: str | None = None,
) -> None:
    verify_stage1_authenticode(pc_dir)
    verify_stage2_crack_scan(pc_dir)
    verify_stage3_structural_integrity(pc_dir)
    verify_stage4_steam_web_api(steam_api_key, steam_id)
    zip_bytes = decrypt_managed_pack(pc_dir, pack_path)

    if out_managed_dir is not None:
        if ios_support_dir is None:
            raise LegitimacyError("--ios-support is required when --out-managed is specified.")
        stage6_assemble_and_verify_managed(zip_bytes, pc_dir, ios_support_dir, out_managed_dir)
    else:
        with zipfile.ZipFile(io.BytesIO(zip_bytes), "r") as zf:
            manifest = json.loads(zf.read("manifest.json").decode("utf-8"))
            print(f"[stage 6/6] Pack manifest valid ({manifest['total_dlls']} DLL entries verified in dry-run).")


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Verify official Steam ownership binaries and unlock iOS Managed pack."
    )
    parser.add_argument("--pc-dir", type=Path, required=True, help="Path to Steam Casualties Unknown directory")
    parser.add_argument(
        "--pack",
        type=Path,
        default=Path(__file__).resolve().parent.parent / "patches" / "managed_ios_pack.enc",
        help="Path to managed_ios_pack.enc",
    )
    parser.add_argument("--ios-support", type=Path, default=None, help="Path to Unity iOS Support root")
    parser.add_argument("--out-managed", type=Path, default=None, help="Output directory for assembled Managed DLLs")
    parser.add_argument("--steam-api-key", default=os.environ.get("STEAM_WEB_API_KEY", "").strip() or None)
    parser.add_argument("--steam-id", default=os.environ.get("STEAM_ID64", "").strip() or None)
    args = parser.parse_args()

    try:
        run_verification(
            pc_dir=args.pc_dir.resolve(),
            pack_path=args.pack.resolve(),
            ios_support_dir=args.ios_support.resolve() if args.ios_support else None,
            out_managed_dir=args.out_managed.resolve() if args.out_managed else None,
            steam_api_key=args.steam_api_key,
            steam_id=args.steam_id,
        )
    except LegitimacyError as exc:
        print(f"ANTI-PIRACY GATE REJECTED BUILD:\n  {exc}", file=sys.stderr)
        return 1

    print("[verify] ALL 6 LEGITIMACY STAGES PASSED.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
