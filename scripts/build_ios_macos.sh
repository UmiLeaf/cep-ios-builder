#!/usr/bin/env bash
set -euo pipefail

# Official macOS ARM64 GitHub Actions build pipeline for Casualties: Unknown (C:Ep) iOS AOT.
# Must be preceded by legitimate Steam Windows depot download (AppID 4576490).

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

PC_DIR="${PC_DIR:-}"
IOS_SUPPORT="${IOS_SUPPORT:-}"
WORK_DIR="${WORK_DIR:-$REPO_ROOT/build_work}"
OUT_IPA="${OUT_IPA:-$REPO_ROOT/CEp AOT 1.20.ipa}"
BINARY_NAME="CasualtiesUnknown"

while [ $# -gt 0 ]; do
    case "$1" in
        --pc-dir) PC_DIR="$2"; shift 2 ;;
        --ios-support) IOS_SUPPORT="$2"; shift 2 ;;
        --work-dir) WORK_DIR="$2"; shift 2 ;;
        --out-ipa) OUT_IPA="$2"; shift 2 ;;
        *) echo "Unknown argument: $1" >&2; exit 1 ;;
    esac
done

if [ -z "$PC_DIR" ] || [ -z "$IOS_SUPPORT" ]; then
    echo "Usage: $0 --pc-dir <steam_game_dir> --ios-support <unity_ios_support> [--work-dir <dir>] [--out-ipa <path>]" >&2
    exit 1
fi

if ! command -v xcrun >/dev/null 2>&1; then
    echo "ERROR: xcrun / Xcode Command Line Tools are required (run on macos-15)." >&2
    exit 1
fi

JOBS="$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)"
SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
CC="$(xcrun --sdk iphoneos -f clang)"
CXX="$(xcrun --sdk iphoneos -f clang++)"

WORK_DIR="$(mkdir -p "$WORK_DIR" && cd "$WORK_DIR" && pwd)"
OUT_IPA_DIR="$(mkdir -p "$(dirname "$OUT_IPA")" && cd "$(dirname "$OUT_IPA")" && pwd)"
OUT_IPA="$OUT_IPA_DIR/$(basename "$OUT_IPA")"

MANAGED_DIR="$WORK_DIR/managed"
CPP_DIR="$WORK_DIR/il2cpp_cpp"
IL2CPP_DATA="$WORK_DIR/il2cpp_data"
TRAMP_DIR="$WORK_DIR/trampoline"
ENG_DIR="$WORK_DIR/engine"
OBJ_IL2CPP="$WORK_DIR/obj_il2cpp"
OBJ_TRAMP="$WORK_DIR/obj_tramp"
PAYLOAD_DIR="$WORK_DIR/Payload"
APP_DIR="$PAYLOAD_DIR/$BINARY_NAME.app"

rm -rf "$MANAGED_DIR" "$CPP_DIR" "$IL2CPP_DATA" "$TRAMP_DIR" "$ENG_DIR" \
       "$OBJ_IL2CPP" "$OBJ_TRAMP" "$PAYLOAD_DIR"
mkdir -p "$MANAGED_DIR" "$CPP_DIR" "$IL2CPP_DATA" "$OBJ_IL2CPP" "$OBJ_TRAMP" "$APP_DIR"

echo "============================================================"
echo "Phase 1/7: Anti-Piracy & Steam Binary Legitimacy Gate"
echo "============================================================"
python3 "$SCRIPT_DIR/verify_steam_legitimacy.py" \
    --pc-dir "$PC_DIR" \
    --pack "$REPO_ROOT/patches/managed_ios_pack.enc" \
    --ios-support "$IOS_SUPPORT" \
    --out-managed "$MANAGED_DIR"

echo "============================================================"
echo "Phase 2/7: Converting Game Assets -> Metal Shaders + RGBA32"
echo "============================================================"
python3 "$SCRIPT_DIR/prepare_ios_assets.py" \
    --pc-dir "$PC_DIR" \
    --ios-support "$IOS_SUPPORT" \
    --out-data "$APP_DIR/Data" \
    --shaders-bundle "$REPO_ROOT/patches/shaders_ios.bundle" \
    --locale-overrides "$REPO_ROOT/patches/locale_mobile_overrides.json"

