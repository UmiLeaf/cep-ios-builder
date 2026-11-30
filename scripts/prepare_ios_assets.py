#!/usr/bin/env python3
"""
Convert verified official Steam PC CasualtiesUnknown_Data into iOS Metal + RGBA32
Assets, applying mobile locale overrides and Unity 2022.3.62f3 iOS resources.
"""

from __future__ import annotations

import argparse
import json
import re
import shutil
import struct
import sys
from pathlib import Path
from typing import Dict, Tuple

import UnityPy

DXT_BCN_FORMATS = {10, 12, 25, 28, 29}  # DXT1, DXT5, BC7, DXT1Crunched, DXT5Crunched
TARGET_RGBA32 = 4

ASSET_SHADER_TEX_TARGETS = (
    "globalgamemanagers.assets",
    "resources.assets",
    "sharedassets0.assets",
    "sharedassets1.assets",
    "Resources/unity_builtin_extra",
)

RAW_PLATFORM_TARGETS = (
    "globalgamemanagers",
    "level0",
    "level1",
)

LIT_SHADERGRAPHS = {
    "Shader Graphs/AlgaeShader",
    "Shader Graphs/BlueHeartPulseShader",
    "Shader Graphs/CrystalShimmer",
    "Shader Graphs/DirtWaterShader",
    "Shader Graphs/DuneShader",
    "Shader Graphs/Emissivesprite",
    "Shader Graphs/HumanShader",
    "Shader Graphs/Limb",
    "Shader Graphs/LiquidFill",
    "Shader Graphs/MagmaShader",
    "Shader Graphs/OilShader",
    "Shader Graphs/OrganicShader",
    "Shader Graphs/ProgressiveDestructShader",
    "Shader Graphs/PuddleShader",
    "Shader Graphs/RadiationBarShader",
    "Shader Graphs/RedHeartPulseShader",
    "Shader Graphs/RedSludgeShader",
    "Shader Graphs/SapShader",
    "Shader Graphs/ScannerSweep",
    "Shader Graphs/VendingMachineShader",
    "Shader Graphs/VineShader",
    "Shader Graphs/WallHole",
    "Shader Graphs/WaterShader",
    "Shader Graphs/WobblyObject",
}


def deep_merge_dict(base: dict, delta: dict) -> dict:
    for k, v in delta.items():
        if isinstance(v, dict) and isinstance(base.get(k), dict):
            deep_merge_dict(base[k], v)
        else:
            base[k] = v
    return base


def patch_target_platform_bytes(raw_bytes: bytearray, label: str) -> bytearray:
    sig = b"2022.3.62f3\x00"
    idx = raw_bytes.find(sig)
    if idx == -1:
        m = re.search(rb"2022\.3\.[0-9a-zA-Z]+\x00", raw_bytes[:512])
        if not m:
            raise RuntimeError(f"Unity serialized version signature not found in {label}")
        offset = m.end()
    else:
        offset = idx + len(sig)

    old_val = struct.unpack_from("<I", raw_bytes, offset)[0]
    if old_val not in (9, 19):
        raise RuntimeError(
            f"Unexpected platform ID {old_val} at offset {offset} in {label} (expected 19 Win64 or 9 iOS)"
        )
    struct.pack_into("<I", raw_bytes, offset, 9)
    return raw_bytes


def copy_base_data(pc_data: Path, out_data: Path, ios_support: Path) -> None:
    if out_data.exists():
        shutil.rmtree(out_data)
    out_data.mkdir(parents=True, exist_ok=True)

    for entry in pc_data.iterdir():
        if entry.name in ("Managed", "Plugins"):
            continue
        dst = out_data / entry.name
        if entry.is_dir():
            shutil.copytree(entry, dst)
        else:
            shutil.copy2(entry, dst)

    unity_default = ios_support / "Trampoline" / "Data" / "unity default resources"
    if not unity_default.is_file():
        raise FileNotFoundError(f"Missing Unity iOS default resources: {unity_default}")
    (out_data / "Resources").mkdir(parents=True, exist_ok=True)
    shutil.copy2(unity_default, out_data / "Resources" / "unity default resources")
    shutil.copy2(unity_default, out_data / "unity default resources")


