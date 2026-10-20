#ifndef XRENGINE_ISPATIAL_H_INCLUDED
#define XRENGINE_ISPATIAL_H_INCLUDED

//#pragma once
#include "../xrCore/xrPool.h"

#include "xr_collide_defs.h"

#pragma pack(push,4)

/*
Requirements:
0. Generic
	* O(1) insertion
		- radius completely determines	"level"
		- position completely detemines "node"
	* O(1) removal
	* 
1. Rendering
	* Should live inside spatial DB
	* Should have at least "bounding-sphere" or "bounding-box"
	* Should have pointer to "sector" it lives in
	* Approximate traversal order relative to point ("camera")
2. Spatial queries
	* Should live inside spatial DB
	* Should have at least "bounding-sphere" or "bounding-box"
*/

const float c_spatial_min = 8.f;

//////////////////////////////////////////////////////////////////////////
enum
{
	STYPE_RENDERABLE = (1 << 0),
	STYPE_LIGHTSOURCE = (1 << 1),
	STYPE_COLLIDEABLE = (1 << 2),
	STYPE_VISIBLEFORAI = (1 << 3),
	STYPE_REACTTOSOUND = (1 << 4),
	STYPE_PHYSIC = (1 << 5),
	STYPE_OBSTACLE = (1 << 6),
	STYPE_SHAPE = (1 << 7),
	STYPE_LIGHTSOURCEHEMI = (1 << 8),
#ifdef SPATIAL_CHANGE
	STYPE_FEELVISIONIGNORE = (1 << 9),
#endif

	STYPEFLAG_INVALIDSECTOR = (1 << 16)
};

//////////////////////////////////////////////////////////////////////////
// Comment: 
//		ordinal objects			- renderable?, collideable?, visibleforAI?
//		physical-decorations	- renderable, collideable
//		lights					- lightsource
//		particles(temp-objects)	- renderable
//		glow					- renderable
//		sound					- ???
//////////////////////////////////////////////////////////////////////////
//class 				IRender_Sector;
//class 				ISpatial;
//class 				ISpatial_NODE;
//class 				ISpatial_DB;

//////////////////////////////////////////////////////////////////////////
// Fast type conversion
//class 			CObject;
//class 			IRenderable;
//class 			IRender_Light;
//
//namespace Feel { class Sound; }

//////////////////////////////////////////////////////////////////////////
class ISpatial_NODE;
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
};

namespace Feel
{
	class Sound;
}

class IRenderable;
class IRender_Light;
class CObject;
class SpatialBase;

class XRCDB_API ISpatial
{
private:
	Fvector last_sector_point;
public:
	struct _spatial
	{
		u32 type;
		Fsphere sphere;
		Fvector node_center; // Cached node center for TBV optimization
		float node_radius; // Cached node bounds for TBV optimization
		ISpatial_NODE* node_ptr; // Cached parent node for "empty-members" optimization
		IRender_Sector* sector;
		// XR_MONOLITH_PORT: слой рендера (из openxray) работает с сектором
		// как с целым числом — sector_id. Значение держится в sync с sector.
		IRender_Sector::sector_id_t sector_id;
		ISpatial_DB* space; // allow different spaces

		_spatial() : type(0)
		{
		} // safe way to enhure type is zero before any contstructors takes place
	} spatial;

public:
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
	void spatial_updatesector_internal();
public:
	virtual void spatial_register();
	virtual void spatial_unregister();
	BENCH_SEC_SCRAMBLEVTBL2
	virtual void spatial_move();
	virtual Fvector spatial_sector_point() { return spatial.sphere.P; }
	ICF void spatial_updatesector()
	{
		if (0 == (spatial.type & STYPEFLAG_INVALIDSECTOR)) return;
		spatial_updatesector_internal();
	};

	virtual CObject* dcast_CObject() { return 0; }
	virtual Feel::Sound* dcast_FeelSound() { return 0; }
	virtual IRenderable* dcast_Renderable() { return 0; }
	virtual IRender_Light* dcast_Light() { return 0; }

	// demonized: Check if eligible for bone calc optimizations
	virtual bool canOptimizeCalculateBones() { return true; }

	ISpatial(ISpatial_DB* space);
	virtual ~ISpatial();
};

