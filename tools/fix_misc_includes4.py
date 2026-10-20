"""this-> в inventory_upgrade.h и include IDebugRender.

- functor/functor2/functor3 наследуют functor_base — обращения к его
  членам (parameter, parameter2, parameter3) требуют this->.
- debug_renderer_inline.h: нужен IDebugRender (src/Include/xrRender/DebugRender.h).

Запуск:  python3 tools/fix_misc_includes4.py
"""
import re

p = 'src/xrGame/inventory_upgrade.h'
s = open(p, encoding='utf-8').read()
orig = s
# member declarations — не трогаем
s = s.replace('LPCSTR parameter;', 'LPCSTR parameter;')
s = s.replace('LPCSTR parameter2;', 'LPCSTR parameter2;')
s = s.replace('LPCSTR parameter3;', 'LPCSTR parameter3;')
# использования в вызовах
s = re.sub(r'functr\(\s*parameter\b', 'functr(this->parameter', s)
s = re.sub(r'functr\(\s*this->parameter\s*,', 'functr(this->parameter,', s)
s = re.sub(r'(?<![\w.:>])parameter2\b(?!\s*;)', 'this->parameter2', s)
s = re.sub(r'(?<![\w.:>])parameter3\b(?!\s*;)', 'this->parameter3', s)
if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('inventory_upgrade.h: добавлен this->')

p = 'src/xrGame/debug_renderer_inline.h'
s = open(p, encoding='utf-8').read()
if 'DebugRender.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "../Include/xrRender/DebugRender.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('debug_renderer_inline.h: +DebugRender.h')
