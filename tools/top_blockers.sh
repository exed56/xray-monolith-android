#!/usr/bin/env bash
# top_blockers.sh — заголовки, которые блокируют больше всего файлов.
#
# Берёт лог сборки, для каждой падающей единицы компиляции находит первый
# файл, в котором возникла ошибка, и считает, сколько файлов он блокирует.
set -e
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

LOG=/tmp/opencode/last_build.log
ninja -C build/android -k 0 > "$LOG" 2>&1 || true

python3 - "$LOG" <<'PYEOF'
import re
import sys
from collections import Counter

log = open(sys.argv[1], encoding='utf-8', errors='ignore').read()

# разбиваем лог на блоки по FAILED
blocks = log.split('\nFAILED: ')
hdr = Counter()
for b in blocks[1:]:
    first = b.split('\n')[0]
    errs = re.findall(r'^(/[^\s:]+\.(?:cpp|h|hpp|inl)):\d+:\d+: error:', b, re.M)
    if not errs:
        continue
    hdr[errs[0]] += 1

for f, n in hdr.most_common(int(sys.argv[2]) if len(sys.argv) > 2 else 20):
    print('%4d  %s' % (n, f.replace('/home/lesad/project/stalker-mobilw/monolith-android/', '')))
PYEOF
