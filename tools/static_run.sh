#!/usr/bin/env bash
# One static-analysis run, as the static-analysis workflow does it (also usable by hand):
#   tools/static_run.sh <source root> <build dir with compile_commands.json> "<.cpp files for clang-tidy>" <name>
# writes <name>_cppcheck.txt and <name>_tidy.txt into the current folder. Files that do not exist here are skipped (a file a
# pull request adds has no base version). Findings never make it fail: tools/static_findings.py decides what blocks.
set -u
ROOT="$1"; BUILD="$2"; FILES="$3"; NAME="$4"
CHECKS="${TIDY_CHECKS:--*,bugprone-*,-bugprone-easily-swappable-parameters,-bugprone-narrowing-conversions,performance-*,clang-analyzer-*,-clang-analyzer-optin.performance.Padding,-performance-enum-size,-bugprone-empty-catch,-bugprone-switch-missing-default-case}"
HEADERS="${TIDY_HEADERS:-^.*/(src|src_radio|src_audio_book)/[A-Za-z0-9_]+\.h\$}"

cppcheck --std=c++17 --enable=warning,performance,portability --inline-suppr --quiet \
  --suppress=missingIncludeSystem --suppress=unusedFunction \
  -i "$ROOT/third_party" --suppress='*:*third_party*' -I "$ROOT/src" -I "$ROOT/src_radio" -I "$ROOT/src_audio_book" \
  --template='{file}:{line}: [{severity}] {id}: {message}' \
  "$ROOT/src" "$ROOT/src_radio" "$ROOT/src_audio_book" 2> "${NAME}_cppcheck.txt" || true

: > "${NAME}_tidy.txt"
EXIST=""
for f in $FILES; do [ -f "$ROOT/$f" ] && EXIST="$EXIST $ROOT/$f"; done
if [ -n "$EXIST" ]; then
  # shellcheck disable=SC2086
  clang-tidy -p "$BUILD" --quiet --checks="$CHECKS" --header-filter="$HEADERS" $EXIST > "${NAME}_tidy.txt" 2>&1 || true
fi
exit 0
