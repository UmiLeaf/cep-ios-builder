![C:Ep iOS Builder](docs/banner.png)

[![Build Status](https://github.com/UmiLeaf/cep-ios-builder/actions/workflows/build-ipa.yml/badge.svg)](https://github.com/UmiLeaf/cep-ios-builder/actions/workflows/build-ipa.yml)
![Version 1.20 (Build 40)](https://img.shields.io/badge/version-1.20_(build_40)-1C1F24?style=flat-square&labelColor=FF690B)
[![License: MIT](https://img.shields.io/badge/license-MIT-1C1F24?style=flat-square)](LICENSE)

[Русский](#сборка-на-русском) | [English](#how-to-build)

GitHub Actions cloud builder that compiles your legitimate Steam copy of **Casualties: Unknown** (AppID `4576490`) into an unsigned iOS ARM64 Metal IL2CPP `.ipa` (`1.20`, build `40`).
This repository distributes zero copyrighted game assets, zero Steam binaries, zero decompiled C# source files, and zero prebuilt `.ipa` files.

---

## What's New in v1.20 (Build 40)

- **Transparent Circular Touch Controls**: Combat and interaction buttons now render as transparent pixel-art rings with a subtle 1px pixel drop-shadow instead of dark filled squircles, paired with dynamic left/right hand-swap icon sprites (`body.handSlot`).
- **Strict Monochrome + Accent Palette**: All touch widgets, top-bar active highlights, virtual gaze cursor, Settings controls, and HUD Layout Editor follow a unified Black / White / Orange (`#FF690B`) visual style.
- **68x68 Pixel-Bevel Top Bar**: Inventory, Wound View, Flashlight, Free Look, and Pause buttons use crisp 9-slice square pixel tiles inspired by *Minecraft* x *Casualties: Unknown* with live orange state indicators.
- **Native HUD Safe Area Slider**: Added **Safe Area (`mobile_safe_area`)** in Input settings so iPhone/iPad players can push edge-hugging game controls inward away from rounded corners and the Home Indicator (Wound button, Moodles, Craft button, Speed bar, Depth Meter, Holding HUD, Pinned Recipe, and Wound View side buttons).
- **HUD Layout Editor Fixes**: Resolved initial zero-rect layout synchronization, toolbar button clipping on narrow aspect ratios, `Time.timeScale` preservation on exit, and updated live widget previews.

<table>
  <tr>
    <td align="center">
      <img src="docs/hud_v120_preview.png" alt="C:Ep v1.20 Pixel HUD Rework Preview" />
      <br />
      <sub>v1.20 touch HUD sprite atlas, transparent rings, dynamic hand-swap, and 9-slice top tiles (Black / White / #FF690B).</sub>
    </td>
  </tr>
</table>

---

## iOS Gameplay Preview

<table>
  <tr>
    <td width="50%">
      <img src="docs/screenshots/ios_pod_flashlight.jpg" alt="C:Ep iOS Pod Flashlight Lighting" />
      <br />
      <sub>Pod exploration with Metal 2D directional lighting and touch HUD (v1.19, iPhone).</sub>
    </td>
    <td width="50%">
      <img src="docs/screenshots/ios_corridor_controls.jpg" alt="C:Ep iOS Virtual Joystick & Touch Controls" />
      <br />
      <sub>Facility sprint with virtual movement stick and adapted mobile layout (v1.19, iPhone).</sub>
    </td>
  </tr>
</table>

---

## Build Architecture

```mermaid
flowchart LR
    A["Steam Account (QR or Secrets)"] --> B["DepotDownloader v3.4.0<br/>AppID 4576490 (Valve License Gate)"]
    B --> C["verify_steam_legitimacy.py<br/>6-Stage Check + PBKDF2 / HMAC Unlock"]
    U["Unity 2022.3.62f3 iOS Support<br/>(Cached macOS ARM64 Toolchain)"] --> C
    C --> D["prepare_ios_assets.py<br/>Metal Shaders + RGBA32 + Locales"]
    C --> E["deploy_arm64/il2cpp<br/>ARM64 C++ Codegen & Metadata"]
    D --> F["clang++ (iphoneos SDK)<br/>IL2CPP + Trampoline + Mach-O Patch"]
    E --> F
    F --> G["Unsigned CEp AOT 1.20.ipa<br/>(GitHub Actions Artifact)"]
```

## Anti-Piracy & Anti-Crack Verification

| Stage | Verification Mechanism | Rejected Inputs |
| :--- | :--- | :--- |
| Valve Depot Gate | Official `SteamRE/DepotDownloader v3.4.0` requests Windows depot keys directly from Valve CDN for `4576490`. | Steam accounts without a valid license for *Casualties: Unknown*. |
| Stage 1: Authenticode | Parses `steam_api64.dll` PE32+ Security Directory, verifies OpenSSL `O=Valve Corp.` / `DigiCert` PKCS#7 chain, and checks canonical Authenticode SHA-256 digest. | Unsigned stubs, replaced DLLs, or 1-byte tampered `steam_api64.dll`. |
| Stage 2: Crack Scanner | Recursive scan for emulator configs, injected DLLs, and binary strings inside game executables. | Goldberg, OnlineFix, CODEX, TENOKE, RUNE, SmartSteamEmu, CreamAPI, ALI213. |
| Stage 3: Depot Structure | Checks `app.info` (`Orsoniks / CasualtiesUnknown`), optional `steam_appid.txt` (`4576490`), `Plugins/x86_64` whitelist, Unity `2022.3` header, and Steamworks.NET binary markers. | Repacks, stripped distributions, or spoofed `480` Spacewar folders. |
| Stage 4: Web API (Optional) | Queries `IPlayerService/GetOwnedGames/v1/` when `STEAM_WEB_API_KEY` and `STEAM_ID64` secrets are set. | Accounts missing `4576490` ownership. |
| Stage 5: Crypto Binding | Derives keys via `PBKDF2-HMAC-SHA256` (200,000 iters) + `HMAC-SHA256` + `BLAKE2b` over SHA-256 digests of `steam_api64.dll`, `com.rlabrecque.steamworks.net.dll`, `CasualtiesUnknown.exe`, and `UnityPlayer.dll` to unlock `patches/managed_ios_pack.enc`. | Bypassed forks or any binary-level game crack, failing HMAC authentication before decryption. |
| Stage 6: 118-DLL Manifest | Verifies every reassembled `.dll` (33 encrypted mobile assemblies + 21 Steam assemblies + 64 Unity iOS Support assemblies) against SHA-256 manifest before IL2CPP runs. | Corrupt or tampered Managed assemblies. |

---

## Сборка на русском

Репозиторий предназначен только для владельцев лицензии *Casualties: Unknown* в Steam. Пиратские копии, репаки и эмуляторы вроде Goldberg, OnlineFix, CODEX или TENOKE отсекаются криптографически до этапа компиляции.

### Шаг 1. Форк
Нажми **Fork** в правом верхнем углу этой страницы, чтобы создать копию репозитория в своем GitHub-аккаунте.

### Шаг 2. Запуск облачной сборки
1. Перейди во вкладку **Actions** в своем форке и подтверди включение воркфлоу, если GitHub попросит.
2. Выбери **Build C:Ep (Casualties Unknown iOS AOT)** и нажми **Run workflow**.
3. Выбери режим входа в Steam (`auth_mode`):
   - **`qr` (рекомендуется, без ввода пароля):**
     1. Запусти воркфлоу с `auth_mode = qr`.
     2. Открой запущенный шаг **Download official Casualties Unknown depot via Steam**.
     3. Отсканируй ASCII QR-код из лога приложением **Steam Mobile** на телефоне и подтверди вход.
     4. По окончании задачи шаг `Cleanup` удаляет скачанные файлы игры с раннера. Если нужна полная приватность логов во время сканирования QR, используй приватный репозиторий.
   - **`secrets` (через логин и пароль):**
     1. В своем форке открой **Settings -> Secrets and variables -> Actions -> New repository secret**.
     2. Добавь `STEAM_USERNAME` и `STEAM_PASSWORD` (по желанию также `STEAM_WEB_API_KEY` и `STEAM_ID64`).
     3. Запусти воркфлоу с `auth_mode = secrets` (если используется одноразовый 5-значный код из письма или аутентификатора, впиши его в `steam_guard_code`, иначе просто подтверди вход в приложении Steam).

### Шаг 3. Скачивание и установка на iPhone / iPad
1. Подожди завершения пайплайна на раннере `macos-15` (обычно 12-20 минут).
2. На странице завершенного запуска в блоке **Artifacts** скачай **`CEp-AOT-1.20-iOS-Unsigned`**.
3. Распакуй архив, чтобы достать `CEp AOT 1.20.ipa`, и подпиши/установи его своим сертификатом через **SideStore**, **AltStore**, **Sideloadly**, **Feather** или **ESign**.

---

## How to Build

### Step 1: Fork
Click **Fork** to copy this repository into your GitHub account.

### Step 2: Run the Workflow
1. Open the **Actions** tab in your fork and enable workflows if prompted.
2. Select **Build C:Ep (Casualties Unknown iOS AOT)** and click **Run workflow**.
3. Pick `auth_mode`:
   - **`qr` (no password or secrets stored):** Run with `auth_mode = qr`, open the **Download official Casualties Unknown depot via Steam** step log, and scan the ASCII QR code with the **Steam Mobile App**.
   - **`secrets`:** Add `STEAM_USERNAME` and `STEAM_PASSWORD` (and optionally `STEAM_WEB_API_KEY` + `STEAM_ID64`) under **Settings -> Secrets and variables -> Actions**, then run with `auth_mode = secrets` (optionally filling `steam_guard_code` for 5-character Email/TOTP 2FA).

### Step 3: Download & Sideload
1. Wait for the `macos-15` job to finish (~12-20 minutes).
2. Download the **`CEp-AOT-1.20-iOS-Unsigned`** artifact from the run summary.
3. Extract `CEp AOT 1.20.ipa` and sideload/sign it with **SideStore**, **AltStore**, **Sideloadly**, **Feather**, or **ESign**.

---

## Repository Layout

| Path | Role |
| :--- | :--- |
| `.github/workflows/build-ipa.yml` | Cloud `macos-15` workflow: Valve depot fetch, Unity iOS toolchain cache, verification, build, artifact upload, and cleanup. |
| `scripts/verify_steam_legitimacy.py` | 6-stage anti-piracy gate, Authenticode validator, and authenticated decryptor. |
| `scripts/prepare_ios_assets.py` | Asset conversion from verified Windows `CasualtiesUnknown_Data` to Metal shaders, RGBA32 textures, and mobile locales. |
| `scripts/patch_macho_and_headers.py` | ARM64 Mach-O patcher for `SerializedFile::ReadMetadata<false/true>`. |
| `scripts/build_ios_macos.sh` | Apple Silicon `il2cpp` codegen + `xcrun --sdk iphoneos clang++` compilation, linking, ad-hoc signing, and IPA packaging. |
| `scripts/generate_encrypted_pack.py` | Maintainer packager that produces `patches/managed_ios_pack.enc` and `patches/locale_mobile_overrides.json`. |
| `patches/` | Encrypted mobile assembly pack (`3.8 MB`), iOS Metal donor shader bundle (`2.5 MB`), and mobile locale overrides (`16 KB`). |
| `native/` | iOS `Info.plist`, `UnityFramework` headers, and 12 adapted Unity Trampoline sources (`iOSHapticsBridge.mm`, `UnityAppController.mm`, `main.mm`). |
| `assets/AppIcons/` | iPhone and iPad app icon PNG set. |
| `docs/` | Official Steam art header banner, v1.20 pixel HUD rework preview, and iOS gameplay screenshots. |

## Credits & Legal

*Casualties: Unknown* and the original promotional artwork in `docs/banner.png` are created and owned by **Orsoniks**. Purchase the game on [Steam](https://store.steampowered.com/app/4576490) to support the creator.
All builder scripts, CI workflows, and native iOS shims in this repository are licensed under the [MIT License](LICENSE).
