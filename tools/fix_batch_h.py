"""Пакет правок H: остатки по скриптовому слою, ALife, устройству.

Запуск:  python3 tools/fix_batch_h.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

log = []


def read(p):
    return open(p, encoding='utf-8', errors='ignore').read()


def write(p, s):
    open(p, 'w', encoding='utf-8').write(s)


def sub_once(path, old, new, note):
    if not os.path.exists(path):
        return
    s = read(path)
    if old not in s:
        return
    write(path, s.replace(old, new, 1))
    log.append(note)


def add_include(path, inc, note):
    if not os.path.exists(path):
        return
    s = read(path)
    if inc in s:
        return
    lines = s.split('\n')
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
        return
    lines.insert(idx + 1, '#include "%s"' % inc)
    write(path, '\n'.join(lines))
    log.append(note)


# --- 1) прямое объявление ERestrictorTypes: единый базовый тип -------------
for p, old, new in (
    ('src/xrGame/space_restriction_holder.h', 'enum ERestrictorTypes;',
     'enum ERestrictorTypes : u8;'),
    ('src/xrGame/alife_update_manager.h', 'enum ERestrictorTypes : int;',
     'enum ERestrictorTypes : u8;'),
):
    sub_once(p, old, new, '%s: ERestrictorTypes : u8' % p)

# --- 2) ALife: адрес члена класса вместо затенённого имени ------------------
sub_once('src/xrServerEntities/xrServer_Objects_ALife_Items_script.cpp',
         '.def("has_upgrade", &::has_upgrade)',
         '.def("has_upgrade", &CSE_ALifeInventoryItem::has_upgrade)',
         'ALife_Items_script.cpp: &CSE_ALifeInventoryItem::has_upgrade')

# --- 3) адрес временного IReader -------------------------------------------
sub_once('src/xrServerEntities/script_ini_file_script.cpp',
         '''		(CScriptIniFile*)
		xr_new<CInifile>(
			&IReader(
				(void*)ini_string,
				xr_strlen(ini_string)
			),''',
         '''		(CScriptIniFile*)
		// XR_MONOLITH_PORT: &IReader(...) — адрес временного объекта.
		xr_new<CInifile>(
			&[&]() -> IReader& {
				static IReader reader(
					(void*)ini_string,
					xr_strlen(ini_string)
				);
				return reader;
			}(),''',
         'script_ini_file_script.cpp: именованный IReader')

# --- 4) space_restriction_manager.h: нужен полный тип CSpaceRestriction ----
add_include('src/xrGame/space_restriction_manager.h', 'space_restriction.h',
            'space_restriction_manager.h: +space_restriction.h')

# --- 5) object_factory_register.cpp: остальные заголовки xrGame ------------
p = 'src/xrServerEntities/object_factory_register.cpp'
s = read(p)
for h in ('spectator.h', 'custom_target.h', 'explosive.h', 'grenade.h',
          'space_restrictor.h', 'inventory_item.h', 'actor.h', 'level.h',
          'gamepersistent.h', 'hudmanager.h'):
    s = s.replace('#\tinclude "%s"' % h, '#\tinclude "../xrGame/%s"' % h)
write(p, s)
log.append('object_factory_register.cpp: пути к заголовкам xrGame')

# --- 6) xrXMLParser.cpp: DllMain только для Windows ------------------------
p = 'src/xrXMLParser/xrXMLParser.cpp'
s = read(p)
if 'DLL_PROCESS_ATTACH' in s:
    m = re.search(r'(BOOL|WINAPI|int)\s+WINAPI\s+DllMain|DllMain\s*\(', s)
    if m:
        start = s.rfind('\n', 0, m.start()) + 1
        i = s.index('{', m.start())
        depth = 0
        k = i
        while k < len(s):
            if s[k] == '{':
                depth += 1
            elif s[k] == '}':
                depth -= 1
                if depth == 0:
                    break
            k += 1
        end = k + 1
        body = s[start:end]
        if '#ifdef _WIN32' not in body:
            s = (s[:start] + '#ifdef _WIN32\n'
                 '// XR_MONOLITH_PORT: DllMain — только для Windows.\n'
                 + body + '\n#endif\n' + s[end:])
            write(p, s)
            log.append('xrXMLParser.cpp: DllMain под #ifdef _WIN32')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
