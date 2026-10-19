"""Пакет правок L: IRender_Sector/IRender_Portal — как в openxray.

Слой рендера (перенесён из openxray-android) использует
IRender_Sector::sector_id_t и unique_id. В монолите эти определения живут
в src/xrEngine/Render.h, но без типа идентификатора сектора, а openxray
держит их в src/xrCDB/ISpatial.h (оттуда их берёт и xrCDB).

Чтобы не было двух определений, переносим их в ISpatial.h (как в openxray),
а Render.h подключает ISpatial.h.

Запуск:  python3 tools/fix_batch_l.py
"""
import os

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

log = []


def read(p):
    return open(p, encoding='utf-8', errors='ignore').read()


def write(p, s):
    open(p, 'w', encoding='utf-8').write(s)


# --- 1) ISpatial.h: определения IRender_Portal и IRender_Sector -------------
p = 'src/xrCDB/ISpatial.h'
s = read(p)
if 'class IRender_Sector\n' not in s:
    s = s.replace('''class ISpatial_NODE;
class IRender_Sector;
class ISpatial_DB;''','''class ISpatial_NODE;
class ISpatial_DB;

// XR_MONOLITH_PORT: определения IRender_Portal и IRender_Sector перенесены
// сюда из src/xrEngine/Render.h — так же, как в openxray, откуда взят слой
// рендера. Тип идентификатора сектора нужен и рендеру, и xrCDB.
//////////////////////////////////////////////////////////////////////////
// definition (Portal)
class ENGINE_API IRender_Portal
{
public:
	virtual ~IRender_Portal()
	{
	};
};

//////////////////////////////////////////////////////////////////////////
// definition (Sector)
class ENGINE_API IRender_Sector
{
public:
	using sector_id_t = size_t;
	static auto constexpr INVALID_SECTOR_ID = static_cast<sector_id_t>(-1);

	virtual ~IRender_Sector()
	{
	};
	sector_id_t unique_id{INVALID_SECTOR_ID};
};''')
    write(p, s)
    log.append('xrCDB/ISpatial.h: определения IRender_Portal/IRender_Sector')

# --- 2) Render.h: убрать дубли и подключить ISpatial.h --------------------
p = 'src/xrEngine/Render.h'
s = read(p)
old = '''//////////////////////////////////////////////////////////////////////////
// definition (Portal)
class ENGINE_API IRender_Portal
{
public:
	virtual ~IRender_Portal()
	{
	};
};

//////////////////////////////////////////////////////////////////////////
// definition (Sector)
class ENGINE_API IRender_Sector
{
public:
	virtual ~IRender_Sector()
	{
	};
};

'''
new = '''// XR_MONOLITH_PORT: IRender_Portal и IRender_Sector определены в
// src/xrCDB/ISpatial.h (как в openxray) — оттуда же их берёт слой рендера.

'''
if old in s:
    s = s.replace(old, new, 1)
    if '#include "../xrCDB/ISpatial.h"' not in s:
        s = s.replace('#include "../xrCDB/Frustum.h"',
                      '#include "../xrCDB/Frustum.h"\n'
                      '// XR_MONOLITH_PORT: IRender_Portal / IRender_Sector.\n'
                      '#include "../xrCDB/ISpatial.h"', 1)
    write(p, s)
    log.append('xrEngine/Render.h: определения перенесены в ISpatial.h')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
