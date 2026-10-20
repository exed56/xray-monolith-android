"""Добавляет макрос R_ASSERT1_CURE (в монолите он есть, в openxray — нет).

R_ASSERT1_CURE(expr, { ... }) — проверка с «лечащим» блоком: если условие
не выполнено, выполняется блок и функция возвращает управление.

Запуск:  python3 tools/fix_r_assert1_cure.py
"""
import re

p = 'src/xrCore/xrDebug_macros.h'
s = open(p, encoding='utf-8').read()

if 'R_ASSERT1_CURE' in s:
    print('уже определён')
else:
    anchor = '# define R_ASSERT(expr)'
    block = '''// XR_MONOLITH_PORT: макрос есть в монолите, в openxray — нет. Проверка с
// «лечащим» блоком: если условие не выполнено, выполняется блок (обычно
// return).
#ifndef R_ASSERT1_CURE
# define R_ASSERT1_CURE(expr, cure) do { if (!(expr)) { cure; } } while(0)
#endif

'''
    if anchor in s:
        s = s.replace(anchor, block + anchor, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('xrDebug_macros.h: добавлен R_ASSERT1_CURE')
    else:
        print('якорь не найден')
