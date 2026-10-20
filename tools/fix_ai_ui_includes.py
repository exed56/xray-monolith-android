"""Точечные правки: недостающие include в inline-файлах ИИ и UI.

- memory_manager_inline.h: нужны CEnemyManager и CVisualMemoryManager.
- ScriptXMLInit.h: нужен CUIXml.
- UIGameMP.h: базовый класс CUIGameMap — нужен его заголовок.

Запуск:  python3 tools/fix_ai_ui_includes.py
"""
import re

JOBS = {
    'src/xrGame/memory_manager_inline.h': ['enemy_manager.h', 'visual_memory_manager.h'],
    'src/xrGame/ScriptXMLInit.h': ['ui/UIXml.h'],
    'src/xrGame/UIGameMP.h': ['UIGameMap.h'],
}

for path, incs in JOBS.items():
    try:
        s = open(path, encoding='utf-8').read()
    except OSError:
        print('нет файла:', path)
        continue
    changed = False
    for inc in incs:
        if ('#include "%s"' % inc) in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if not m:
            continue
        s = s[:m.end()] + '#include "%s"\n' % inc + s[m.end():]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)
