#!/usr/bin/env bash
# Builds, opens or checks the counter gallery.
#
#   tools/gallery_reference/run.sh --macos    release build for this Mac, then opens it
#   tools/gallery_reference/run.sh --ios      release build for a device, signed (README.md)
#   tools/gallery_reference/run.sh --check    analyze, format check, tests, check_pages.py,
#                                             gen_icon_list.py --check
#
# MATERIAL3_GOLDEN_FLUTTER must hold the path of the `flutter` executable of
# the SDK version named in tools/golden/FLUTTER_VERSION, as for tools/golden.

set -euo pipefail

main() {
  local here mode expected sdk actual dart app
  here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

  if [ $# -ne 1 ]; then
    echo "run.sh: give one of --macos, --ios, --check" >&2
    exit 2
  fi
  case "$1" in
    --macos | --ios | --check) mode="$1" ;;
    -h | --help)
      sed -n '2,10p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
      exit 0
      ;;
    *)
      echo "run.sh: unknown argument: $1" >&2
      exit 2
      ;;
  esac

  # The same check as tools/golden/generate.sh: one SDK version for both
  expected="$(tr -d '[:space:]' < "$here/../golden/FLUTTER_VERSION")"
  sdk="${MATERIAL3_GOLDEN_FLUTTER:-}"
  if [ -z "$sdk" ]; then
    echo "run.sh: MATERIAL3_GOLDEN_FLUTTER is not set." >&2
    echo "Set it to the path of the flutter executable of SDK $expected." >&2
    exit 1
  fi
  if [ ! -x "$sdk" ]; then
    echo "run.sh: MATERIAL3_GOLDEN_FLUTTER is not an executable: $sdk" >&2
    exit 1
  fi
  actual="$("$sdk" --version --machine | sed -n 's/.*"frameworkVersion": *"\([^"]*\)".*/\1/p')"
  if [ "$actual" != "$expected" ]; then
    echo "run.sh: the SDK at $sdk is version '${actual:-unknown}'," >&2
    echo "but the counter gallery is built with $expected (tools/golden/FLUTTER_VERSION)." >&2
    exit 1
  fi
  dart="$(dirname "$sdk")/dart"

  cd "$here"
  "$sdk" pub get --offline > /dev/null 2>&1 || "$sdk" pub get

  case "$mode" in
    --macos)
      "$sdk" build macos --release
      open "$here/build/macos/Build/Products/Release/material3_gallery_reference.app"
      ;;
    --ios)
      if [ ! -f "$here/ios/Flutter/Identity.local.xcconfig" ]; then
        echo "run.sh: ios/Flutter/Identity.local.xcconfig is missing: it names your" >&2
        echo "bundle identifier and team (README.md, \"Running\")." >&2
        exit 1
      fi
      "$sdk" build ios --release
      app="$here/build/ios/iphoneos/Runner.app"
      echo "run.sh: built $app"
      ;;
    --check)
      "$sdk" analyze
      "$dart" format --output=none --set-exit-if-changed lib test
      "$sdk" test --no-pub
      python3 "$here/check_pages.py"
      python3 "$here/gen_icon_list.py" --check
      ;;
  esac
}

main "$@"