def patch_boot_config(out_data: Path) -> None:
    boot_cfg = out_data / "boot.config"
    if not boot_cfg.is_file():
        return
    lines = boot_cfg.read_text(encoding="utf-8").splitlines()
    out_lines = []
    seen_gfx = False
    seen_native_gfx = False
    for line in lines:
        if line.startswith("gfx-enable-gfx-jobs="):
            out_lines.append("gfx-enable-gfx-jobs=0")
            seen_gfx = True
        elif line.startswith("gfx-enable-native-gfx-jobs="):
            out_lines.append("gfx-enable-native-gfx-jobs=0")
            seen_native_gfx = True
        else:
            out_lines.append(line)
    if not seen_gfx:
        out_lines.insert(0, "gfx-enable-gfx-jobs=0")
    if not seen_native_gfx:
        out_lines.insert(1, "gfx-enable-native-gfx-jobs=0")
    boot_cfg.write_text("\n".join(out_lines) + "\n", encoding="utf-8")


def apply_locale_overrides(out_data: Path, overrides_path: Path) -> None:
    overrides = json.loads(overrides_path.read_text(encoding="utf-8"))
    lang_dir = out_data / "Lang"
    for lang_file, delta in overrides.items():
        target = lang_dir / lang_file
        if not target.is_file():
            continue
        obj = json.loads(target.read_text(encoding="utf-8"))
        deep_merge_dict(obj, delta)
        target.write_text(json.dumps(obj, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    for mirror in (out_data / "Raw" / "Lang", out_data / "StreamingAssets" / "Lang"):
        if mirror.exists():
            shutil.rmtree(mirror)
        mirror.mkdir(parents=True, exist_ok=True)
        for src in lang_dir.iterdir():
            if src.is_file():
                shutil.copy2(src, mirror / src.name)
    print(f"[assets] Applied mobile locale overrides ({len(overrides)} files) and mirrored Raw/StreamingAssets.")


def load_donor_shaders(bundle_path: Path) -> Dict[str, bytes]:
    env = UnityPy.load(str(bundle_path))
    donor_raw: Dict[str, bytes] = {}
    for obj in env.objects:
        if obj.type.name == "Shader":
            data = obj.read()
            name = getattr(data.m_ParsedForm, "m_Name", getattr(data, "m_Name", ""))
            donor_raw[name] = obj.get_raw_data()
    if "Universal Render Pipeline/2D/Sprite-Lit-Default" not in donor_raw:
        raise RuntimeError(f"Donor bundle missing URP Sprite-Lit-Default: {bundle_path}")
    print(f"[assets] Loaded {len(donor_raw)} Metal donor shaders from {bundle_path.name}")
    return donor_raw


def pick_donor_shader(name: str, donor_raw: Dict[str, bytes]) -> Tuple[bytes, str]:
    if name in donor_raw:
        return donor_raw[name], f"exact:{name}"
    if name in LIT_SHADERGRAPHS:
        return donor_raw["Universal Render Pipeline/2D/Sprite-Lit-Default"], "lit_shadergraph"
    if name.startswith("Shader Graphs/"):
        return donor_raw["Universal Render Pipeline/2D/Sprite-Unlit-Default"], "unlit_shadergraph"
    if "Shader Graph/FallbackError" in name and "Hidden/Shader Graph/FallbackError" in donor_raw:
        return donor_raw["Hidden/Shader Graph/FallbackError"], "sg_fallback_error"
    if "Core/FallbackError" in name and "Hidden/Core/FallbackError" in donor_raw:
        return donor_raw["Hidden/Core/FallbackError"], "core_fallback_error"
    if "TextMeshPro" in name or "TextCore" in name:
        if "TextMeshPro/Sprite" in name and "TextMeshPro/Sprite" in donor_raw:
            return donor_raw["TextMeshPro/Sprite"], "tmp_sprite"
        if "Hidden/TextCore/Distance Field SSD" in donor_raw:
            return donor_raw["Hidden/TextCore/Distance Field SSD"], "tmp_ssd"
        return donor_raw["UI/Default"], "tmp_ui_default"
    if "UI" in name or "GUI" in name:
        return donor_raw["UI/Default"], "ui_default"
    if "Sprite" in name:
        return donor_raw["Sprites/Default"], "sprites_default"
    if "Hidden/Core/FallbackError" in donor_raw:
        return donor_raw["Hidden/Core/FallbackError"], "fallback_error"
    return donor_raw["Sprites/Default"], "default_sprites"


def convert_assets_and_verify(pc_data: Path, out_data: Path, shaders_bundle: Path) -> None:
    donor_raw = load_donor_shaders(shaders_bundle)

    orig_shader_names: Dict[Tuple[str, int], str] = {}
    for rel in ASSET_SHADER_TEX_TARGETS:
        p = pc_data / rel
        if not p.is_file():
            raise FileNotFoundError(f"Missing PC asset file: {p}")
        env = UnityPy.load(str(p))
        for obj in env.objects:
            if obj.type.name == "Shader":
                d = obj.read()
                orig_shader_names[(rel, obj.path_id)] = getattr(
                    d.m_ParsedForm, "m_Name", getattr(d, "m_Name", "")
                )

    total_shaders = 0
    total_textures = 0

    for rel in ASSET_SHADER_TEX_TARGETS:
        target_path = out_data / rel
        env = UnityPy.load(str(target_path))
        s_cnt = 0
        t_cnt = 0

        for obj in env.objects:
            if obj.type.name == "Shader":
                d = obj.read()
                cur_name = getattr(d.m_ParsedForm, "m_Name", getattr(d, "m_Name", ""))
                orig_name = orig_shader_names.get((rel, obj.path_id), cur_name)
                raw, _ = pick_donor_shader(orig_name, donor_raw)
                obj.set_raw_data(raw)
                s_cnt += 1
                total_shaders += 1
            elif obj.type.name == "Texture2D":
                d = obj.read()
                fmt = getattr(d, "m_TextureFormat", 0)
                if fmt in DXT_BCN_FORMATS:
                    img = d.image
                    d.set_image(img, target_format=TARGET_RGBA32)
                    d.save()
                    t_cnt += 1
                    total_textures += 1

        serialized = bytearray(env.file.save())
        patch_target_platform_bytes(serialized, rel)
        target_path.write_bytes(serialized)
        print(f"[assets] Converted {rel}: {s_cnt} shaders -> Metal, {t_cnt} textures -> RGBA32")

    for rel in RAW_PLATFORM_TARGETS:
        p = out_data / rel
        if not p.is_file():
            raise FileNotFoundError(f"Missing asset file: {p}")
        buf = bytearray(p.read_bytes())
        patch_target_platform_bytes(buf, rel)
        p.write_bytes(buf)

    verified_shaders = 0
    for rel in ASSET_SHADER_TEX_TARGETS:
        verify_env = UnityPy.load(str(out_data / rel))
        if verify_env.file.target_platform != 9:
            raise RuntimeError(
                f"Target platform check failed for {rel}: got {verify_env.file.target_platform}"
            )
        for obj in verify_env.objects:
            if obj.type.name == "Shader":
                d = obj.read()
                plats = getattr(d, "platforms", [])
                blob = getattr(d, "compressedBlob", None)
                if plats != [14] or not blob:
                    raise RuntimeError(f"Metal shader verification failed in {rel} PID={obj.path_id}")
                verified_shaders += 1
            elif obj.type.name == "Texture2D":
                d = obj.read()
                if getattr(d, "m_TextureFormat", 0) in DXT_BCN_FORMATS:
                    raise RuntimeError(f"Unconverted DXT/BCn texture left in {rel} PID={obj.path_id}")

    print(
        f"[assets] VERIFIED: {verified_shaders} Metal shaders, "
        f"{total_textures} RGBA32 textures, all targets set to iOS (9)."
    )


def main() -> int:
    parser = argparse.ArgumentParser(description="Prepare iOS Data/ assets from verified Steam PC Data.")
    parser.add_argument("--pc-dir", type=Path, required=True)
    parser.add_argument("--ios-support", type=Path, required=True)
    parser.add_argument("--out-data", type=Path, required=True)
    parser.add_argument(
        "--shaders-bundle",
        type=Path,
        default=Path(__file__).resolve().parent.parent / "patches" / "shaders_ios.bundle",
    )
    parser.add_argument(
        "--locale-overrides",
        type=Path,
        default=Path(__file__).resolve().parent.parent / "patches" / "locale_mobile_overrides.json",
    )
    args = parser.parse_args()

    pc_data = args.pc_dir.resolve() / "CasualtiesUnknown_Data"
    copy_base_data(pc_data, args.out_data.resolve(), args.ios_support.resolve())
    patch_boot_config(args.out_data.resolve())
    apply_locale_overrides(args.out_data.resolve(), args.locale_overrides.resolve())
    convert_assets_and_verify(pc_data, args.out_data.resolve(), args.shaders_bundle.resolve())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