echo "============================================================"
echo "Phase 3/7: Generating IL2CPP C++ & global-metadata.dat"
echo "============================================================"
IL2CPP_BIN="$IOS_SUPPORT/il2cpp/build/deploy_arm64/il2cpp"
if [ ! -f "$IL2CPP_BIN" ]; then
    echo "ERROR: Missing deploy_arm64 il2cpp binary at $IL2CPP_BIN" >&2
    exit 1
fi
chmod +x "$IL2CPP_BIN"
xattr -cr "$IOS_SUPPORT/il2cpp/build/deploy_arm64" 2>/dev/null || true

"$IL2CPP_BIN" \
    --convert-to-cpp \
    --dotnetprofile=net45 \
    --assembly="$MANAGED_DIR/Assembly-CSharp.dll" \
    --directory="$MANAGED_DIR" \
    --generatedcppdir="$CPP_DIR" \
    --data-folder="$IL2CPP_DATA" \
    --jobs="$JOBS"

echo "============================================================"
echo "Phase 4/7: Staging Unity Trampoline & Compilation Flags"
echo "============================================================"
mkdir -p "$TRAMP_DIR" "$ENG_DIR/UnityFramework"
cp -R "$IOS_SUPPORT/Trampoline/"* "$TRAMP_DIR/"
cp -R "$REPO_ROOT/native/trampoline_overrides/"* "$TRAMP_DIR/"
cp -R "$REPO_ROOT/native/UnityFramework/"* "$ENG_DIR/UnityFramework/"
find "$TRAMP_DIR" "$ENG_DIR" -name "._*" -delete

EXT_DIR="$IOS_SUPPORT/il2cpp/external"
PINVOKE_DEFINES=(
    -DFORCE_PINVOKE_kernel32_INTERNAL=1
    -DFORCE_PINVOKE_Kernel32_INTERNAL=1
    -DFORCE_PINVOKE_BCrypt_INTERNAL=1
    -DFORCE_PINVOKE_api_ms_win_core_heap_l1_1_0_INTERNAL=1
    -DFORCE_PINVOKE_api_ms_win_core_threadpool_l1_2_0_INTERNAL=1
    -DFORCE_PINVOKE_api_ms_win_core_timezone_l1_1_0_INTERNAL=1
    -DFORCE_PINVOKE_advapi32_INTERNAL=1
    -DFORCE_PINVOKE_user32_INTERNAL=1
    -DFORCE_PINVOKE_ntdll_INTERNAL=1
    -DFORCE_PINVOKE_crypt32_INTERNAL=1
    -DFORCE_PINVOKE_ole32_INTERNAL=1
    -DFORCE_PINVOKE_oleaut32_INTERNAL=1
    -DFORCE_PINVOKE_shell32_INTERNAL=1
)

IL2CPP_INCLUDES=(
    -I"$IOS_SUPPORT/il2cpp/libil2cpp"
    -I"$IOS_SUPPORT/il2cpp/libil2cpp/pch"
    -I"$CPP_DIR"
    -I"$IOS_SUPPORT/il2cpp"
    -I"$EXT_DIR/baselib/Include"
    -I"$EXT_DIR/baselib/Platforms/IOS/Include"
    -I"$EXT_DIR/bdwgc/include"
    -I"$EXT_DIR/xxHash"
    -I"$EXT_DIR"
)

IL2CPP_COMMON_FLAGS=(
    -arch arm64
    -miphoneos-version-min=16.0
    -isysroot "$SDK"
    -O2
    "${PINVOKE_DEFINES[@]}"
    -fvisibility=hidden
    -fno-strict-overflow
    -DNET_4_0
    -DUNITY_IOS=1
    -DIL2CPP_TARGET_IOS=1
    -DRUNTIME_IL2CPP=1
    -DIL2CPP_TINY=0
    -DHAVE_CONFIG_H
    -DBASELIB_INLINE_NAMESPACE=il2cpp_baselib
    -DGC_NOT_DLL=1
    -DHAVE_BDWGC_GC
    -DIL2CPP_MONO_DEBUGGER=0
    -DIL2CPP_MONO_DEBUGGER_DISABLED
    "${IL2CPP_INCLUDES[@]}"
    -w
)

