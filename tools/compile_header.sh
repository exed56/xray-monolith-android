#!/usr/bin/env bash
# compile_header.sh — компилирует один заголовок в одиночку и показывает ошибки.
#
#   ./tools/compile_header.sh src/xrGame/ai/monsters/basemonster/base_monster.h
#
# Быстрее, чем полная сборка: показывает первые проблемы в конкретном
# заголовке, а не каскад по сотням файлов.
set -e
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

HDR="$1"
[ -z "$HDR" ] && { echo "usage: $0 <header>"; exit 1; }

# берём реальные флаги сборки из ninja
CMD_FILE=/tmp/opencode/_ch_cmd.sh
ninja -C build/android -t commands 2>/dev/null \
  | grep 'character_info.cpp.o' | head -1 \
  | sed 's| -o [^ ]*\.o | -fsyntax-only |; s| -c .*$||' > "$CMD_FILE"

TMP=$(mktemp /tmp/opencode/_hdr_XXXX.cpp)
{
  echo '#include "xrCore.h"'
  echo "#include \"$ROOT/$HDR\""
  echo 'int main(){return 0;}'
} > "$TMP"

CMD=$(cat "$CMD_FILE")
eval "$CMD \"$TMP\"" 2>&1 | grep -E "error:" | sed "s|$ROOT/||" | head -"${2:-15}"
rm -f "$TMP"
