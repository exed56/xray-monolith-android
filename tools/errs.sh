#!/usr/bin/env bash
# Показывает текущие ошибки сборки, сгруппированные по первопричинам.
cd /home/lesad/project/stalker-mobilw/monolith-android
ninja -C build/android -k 0 2>&1 | grep -E "^/home.*error:" \
  | sed 's|.*xray-monolith-android/||' | sort -u > /tmp/opencode/errs.txt
echo "ФАЙЛОВ С ОШИБКАМИ: $(wc -l < /tmp/opencode/errs.txt)"
echo ".o собрано: $(find build/android -name '*.o' | wc -l)"
echo
echo "=== по первой ошибке в каждом файле ==="
cut -d: -f1 /tmp/opencode/errs.txt | sort -u | while read -r f; do
  grep -m1 -F "$f:" /tmp/opencode/errs.txt
done 2>/dev/null | sed "s/'[^']*'/'X'/g" | sort | uniq -c | sort -rn | head -"${1:-25}"