cat > "$WORK_DIR/Makefile.il2cpp" << MKEOF
CC := $CC
CXX := $CXX
OBJDIR := $OBJ_IL2CPP
SRCDIR := $CPP_DIR

CXXFLAGS := ${IL2CPP_COMMON_FLAGS[*]} -fexceptions -std=c++17 -fno-rtti
CFLAGS := ${IL2CPP_COMMON_FLAGS[*]} -std=c11

CPP_SRCS := \$(wildcard \$(SRCDIR)/*.cpp)
C_SRCS := \$(wildcard \$(SRCDIR)/*.c)
CPP_OBJS := \$(patsubst \$(SRCDIR)/%.cpp,\$(OBJDIR)/%.o,\$(CPP_SRCS))
C_OBJS := \$(patsubst \$(SRCDIR)/%.c,\$(OBJDIR)/%_c.o,\$(C_SRCS))

all: \$(CPP_OBJS) \$(C_OBJS)

\$(OBJDIR)/%.o: \$(SRCDIR)/%.cpp
	@\$(CXX) \$(CXXFLAGS) -c \$< -o \$@

\$(OBJDIR)/%_c.o: \$(SRCDIR)/%.c
	@\$(CC) \$(CFLAGS) -c \$< -o \$@
MKEOF

echo "============================================================"
echo "Phase 5/7: Compiling IL2CPP AOT & Trampoline ($JOBS jobs)"
echo "============================================================"
make -f "$WORK_DIR/Makefile.il2cpp" -j"$JOBS"
IL2CPP_CNT="$(find "$OBJ_IL2CPP" -name "*.o" | wc -l | tr -d ' ')"
echo "[build] Compiled $IL2CPP_CNT IL2CPP object files."

TRAMP_COMMON_FLAGS=(
    -arch arm64
    -miphoneos-version-min=16.0
    -isysroot "$SDK"
    -O2
    -fobjc-arc
    -DUNITY_IOS=1
    -DUNITY_TRAMPOLINE=1
    -DUNITY_USES_DYNAMIC_PLAYER_LIB=0
    -DUNITY_VERSION_VER=2022
    -DUNITY_VERSION_MAJ=3
    -DUNITY_VERSION_MIN=62
    -include "$TRAMP_DIR/Classes/Prefix.pch"
    -I"$TRAMP_DIR"
    -I"$TRAMP_DIR/Classes"
    -I"$TRAMP_DIR/Classes/UI"
    -I"$TRAMP_DIR/Classes/Unity"
    -I"$TRAMP_DIR/Classes/PluginBase"
    -I"$ENG_DIR/UnityFramework"
    -I"$ENG_DIR"
    -w
)

TRAMP_CXX_FLAGS=(
    "${TRAMP_COMMON_FLAGS[@]}"
    -fexceptions
    -std=c++17
    -DINIT_SCRIPTING_BACKEND_IL2CPP=1
    -DRUNTIME_IL2CPP=1
    -DRENDER_API_METAL=1
    "${IL2CPP_INCLUDES[@]}"
)

IDX=0
while IFS= read -r src; do
    base="$(basename "$src" .mm)"
    IDX=$((IDX + 1))
    "$CXX" "${TRAMP_CXX_FLAGS[@]}" -x objective-c++ -c "$src" -o "$OBJ_TRAMP/${base}_${IDX}.o"
done < <(find "$TRAMP_DIR/Classes" -name "*.mm" ! -name "._*" | sort)

while IFS= read -r src; do
    base="$(basename "$src" .m)"
    IDX=$((IDX + 1))
    "$CC" "${TRAMP_COMMON_FLAGS[@]}" -x objective-c -c "$src" -o "$OBJ_TRAMP/${base}_${IDX}.o"
done < <(find "$TRAMP_DIR/Classes" -name "*.m" ! -name "._*" | sort)

"$CXX" "${TRAMP_CXX_FLAGS[@]}" -x objective-c++ -c "$TRAMP_DIR/MainApp/main.mm" -o "$OBJ_TRAMP/main_app.o"

for cpp_name in RegisterFeatures.cpp Il2CppOptions.cpp UnityICallRegistration.cpp UnityShims.cpp Win32ToPosix_Compat.cpp; do
    base="${cpp_name%.cpp}"
    "$CXX" "${TRAMP_CXX_FLAGS[@]}" -c "$TRAMP_DIR/Classes/$cpp_name" -o "$OBJ_TRAMP/${base}.o"
done

TRAMP_CNT="$(find "$OBJ_TRAMP" -name "*.o" | wc -l | tr -d ' ')"
echo "[build] Compiled $TRAMP_CNT Trampoline object files."

echo "============================================================"
echo "Phase 6/7: Linking ARM64 Mach-O & Patching SerializedFile"
echo "============================================================"
RESP="$WORK_DIR/link.filelist"
: > "$RESP"
for f in "$OBJ_IL2CPP"/*.o; do
    [ "$(basename "$f")" = "driver.o" ] && continue
    echo "$f" >> "$RESP"
done
for f in "$OBJ_TRAMP"/*.o; do
    echo "$f" >> "$RESP"
done

FRAMEWORK_CANDIDATES=(
    Foundation UIKit CoreGraphics Metal MetalKit QuartzCore
    AVFoundation AVKit AudioToolbox CoreHaptics OpenAL GameKit
    CoreMotion CoreMedia CoreVideo SystemConfiguration CoreText
    Security CFNetwork MediaToolbox GameController ReplayKit
    StoreKit UserNotifications WebKit CoreLocation Photos
    MediaPlayer MessageUI Social Accelerate IOKit ImageIO
    MobileCoreServices CoreTelephony AssetsLibrary OpenGLES
    CoreFoundation iAd
)

FRAMEWORK_ARGS=()
for fw in "${FRAMEWORK_CANDIDATES[@]}"; do
    if [ -d "$SDK/System/Library/Frameworks/${fw}.framework" ] || [ -f "$SDK/System/Library/Frameworks/${fw}.framework/${fw}.tbd" ]; then
        FRAMEWORK_ARGS+=(-framework "$fw")
    else
        echo "[link] Skipping unavailable SDK framework: $fw"
    fi
done

LIBS_DIR="$IOS_SUPPORT/Trampoline/Libraries"
"$CXX" \
    -arch arm64 \
    -miphoneos-version-min=16.0 \
    -isysroot "$SDK" \
    -o "$WORK_DIR/$BINARY_NAME" \
    -Wl,-filelist,"$RESP" \
    -Wl,-force_load,"$LIBS_DIR/libiPhone-lib.a" \
    "$LIBS_DIR/libil2cpp.a" \
    "$LIBS_DIR/baselib.a" \
    "${FRAMEWORK_ARGS[@]}" \
    -lz -lc++ -lsqlite3 -lxml2 -liconv \
    -Wl,-e,_main \
    -Wl,-dead_strip \
    -Wl,-rpath,@executable_path/Frameworks

python3 "$SCRIPT_DIR/patch_macho_and_headers.py" --binary "$WORK_DIR/$BINARY_NAME"

echo "============================================================"
echo "Phase 7/7: Packaging Unsigned iOS .ipa Bundle"
echo "============================================================"
cp "$WORK_DIR/$BINARY_NAME" "$APP_DIR/$BINARY_NAME"
chmod +x "$APP_DIR/$BINARY_NAME"

mkdir -p "$APP_DIR/Data/Metadata" "$APP_DIR/Data/Managed/Metadata"
cp "$IL2CPP_DATA/Metadata/global-metadata.dat" "$APP_DIR/Data/Metadata/global-metadata.dat"
cp "$IL2CPP_DATA/Metadata/global-metadata.dat" "$APP_DIR/Data/Managed/Metadata/global-metadata.dat"

cp "$REPO_ROOT/native/Info.plist" "$APP_DIR/Info.plist"
printf "APPL????" > "$APP_DIR/PkgInfo"
cp -f "$REPO_ROOT/assets/AppIcons/"*.png "$APP_DIR/"

codesign --force --sign - "$APP_DIR/$BINARY_NAME" >/dev/null 2>&1 || true

rm -f "$OUT_IPA"
(cd "$WORK_DIR" && zip -r -q -y "$OUT_IPA" Payload)

ls -lh "$OUT_IPA"
echo "[done] Built official Steam-verified unsigned iOS IPA: $OUT_IPA"
