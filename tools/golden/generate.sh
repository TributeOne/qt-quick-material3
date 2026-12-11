#!/usr/bin/env bash
# Generates the reference pictures and measure files.
#
#   tools/golden/generate.sh [--only <glob over scene ids>] [--check] [--font system] [--impeller]
#
# MATERIAL3_GOLDEN_FLUTTER must hold the path of the `flutter` executable of
# the SDK version named in FLUTTER_VERSION.

set -euo pipefail

main() {
  local here only font check impeller expected sdk actual run target
  here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
  only='*'
  font='roboto'
  check=0
  impeller=0

  while [ $# -gt 0 ]; do
    case "$1" in
      --only)
        [ $# -ge 2 ] || { echo "generate.sh: --only needs a glob over scene ids" >&2; exit 2; }
        only="$2"
        shift 2
        ;;
      --check)
        check=1
        shift
        ;;
      --font)
        [ $# -ge 2 ] || { echo "generate.sh: --font needs a value (roboto or system)" >&2; exit 2; }
        font="$2"
        shift 2
        ;;
      --impeller)
        impeller=1
        shift
        ;;
      -h | --help)
        sed -n '2,8p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
        exit 0
        ;;
      *)
        echo "generate.sh: unknown argument: $1" >&2
        exit 2
        ;;
    esac
  done

  case "$font" in
    roboto) target="$here/reference" ;;
    system) target="$here/local" ;;
    *)
      echo "generate.sh: --font takes roboto or system, not: $font" >&2
      exit 2
      ;;
  esac
  # A look at the other renderer, never the reference: the test engine draws
  # with Impeller instead of the deterministic software renderer.
  local -a renderer=()
  if [ "$impeller" = 1 ]; then
    if [ "$check" = 1 ]; then
      echo "generate.sh: --check compares the committed reference, which is not rendered with Impeller" >&2
      exit 2
    fi
    target="$here/local/impeller"
    [ "$font" = roboto ] || target="$here/local/impeller-$font"
    renderer=(--enable-impeller)
  fi
  if [ "$check" = 1 ] && [ "$font" != roboto ]; then
    echo "generate.sh: --check compares the committed reference, which is set in Roboto" >&2
    exit 2
  fi

  expected="$(tr -d '[:space:]' < "$here/FLUTTER_VERSION")"
  sdk="${MATERIAL3_GOLDEN_FLUTTER:-}"
  if [ -z "$sdk" ]; then
    echo "generate.sh: MATERIAL3_GOLDEN_FLUTTER is not set." >&2
    echo "Set it to the path of the flutter executable of SDK $expected." >&2
    exit 1
  fi
  if [ ! -x "$sdk" ]; then
    echo "generate.sh: MATERIAL3_GOLDEN_FLUTTER is not an executable: $sdk" >&2
    exit 1
  fi
  actual="$("$sdk" --version --machine | sed -n 's/.*"frameworkVersion": *"\([^"]*\)".*/\1/p')"
  if [ "$actual" != "$expected" ]; then
    echo "generate.sh: the SDK at $sdk is version '${actual:-unknown}'," >&2
    echo "but the reference is made with $expected (tools/golden/FLUTTER_VERSION)." >&2
    exit 1
  fi

  cd "$here"
  "$sdk" pub get --offline > /dev/null 2>&1 || "$sdk" pub get

  # Everything is generated into a scratch folder first, so that a failed run
  # leaves the reference as it was.
  run="$here/.run"
  rm -rf "$run"
  mkdir -p "$run"
  "$sdk" test --no-pub ${renderer[@]+"${renderer[@]}"} \
    --dart-define="GOLDEN_OUT=.run" \
    --dart-define="GOLDEN_ONLY=$only" \
    --dart-define="GOLDEN_FONT=$font" \
    test/generate_test.dart

  if [ "$check" = 1 ]; then
    local failed=0 file
    if [ "$only" = '*' ]; then
      diff -rq "$target" "$run" || failed=1
    else
      while IFS= read -r file; do
        cmp -s "$run/$file" "$target/$file" || { echo "differs: $file"; failed=1; }
      done < <(cd "$run" && find . -type f | sed 's|^\./||' | sort)
    fi
    rm -rf "$run"
    if [ "$failed" = 1 ]; then
      echo "generate.sh: the generated files differ from $target" >&2
      exit 1
    fi
    echo "generate.sh: the reference is up to date."
    return
  fi

  if [ "$only" = '*' ]; then
    # A full run replaces the folder, so files of removed scenes disappear.
    rm -rf "$target"
    mv "$run" "$target"
  else
    mkdir -p "$target"
    cp -R "$run/." "$target/"
    rm -rf "$run"
  fi
  echo "generate.sh: wrote $(find "$target" -type f | wc -l | tr -d ' ') files in $target"
}

main "$@"
