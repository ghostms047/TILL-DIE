#!/usr/bin/env bash
# Cook and package TILL DIE for Android.
#
# Used by .github/workflows/build-android.yml and usable directly on a machine
# with Unreal Engine 5.4 + the Android toolchain installed:
#
#   UE_ROOT="/c/Program Files/Epic Games/UE_5.4" bash ci/build_apk.sh
#
# Environment:
#   UE_ROOT          Unreal Engine 5.4 install directory (required)
#   CONFIGURATION    Development (default) or Shipping
#   TEXTURE_FORMAT   ASTC (default) or Multi
#   OUTPUT_DIR       archive directory (default: <repo>/Build/AndroidCI)
#   PROJECT_FILE     defaults to <repo>/TILLDIE.uproject

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJECT_FILE="${PROJECT_FILE:-$REPO_ROOT/TILLDIE.uproject}"
OUTPUT_DIR="${OUTPUT_DIR:-$REPO_ROOT/Build/AndroidCI}"
CONFIGURATION="${CONFIGURATION:-Development}"
TEXTURE_FORMAT="${TEXTURE_FORMAT:-ASTC}"

if [ -z "${UE_ROOT:-}" ]; then
	echo "error: UE_ROOT is not set (path to the Unreal Engine 5.4 installation)." >&2
	exit 1
fi

if [ ! -f "$PROJECT_FILE" ]; then
	echo "error: project file not found: $PROJECT_FILE" >&2
	exit 1
fi

case "$(uname -s)" in
	MINGW* | MSYS* | CYGWIN*)
		RUN_UAT="$UE_ROOT/Engine/Build/BatchFiles/RunUAT.bat"
		;;
	*)
		RUN_UAT="$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh"
		;;
esac

if [ ! -f "$RUN_UAT" ]; then
	echo "error: RunUAT not found at $RUN_UAT" >&2
	exit 1
fi

rm -rf "$OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR"

ARGS=(
	BuildCookRun
	"-project=$PROJECT_FILE"
	-noP4
	-platform=Android
	-targetplatform=Android
	"-clientconfig=$CONFIGURATION"
	"-cookflavor=$TEXTURE_FORMAT"
	-cook
	-build
	-stage
	-pak
	-package
	-archive
	"-archivedirectory=$OUTPUT_DIR"
	-utf8output
	-unattended
	-nodebuginfo
	-prereqs
)

if [ "$CONFIGURATION" = "Shipping" ]; then
	# UE 5.4 requires a signed package for Shipping. The keystore is read from
	# Project Settings > Platforms > Android (AndroidRuntimeSettings), so it must
	# be configured on the build machine; see docs/CI_APK.md.
	ARGS+=(-distribution)
fi

echo "Running: $RUN_UAT ${ARGS[*]}"
"$RUN_UAT" "${ARGS[@]}"

APK_PATH="$(find "$OUTPUT_DIR" -type f -name '*.apk' | sort | head -n 1)"
if [ -z "$APK_PATH" ]; then
	echo "error: packaging finished but no .apk was produced under $OUTPUT_DIR" >&2
	find "$OUTPUT_DIR" -maxdepth 3 -type f | head -n 40 >&2 || true
	exit 1
fi

# Copy into a stable location so CI can reference a relative path.
ARTIFACT_DIR="$OUTPUT_DIR/apk"
mkdir -p "$ARTIFACT_DIR"
cp "$APK_PATH" "$ARTIFACT_DIR/"
ARTIFACT_APK="$ARTIFACT_DIR/$(basename "$APK_PATH")"

printf '%s\n' "$ARTIFACT_APK" > "$OUTPUT_DIR/apk-path.txt"

echo "APK: $ARTIFACT_APK"
echo "Size: $(du -h "$ARTIFACT_APK" | cut -f 1)"

if [ -n "${GITHUB_ENV:-}" ]; then
	echo "APK_PATH=$ARTIFACT_APK" >> "$GITHUB_ENV"
fi
