#pragma once

// XR_MONOLITH_PORT: xr_fixed_map — из openxray (src/xrCore/Containers/
// FixedMap.h). В монолите есть свой FixedMAP (src/xrCore/FixedMap.h) —
// это разные контейнеры, оба нужны.
#include "xrCore/Containers/FixedMap.h"
// XR_MONOLITH_PORT: SHADER_PASSES_MAX определён в Shader.h; в openxray
// он приходил из общего PCH слоя рендера.
#include "Shader.h"

namespace xray::render::RENDER_NAMESPACE
{
class dxRender_Visual;

namespace R_dsgraph
{
// XR_MONOLITH_PORT: xr_fixed_map (порт openxray) при выделении памяти под
// не-POD значения вызывает allocator::construct(...) как статическую
// функцию, а в монолитном xrCore xalloc::construct — нестатический метод
// (см. src/xrCore/_stl_extensions.h). Свой аллокатор слоя рендера со
// статическими construct/destroy — иначе не компилируется.
template <class T>
struct dsgraph_allocator : xalloc<T>
{
    static void construct(T* p) { ::new ((void*)p) T(); }
    static void destroy(T* p) { p->~T(); }
};

template <class K, class T>
using dsgraph_map = xr_fixed_map<K, T, 2, dsgraph_allocator<xr_fixed_map_node<K, T>>>;

// Elementary types
struct _NormalItem
{
    float ssa;
    dxRender_Visual* pVisual;
};

struct _MatrixItem
{
    float ssa;
    IRenderable* pObject;
    dxRender_Visual* pVisual;
    Fmatrix Matrix; // matrix (copy)
};

struct _MatrixItemS
{
    // Хак для использования списков инициализации
    // Не используем наследование
    // _MatrixItem begin
    float ssa;
    IRenderable* pObject;
    dxRender_Visual* pVisual;
    Fmatrix Matrix; // matrix (copy)
    // _MatrixItem end
    ShaderElement* se;
};

struct _LodItem
{
    float ssa;
    dxRender_Visual* pVisual;
};

// NORMAL
using mapNormalDirect = xr_vector<_NormalItem>;

struct mapNormalItems : public mapNormalDirect
{
    float ssa;
};

using mapNormal_T = dsgraph_map<SPass*, mapNormalItems>;
using mapNormalPasses_T = mapNormal_T[SHADER_PASSES_MAX];

// MATRIX
using mapMatrixDirect = xr_vector<_MatrixItem>;

struct mapMatrixItems : public mapMatrixDirect
{
    float ssa;
};

using mapMatrix_T = dsgraph_map<SPass*, mapMatrixItems>;
using mapMatrixPasses_T = mapMatrix_T[SHADER_PASSES_MAX];

// Top level
using mapSorted_T = xr_fixed_map<float, _MatrixItemS>;
using mapHUD_T    = xr_fixed_map<float, _MatrixItemS>;
using mapLOD_T    = xr_fixed_map<float, _LodItem>;
}
} // namespace xray::render::RENDER_NAMESPACE
