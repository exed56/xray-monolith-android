"""Добавляет include по таблице «символ -> заголовок».

Используется там, где символ встречается в коде, но его объявление не
подключается: на Windows include-ы приходили из общего PCH редактора, на
Android такого PCH нет.

Запуск:  python3 tools/add_includes_by_symbol.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

# символ -> (путь к заголовку относительно каталога модуля, подсказка)
MAP = {
    'smart_cast':      ('xrServerEntities/smart_cast.h', '../xrServerEntities/smart_cast.h'),
    '_abs':            ('xrCore/_std_extensions.h', '../xrCore/_std_extensions.h'),
    'angle_normalize': ('xrCore/vector.h', '../xrCore/vector.h'),
    'Device':          ('xrEngine/device.h', '../xrEngine/device.h'),
    'g_pGameLevel':    ('xrEngine/IGame_Level.h', '../xrEngine/IGame_Level.h'),
    'm_graph':         ('xrGame/game_location_selector.h', '../xrGame/game_location_selector.h'),
    'r_float':         ('xrCore/xr_ini.h', '../xrCore/xr_ini.h'),
    'r_u32':           ('xrCore/xr_ini.h', '../xrCore/xr_ini.h'),
    'm_failed':        ('xrGame/detail_path_manager.h', '../xrGame/detail_path_manager.h'),
    'CSpaceRestriction': ('xrGame/space_restriction.h', '../xrGame/space_restriction.h'),
    'IRenderVisual':   ('Include/xrRender/RenderVisual.h', '../Include/xrRender/RenderVisual.h'),
    'IKinematics':     ('Include/xrRender/Kinematics.h', '../Include/xrRender/Kinematics.h'),
    'ref_shader':      ('Include/xrRender/Shader.h', '../Include/xrRender/Shader.h'),
    'CGameFont':       ('xrEngine/GameFont.h', '../xrEngine/GameFont.h'),
}

# каталоги, в которых ищем файлы
SEARCH = [
    'src', 'src/xrCore', 'src/xrCDB', 'src/xrEngine', 'src/xrGame',
    'src/xrParticles', 'src/xrPhysics', 'src/xrServerEntities', 'src/xrSound',
    'src/xrNetServer', 'src/Include', 'src/Include/xrRender', 'src/Common',
    'src/Layers/xrRender',
]


def find_file(rel):
    for d in SEARCH:
        p = os.path.join(d, rel)
        if os.path.isfile(p):
            return p
    return None


def rel_include(from_dir, target):
    """Путь от каталога файла-источника до заголовка (в стиле проекта)."""
    rel = os.path.relpath(target, from_dir).replace('\\', '/')
    if not rel.startswith('.'):
        rel = './' + rel
    return rel


def main():
    total = 0
    files = 0
    for dp, dn, fn in os.walk('src'):
        dn[:] = [d for d in dn if d not in ('.git',)]
        for f in sorted(fn):
            if not f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            t = open(p, encoding='utf-8', errors='ignore').read()
            orig = t
            for sym, (rel, _hint) in MAP.items():
                if not re.search(r'\b%s\b' % re.escape(sym), t):
                    continue
                target = find_file(rel)
                if not target:
                    continue
                inc = rel_include(dp, target)
                # уже подключён (прямо или через базовое имя файла)?
                base = os.path.basename(target)
                if re.search(r'#include\s*"[^"]*%s"' % re.escape(base), t):
                    continue
                lines = t.split('\n')
                idx = None
                for i, l in enumerate(lines[:40]):
                    if l.startswith('#include'):
                        idx = i
                if idx is None:
                    for i, l in enumerate(lines[:40]):
                        if l.startswith('#pragma once'):
                            idx = i
                            break
                if idx is None:
                    continue
                lines.insert(idx + 1, '#include "%s"' % inc)
                t = '\n'.join(lines)
                total += 1
            if t != orig:
                open(p, 'w', encoding='utf-8').write(t)
                files += 1
    print('добавлено include: %d (файлов: %d)' % (total, files))


if __name__ == '__main__':
    main()
