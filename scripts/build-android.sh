#!/usr/bin/env bash
# build-android.sh
# Wrapper around UE5 RunUAT to cook, build, stage, and package the 1984
# project for Meta Quest (Android ARM64).
#
# Usage:
#   ./scripts/build-android.sh [options]
#
# Options:
#   -c, --config    Build config: Development|Shipping|DebugGame  (default: Development)
#   -f, --flavor    Texture format: ASTC|Multi                    (default: ASTC)
#   -o, --output    Output directory                              (default: ./Build/Android)
#   -d, --deploy    Deploy via ADB after packaging                (flag)
#   -h, --help      Show this help
#
# Required environment variables:
#   UE_ROOT         — Unreal Engine installation root (e.g. ~/UnrealEngine)
#   ANDROID_SDK_ROOT
#   ANDROID_NDK_ROOT
#
# Optional:
#   XR_TARGET       — quest|pico. Defaults to the vendor plugin enabled in
#                     1984.uproject (see scripts/switch-xr-target.py); a value
#                     that disagrees with the .uproject is an error.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
UPROJECT="$PROJECT_ROOT/1984.uproject"

# -----------------------------------------------------------------------
# Defaults
# -----------------------------------------------------------------------
BUILD_CONFIG="Development"
COOK_FLAVOR="ASTC"
OUTPUT_DIR="$PROJECT_ROOT/Build/Android"
DEPLOY=false

# -----------------------------------------------------------------------
# Argument parsing
# -----------------------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case "$1" in
        -c|--config)  BUILD_CONFIG="$2"; shift 2 ;;
        -f|--flavor)  COOK_FLAVOR="$2"; shift 2 ;;
        -o|--output)  OUTPUT_DIR="$2"; shift 2 ;;
        -d|--deploy)  DEPLOY=true; shift ;;
        -h|--help)
            grep '^#' "$0" | sed 's/^# \{0,2\}//'
            exit 0 ;;
        *) echo "[ERROR] Unknown argument: $1" >&2; exit 1 ;;
    esac
done

# -----------------------------------------------------------------------
# Validate environment
# -----------------------------------------------------------------------
error() { echo "[ERROR] $*" >&2; exit 1; }
info()  { echo "[INFO]  $*"; }

[[ -n "${UE_ROOT:-}" ]] || error "UE_ROOT is not set. Export it or add to your shell profile."
[[ -d "$UE_ROOT" ]]     || error "UE_ROOT directory not found: $UE_ROOT"
[[ -f "$UPROJECT" ]]    || error ".uproject not found at $UPROJECT — has the UE5 project been initialized?"

# Headset vendor: Project1984.Build.cs reads XR_TARGET, the .uproject enables the
# matching plugin. Keep the two in step or the MetaXR module dependency breaks the build.
UPROJECT_XR_TARGET=$(python3 -c 'import json,sys; p={x["Name"]: x.get("Enabled", False) for x in json.load(open(sys.argv[1]))["Plugins"]}; print("pico" if p.get("PICOOpenXR") else "quest")' "$UPROJECT")
XR_TARGET="$(echo "${XR_TARGET:-$UPROJECT_XR_TARGET}" | tr '[:upper:]' '[:lower:]')"
[[ "$XR_TARGET" == "$UPROJECT_XR_TARGET" ]] \
    || error "XR_TARGET=$XR_TARGET but 1984.uproject is set up for $UPROJECT_XR_TARGET. Run: python3 scripts/switch-xr-target.py $XR_TARGET"
export XR_TARGET

PACKAGE_NAME=$(sed -n 's/^PackageName=//p' "$PROJECT_ROOT/Config/DefaultEngine.ini" | head -1 | tr -d '\r')
[[ -n "$PACKAGE_NAME" ]] || error "PackageName not found in Config/DefaultEngine.ini"

UAT="$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh"
[[ -f "$UAT" ]] || error "RunUAT.sh not found at $UAT"

case "$BUILD_CONFIG" in
    Development|Shipping|DebugGame) ;;
    *) error "Invalid build config: $BUILD_CONFIG (use Development|Shipping|DebugGame)" ;;
esac

case "$COOK_FLAVOR" in
    ASTC|Multi) ;;
    *) error "Invalid cook flavor: $COOK_FLAVOR (use ASTC|Multi)" ;;
esac

# -----------------------------------------------------------------------
# Build
# -----------------------------------------------------------------------
mkdir -p "$OUTPUT_DIR"

info "=== 1984 Android Build ==="
info "  Config  : $BUILD_CONFIG"
info "  Flavor  : $COOK_FLAVOR"
info "  XR      : $XR_TARGET ($PACKAGE_NAME)"
info "  Output  : $OUTPUT_DIR"
info "  UE root : $UE_ROOT"
info ""

START_TIME=$(date +%s)

"$UAT" BuildCookRun \
    -project="$UPROJECT" \
    -noP4 \
    -platform=Android \
    -clientconfig="$BUILD_CONFIG" \
    -cook \
    -build \
    -stage \
    -pak \
    -package \
    -cookflavor="$COOK_FLAVOR" \
    -archivedirectory="$OUTPUT_DIR" \
    -archive \
    -verbose

END_TIME=$(date +%s)
ELAPSED=$(( END_TIME - START_TIME ))
info "Build completed in ${ELAPSED}s"

# -----------------------------------------------------------------------
# List output
# -----------------------------------------------------------------------
info ""
info "=== Output files ==="
find "$OUTPUT_DIR" -name "*.apk" -o -name "*.obb" | while read -r f; do
    SIZE=$(du -sh "$f" | cut -f1)
    info "  $SIZE  $f"
done

# -----------------------------------------------------------------------
# Deploy
# -----------------------------------------------------------------------
if [[ "$DEPLOY" == true ]]; then
    info ""
    info "=== Deploying to headset ($XR_TARGET) ==="
    command -v adb &>/dev/null || error "ADB not found — run scripts/setup-android-sdk.sh first."
    DEVICES=$(adb devices | grep -v "^List" | grep "device$" | wc -l)
    [[ "$DEVICES" -gt 0 ]] || error "No Quest device found via ADB. Enable USB debugging and connect the headset."

    APK=$(find "$OUTPUT_DIR" -name "*.apk" | head -1)
    [[ -n "$APK" ]] || error "No APK found in $OUTPUT_DIR"

    info "Installing: $APK"
    adb install -r "$APK"
    info "Launching application..."
    adb shell am start -n "$PACKAGE_NAME/com.epicgames.unreal.GameActivity"
    info "Launched."
fi