//////////////////////////////////////////////////////////////////////////
// XR_MONOLITH_PORT: SpatialBase — базовый класс пространственных объектов.
// В openxray (откуда взят слой рендера) он есть, в монолите — нет.
class XRCDB_API SpatialBase : public ISpatial
{
public:
	virtual SpatialBase* dcast_SpatialBase() override { return this; }
};


//////////////////////////////////////////////////////////////////////////
//class ISpatial_NODE;
class ISpatial_NODE
{
public:
	// XR_MONOLITH_PORT: на x64 __w64 unsigned — 32-битный тип, приведение
	// указателя к нему срезает половину адреса. На 64-битной платформе ptrt
	// обязан быть полноразмерным.
#if defined(__LP64__) || defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__)
	typedef uintptr_t ptrt;
#else
	typedef __w64 unsigned ptrt;
#endif
public:
	ISpatial_NODE* parent; // parent node for "empty-members" optimization
	ISpatial_NODE* children [8]; // children nodes
	xr_vector<ISpatial*> items; // own items
public:
	void _init(ISpatial_NODE* _parent);
	void _remove(ISpatial* _S);
	void _insert(ISpatial* _S);

	BOOL _empty()
	{
		return items.empty() && (
			0 == (
				ptrt(children[0]) | ptrt(children[1]) |
				ptrt(children[2]) | ptrt(children[3]) |
				ptrt(children[4]) | ptrt(children[5]) |
				ptrt(children[6]) | ptrt(children[7])
			)
		);
	}
};

////////////


//template <class T, int granularity>
//class	poolSS;
#ifndef	DLL_API
#	define DLL_API					__declspec(dllimport)
#endif // #ifndef	DLL_API

//////////////////////////////////////////////////////////////////////////
class XRCDB_API ISpatial_DB
{
private:
	xrCriticalSection cs;

	poolSS<ISpatial_NODE, 128> allocator;

	xr_vector<ISpatial_NODE*> allocator_pool;
	ISpatial* rt_insert_object;
public:
	ISpatial_NODE* m_root;
	Fvector m_center;
	float m_bounds;
	xr_vector<ISpatial*>* q_result;
	u32 stat_nodes;
	u32 stat_objects;
	CStatTimer stat_insert;
	CStatTimer stat_remove;
private:
	IC u32 _octant(u32 x, u32 y, u32 z) { return z * 4 + y * 2 + x; }
	IC u32 _octant(Fvector& base, Fvector& rel)
	{
		u32 o = 0;
		if (rel.x > base.x) o += 1;
		if (rel.y > base.y) o += 2;
		if (rel.z > base.z) o += 4;
		return o;
	}

	ISpatial_NODE* _node_create();
	void _node_destroy(ISpatial_NODE* & P);

	void _insert(ISpatial_NODE* N, Fvector& n_center, float n_radius);
	void _remove(ISpatial_NODE* N, ISpatial_NODE* N_sub);
public:
	ISpatial_DB();
	~ISpatial_DB();

	// managing
	void initialize(Fbox& BB);
	//void							destroy			();
	void insert(ISpatial* S);
	void remove(ISpatial* S);
	void update(u32 nodes = 8);
	BOOL verify();

public:
	enum
	{
		O_ONLYFIRST = (1 << 0),
		O_ONLYNEAREST = (1 << 1),
		O_ORDERED = (1 << 2),
		O_force_u32 = u32(-1)
	};

	// query
	void q_ray(xr_vector<ISpatial*>& R, u32 _o, u32 _mask_and, const Fvector& _start, const Fvector& _dir,
	           float _range);
	void q_box(xr_vector<ISpatial*>& R, u32 _o, u32 _mask_or, const Fvector& _center, const Fvector& _size);
	void q_sphere(xr_vector<ISpatial*>& R, u32 _o, u32 _mask_or, const Fvector& _center, const float _radius);
	void q_frustum(xr_vector<ISpatial*>& R, u32 _o, u32 _mask_or, const CFrustum& _frustum);
};

XRCDB_API extern ISpatial_DB* g_SpatialSpace;
XRCDB_API extern ISpatial_DB* g_SpatialSpacePhysic;

#pragma pack(pop)

#endif // #ifndef XRENGINE_ISPATIAL_H_INCLUDED
