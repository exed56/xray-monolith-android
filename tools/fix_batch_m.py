"""Пакет правок M: мост между API xrCDB монолита и слоем рендера openxray.

Слой рендера перенесён из openxray-android и работает с API xrCDB openxray:
    * SpatialData (с sector_id — целым числом) вместо _spatial с указателем
      на сектор;
    * GetSpatialData();
    * spatial_updatesector(sector_id);
    * SpatialBase — базовый класс пространственных объектов.

В xrCDB монолита всё это выглядит иначе (ISpatial — конкретный класс,
у _spatial есть IRender_Sector* sector, а SpatialBase нет вовсе).

Правки аддитивные: старое API монолита продолжает работать, новое
добавляется рядом. Значение sector_id поддерживается в sync с указателем
на сектор.

Запуск:  python3 tools/fix_batch_m.py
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


# --- 1) ISpatial.h: sector_id, GetSpatialData, dcast_SpatialBase -----------
p = 'src/xrCDB/ISpatial.h'
s = read(p)

if 'sector_id_t sector_id;' not in s:
    s = s.replace('''		ISpatial_NODE* node_ptr; // Cached parent node for "empty-members" optimization
		IRender_Sector* sector;''','''		ISpatial_NODE* node_ptr; // Cached parent node for "empty-members" optimization
		IRender_Sector* sector;
		// XR_MONOLITH_PORT: слой рендера (из openxray) работает с сектором
		// как с целым числом — sector_id. Значение держится в sync с sector.
		IRender_Sector::sector_id_t sector_id;''')
    log.append('xrCDB/ISpatial.h: в _spatial добавлен sector_id')

if 'GetSpatialData()' not in s:
    s = s.replace('''public:
	BOOL spatial_inside();
	void spatial_updatesector_internal();''','''public:
	// XR_MONOLITH_PORT: доступ к данным пространства в виде, который ожидает
	// слой рендера openxray (SpatialData). Возвращаем _spatial — набор полей
	// совпадает, различается только представление сектора.
	ICF _spatial& GetSpatialData() { return spatial; }
	ICF const _spatial& GetSpatialData() const { return spatial; }

	// XR_MONOLITH_PORT: слой рендера вызывает spatial_updatesector с номером
	// сектора (в openxray сектор — целое число).
	virtual void spatial_updatesector(IRender_Sector::sector_id_t sector_id)
	{
		spatial.sector_id = sector_id;
	}

	// XR_MONOLITH_PORT: базовый класс пространственных объектов (в openxray
	// он есть, в монолите — нет).
	virtual SpatialBase* dcast_SpatialBase() { return nullptr; }

	BOOL spatial_inside();
	void spatial_updatesector_internal();''')
    log.append('xrCDB/ISpatial.h: GetSpatialData/spatial_updatesector/dcast_SpatialBase')

if 'class SpatialBase' not in s:
    s = s.replace('''//////////////////////////////////////////////////////////////////////////
class ISpatial_NODE
{''','''//////////////////////////////////////////////////////////////////////////
// XR_MONOLITH_PORT: SpatialBase — базовый класс пространственных объектов.
// В openxray (откуда взят слой рендера) он есть, в монолите — нет.
// Наследуем ISpatial, чтобы минимально расширить API xrCDB.
class XRCDB_API SpatialBase : public ISpatial
{
public:
	virtual SpatialBase* dcast_SpatialBase() override { return this; }
};

//////////////////////////////////////////////////////////////////////////
class ISpatial_NODE
{''')
    # нужно предварительное объявление SpatialBase до ISpatial
    s = s.replace('''class IRenderable;
class IRender_Light;''','''class IRenderable;
class IRender_Light;
class SpatialBase;''')
    log.append('xrCDB/ISpatial.h: добавлен SpatialBase')

write(p, s)

# --- 2) ISpatial.cpp: синхронизация sector_id ------------------------------
p = 'src/xrCDB/ISpatial.cpp'
s = read(p)
if 'spatial.sector_id' not in s:
    s = s.replace('''	spatial.type &= ~STYPEFLAG_INVALIDSECTOR;
	if (S) spatial.sector = S;''','''	spatial.type &= ~STYPEFLAG_INVALIDSECTOR;
	if (S)
	{
		spatial.sector = S;
		// XR_MONOLITH_PORT: слой рендера (openxray) оперирует номером сектора.
		spatial.sector_id = S->unique_id;
	}''')
    write(p, s)
    log.append('xrCDB/ISpatial.cpp: sector_id синхронизируется с sector')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
