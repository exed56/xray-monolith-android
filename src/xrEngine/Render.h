#ifndef _RENDER_H_
#define _RENDER_H_
#include "../xrCore/xr_resource.h"

#include "../xrCDB/Frustum.h"
// XR_MONOLITH_PORT: IRender_Portal / IRender_Sector.
#include "../xrCDB/ISpatial.h"
// XR_MONOLITH_PORT: CStatTimer — из xrCore/FTimer.h; используется в
// RenderStatistics.
#include "../xrCore/FTimer.h"
#include "vis_common.h"
//#include "../Layers/xrRender/IRenderDetailModel.h"

#include "../Include/xrAPI/xrAPI.h"
#include "../Include/xrRender/FactoryPtr.h"
#include "../Include/xrRender/RenderVisual.h"
#include "../Include/xrRender/Kinematics.h"
#include "./GameFont.h"
class IUIShader;
typedef FactoryPtr<IUIShader> wm_shader;
//#include "../Include/xrRender/WallMarkArray.h"

#ifdef _EDITOR
//. #error you cant include this file in borland
#endif
// refs
// XR_MONOLITH_PORT: доступ к данным отрисовки (dsgraph) — из монолита.
struct dsRenderData;

class ENGINE_API IRenderable;
//class ENGINE_API IRenderVisual;

//class ENGINE_API IBlender;
//class ENGINE_API CSkeletonWallmark;
//class ENGINE_API CKinematics;
struct ENGINE_API FSlideWindowItem;

// Igor
class IRenderVisual;
class IKinematics;
class CGameFont;
//class IRenderDetailModel;

#ifndef _EDITOR
extern const float fLightSmoothFactor;
#else
const float fLightSmoothFactor = 4.f;
#endif
//////////////////////////////////////////////////////////////////////////
// definition (Dynamic Light)
class ENGINE_API IRender_Light : public xr_resource
{
public:
	enum LT
	{
		DIRECT = 0,
		POINT = 1,
		SPOT = 2,
		OMNIPART = 3,
		REFLECTED = 4,
	};

public:
	virtual void set_type(LT type) = 0;
	virtual void set_active(bool) = 0;
	virtual bool get_active() = 0;
	virtual void set_shadow(bool) = 0;
	virtual void set_volumetric(bool) = 0;
	virtual void set_volumetric_quality(float) = 0;
	virtual void set_volumetric_intensity(float) = 0;
	virtual void set_volumetric_distance(float) = 0;

	virtual void set_indirect(bool)
	{
	};
	// XR_MONOLITH_PORT: сигнатура как в openxray (без eps) — слой рендера
	// переопределяет эти методы.
	virtual void set_position(const Fvector& P) = 0;
		virtual void set_rotation(const Fvector& D, const Fvector& R) = 0;
	virtual void set_cone(float angle) = 0;
	virtual void set_range(float R) = 0;
	virtual void set_virtual_size(float R) = 0;
	virtual void set_texture(LPCSTR name) = 0;
	virtual void set_color(const Fcolor& C) = 0;
	virtual void set_color(float r, float g, float b) = 0;
	virtual void set_hud_mode(bool b) = 0;
	virtual bool get_hud_mode() = 0;
		// XR_MONOLITH_PORT: расширение Anomaly, в слое рендера openxray его
	// нет — оставляем необязательным.
	virtual void set_is_playerlight(bool b) {}
	virtual ~IRender_Light();
};

struct ENGINE_API resptrcode_light : public resptr_base<IRender_Light>
{
	void destroy() { _set(NULL); }
};

typedef resptr_core<IRender_Light, resptrcode_light> ref_light;

//////////////////////////////////////////////////////////////////////////
// definition (Dynamic Glow)
class ENGINE_API IRender_Glow : public xr_resource
{
public:
	virtual void set_active(bool) = 0;
	virtual bool get_active() = 0;
	virtual void set_position(const Fvector& P, const float eps = EPS_L) = 0;
	virtual void set_direction(const Fvector& P) = 0;
	virtual void set_radius(float R) = 0;
	virtual void set_texture(LPCSTR name) = 0;
	virtual void set_color(const Fcolor& C) = 0;
	virtual void set_color(float r, float g, float b) = 0;
	virtual ~IRender_Glow();
};

struct ENGINE_API resptrcode_glow : public resptr_base<IRender_Glow>
{
	void destroy() { _set(NULL); }
};

typedef resptr_core<IRender_Glow, resptrcode_glow> ref_glow;

//////////////////////////////////////////////////////////////////////////
// definition (Per-object render-specific data)
class ENGINE_API IRender_ObjectSpecific
{
public:
	enum mode
	{
		TRACE_LIGHTS = (1 << 0),
		TRACE_SUN = (1 << 1),
		TRACE_HEMI = (1 << 2),
		TRACE_ALL = (TRACE_LIGHTS | TRACE_SUN | TRACE_HEMI),
	};

public:
	virtual void force_mode(u32 mode) = 0;
	virtual float get_luminocity() = 0;
	virtual float get_luminocity_hemi() = 0;
	virtual float* get_luminocity_hemi_cube() = 0;

	virtual ~IRender_ObjectSpecific()
	{
	};
};

// XR_MONOLITH_PORT: IRender_Portal и IRender_Sector определены в
// src/xrCDB/ISpatial.h (как в openxray) — оттуда же их берёт слой рендера.

//////////////////////////////////////////////////////////////////////////
// definition (Target)
class ENGINE_API IRender_Target
{
public:
	virtual void set_blur(float f) = 0;
	virtual void set_gray(float f) = 0;
	virtual void set_duality_h(float f) = 0;
	virtual void set_duality_v(float f) = 0;
	virtual void set_noise(float f) = 0;
	virtual void set_noise_scale(float f) = 0;
	virtual void set_noise_fps(float f) = 0;
	virtual void set_color_base(u32 f) = 0;
	virtual void set_color_gray(u32 f) = 0;
	//virtual void set_color_add (u32 f) = 0;
	virtual void set_color_add(const Fvector& f) = 0;
	virtual u32 get_width() = 0;
	virtual u32 get_height() = 0;
	virtual void set_cm_imfluence(float f) = 0;
	virtual void set_cm_interpolate(float f) = 0;
	virtual void set_cm_textures(const shared_str& tex0, const shared_str& tex1) = 0;

	virtual ~IRender_Target()
	{
	};
};

// XR_MONOLITH_PORT: предварительные объявления, добавленные в openxray при
// модернизации слоя рендера.
struct SDL_Window;
struct SPPInfo;
class IGameFont;
class IPerformanceAlert;

//////////////////////////////////////////////////////////////////////////
// definition (Renderer)
// XR_MONOLITH_PORT: типы, добавленные в openxray при модернизации слоя рендера
// (см. openxray-android/src/xrEngine/Render.h).
// ImTextureID приходит из imgui; здесь нужен только как тип поля.
#include <imgui.h>

struct xrImTextureData
{
	ImTextureID texture{};
	Fvector2 size{};
};

enum class DeviceState
{
	Normal = 0,
	Lost,
	NeedReset
};

class ENGINE_API IRender
{
public:
    struct RenderStatistics
    {
        CStatTimer Culling; // portal traversal, frustum culling, entities "renderable_Render"
        CStatTimer Animation; // skeleton calculation
        CStatTimer Primitives; // actual primitive rendering
        CStatTimer Wait; // ...waiting something back (queries results, etc.)
        CStatTimer WaitS; // ...frame-limit sync
        CStatTimer RenderTargets; // ...render-targets
        CStatTimer Skinning; // ...skinning
        CStatTimer DetailVisibility; // ...details visibility detection
        CStatTimer DetailRender; // ...details rendering
        CStatTimer DetailCache; // ...details slot cache access
        u32 DetailCount; // ...number of DT-elements
        CStatTimer Wallmarks; // ...wallmark sorting, rendering
        u32 StaticWMCount; // ...number of static wallmark
        u32 DynamicWMCount; // ...number of dynamic wallmark
        u32 WMTriCount; // ...number of wallmark tri
        CStatTimer HUD; // ...hud rendering
        CStatTimer Glows; // ...glows vis-testing,sorting,render
        CStatTimer Lights; // ...d-lights building/rendering
        CStatTimer Projectors; // ...projectors building
        CStatTimer ShadowsCalc; // ...shadows building
        CStatTimer ShadowsRender; // ...shadows render
        u32 OcclusionQueries;
        u32 OcclusionCulled;

        void FrameStart()
        {
            Culling.FrameStart();
            Animation.FrameStart();
            Primitives.FrameStart();
            Wait.FrameStart();
            WaitS.FrameStart();
            RenderTargets.FrameStart();
            Skinning.FrameStart();
            DetailVisibility.FrameStart();
            DetailRender.FrameStart();
            DetailCache.FrameStart();
            DetailCount = 0;
            Wallmarks.FrameStart();
            StaticWMCount = 0;
            DynamicWMCount = 0;
            WMTriCount = 0;
            HUD.FrameStart();
            Glows.FrameStart();
            Lights.FrameStart();
            Projectors.FrameStart();
            ShadowsCalc.FrameStart();
            ShadowsRender.FrameStart();
            OcclusionQueries = 0;
            OcclusionCulled = 0;
        }

        void FrameEnd()
        {
            Culling.FrameEnd();
            Animation.FrameEnd();
            Primitives.FrameEnd();
            Wait.FrameEnd();
            WaitS.FrameEnd();
            RenderTargets.FrameEnd();
            Skinning.FrameEnd();
            DetailVisibility.FrameEnd();
            DetailRender.FrameEnd();
            DetailCache.FrameEnd();
            Wallmarks.FrameEnd();
            HUD.FrameEnd();
            Glows.FrameEnd();
            Lights.FrameEnd();
            Projectors.FrameEnd();
            ShadowsCalc.FrameEnd();
            ShadowsRender.FrameEnd();
        }
    };

	enum class BackendAPI : u32
	{
		D3D9,
		D3D10,
		D3D11,
		OpenGL
	};

	enum RenderContext
	{
		NoContext = -1,
		PrimaryContext,
		HelperContext
	};

	class ENGINE_API ScopedContext
	{
		RenderContext previousContext;

	public:
		ScopedContext(RenderContext context);
		~ScopedContext();
	};

	enum GenerationLevel
	{
		GENERATION_R1 = 81,
		GENERATION_DX81 = 81,
		GENERATION_R2 = 90,
		GENERATION_DX90 = 90,
		GENERATION_forcedword = u32(-1)
	};

	enum ScreenshotMode
	{
		SM_NORMAL = 0,
		// jpeg, name ignored
		SM_FOR_CUBEMAP = 1,
		// tga, name used as postfix
		SM_FOR_GAMESAVE = 2,
		// dds/dxt1,name used as full-path
		SM_FOR_LEVELMAP = 3,
		// tga, name used as postfix (level_name)
		SM_FOR_MPSENDING = 4,
		SM_forcedword = u32(-1)
	};

	enum RRT
	{
		rtPDA = 1,
		rtSVP,
	};

	enum DxEncoding
	{
		eDXE_A8R8G8B8 = 0,
		eDXE_DXT1 = 1,
		eDXE_DXT5 = 2,
		eDXE_BC7 = 3,
		eDXE_undefined = 4,
	};


public:
	// options
	bool hud_loading;
	s32 m_skinning;
	s32 m_MSAASample;
	// XR_MONOLITH_PORT: признак «качественного» скиннинга (выбирается по
	// наличию в шейдере параметров sbones_array/skinning_0). Без него
	// скелет рисуется в низком качестве.
	bool m_hq_skinning = false;
	// XR_MONOLITH_PORT: размер карты теней (openxray) — используется рендером.
	u32 m_SMAPSize = 0;

	BENCH_SEC_SCRAMBLEMEMBER1

	// data
	CFrustum ViewBase;
	CFrustum* View;
public:
	// feature level

	virtual bool is_sun_static() = 0;
	virtual DWORD get_dx_level() = 0;

	// Loading / Unloading
	virtual void create() = 0;
	virtual void destroy() = 0;
	virtual void reset_begin() = 0;
	virtual void reset_end() = 0;

	BENCH_SEC_SCRAMBLEVTBL1
	BENCH_SEC_SCRAMBLEVTBL3

	virtual void level_Load(IReader*) = 0;
	virtual void level_Unload() = 0;

	//virtual IDirect3DBaseTexture9* texture_load (LPCSTR fname, u32& msize) = 0;
	void shader_option_skinning(s32 mode) { m_skinning = mode; }
	// XR_MONOLITH_PORT: сигнатура как в openxray (с IReader*). GL-реализация
	// (src/Layers/xrRenderPC_GL/rgl_shaders.cpp) переопределяет именно её;
	// старая (с указателем на данные) осталась от D3D-рендереров, которые на
	// Android не собираются.
	virtual HRESULT shader_compile(
		LPCSTR name,
		IReader* fs,
		LPCSTR pFunctionName,
		LPCSTR pTarget,
		DWORD Flags,
		void*& result
	) = 0;

	// Information

	virtual LPCSTR getShaderPath() = 0;
	// virtual ref_shader getShader (int id) = 0;
	virtual IRender_Sector* getSector(int id) { }
	virtual IRenderVisual* getVisual(int id) = 0;

	// Main
	IC void set_Frustum(CFrustum* O)
	{
		VERIFY(O);
		View = O;
	}

	virtual BOOL get_CamAttached() { }
	virtual void flush() { }
	virtual void add_Occluder(Fbox2& bb_screenspace) { } // mask screen region as oclluded (-1..1, -1..1)
	virtual void add_Visual(IRenderVisual* V) { } // add visual leaf (no culling performed at all)
	// XR_MONOLITH_PORT: вариант openxray — с контекстом и корневым объектом.
	virtual void add_Visual(u32 context_id, IRenderable* root, IRenderVisual* V, Fmatrix& m) = 0;
	virtual void add_Geometry(IRenderVisual* V) { } // add visual(s) (all culling performed)
	// virtual void add_StaticWallmark (ref_shader& S, const Fvector& P, float s, CDB::TRI* T, Fvector* V)=0;
	virtual void add_StaticWallmark(const wm_shader& S, const Fvector& P, float s, CDB::TRI* T, Fvector* V) = 0;
	// Prefer this function when possible
	// XR_MONOLITH_PORT: вариант без дополнительных параметров — как в openxray
	// (его переопределяет слой рендера). Значения по умолчанию убраны, иначе
	// он перекрывал бы вариант с ttl/ignore_opt.
	virtual void add_StaticWallmark(IWallMarkArray* pArray, const Fvector& P, float s, CDB::TRI* T, Fvector* V) = 0;
	virtual void add_StaticWallmark(IWallMarkArray* pArray, const Fvector& P, float s, CDB::TRI* T, Fvector* V, float ttl, bool ignore_opt, bool random_rotation) { }

	// demonized: add user defined rotation to wallmark
	virtual void add_StaticWallmark(IWallMarkArray* pArray, const Fvector& P, float s, CDB::TRI* T, Fvector* V, float ttl, bool ignore_opt, float rotation) { }
	virtual void clear_static_wallmarks() = 0;
	//virtual void add_SkeletonWallmark (intrusive_ptr<CSkeletonWallmark> wm) = 0;
	//virtual void add_SkeletonWallmark (const Fmatrix* xf, CKinematics* obj, ref_shader& sh, const Fvector& start, const Fvector& dir, float size)=0;
	// Prefer this function when possible
	// XR_MONOLITH_PORT: вариант openxray (без ttl/ignore_opt) и вариант
	// Anomaly. Значения по умолчанию убраны, иначе короткий вариант
	// перекрывался бы длинным.
	virtual void add_SkeletonWallmark(const Fmatrix* xf, IKinematics* obj, IWallMarkArray* pArray, const Fvector& start,
	                                  const Fvector& dir, float size) = 0;
	virtual void add_SkeletonWallmark(const Fmatrix* xf, IKinematics* obj, IWallMarkArray* pArray, const Fvector& start,
	                                  const Fvector& dir, float size, float ttl, bool ignore_opt) { }

	//virtual IBlender* blender_create (CLASS_ID cls) = 0;
	//virtual void blender_destroy (IBlender* &) = 0;

	virtual IRender_ObjectSpecific* ros_create(IRenderable* parent) = 0;
	virtual void ros_destroy(IRender_ObjectSpecific*&) = 0;

	// Lighting/glowing
	virtual IRender_Light* light_create() = 0;

	virtual IRender_Glow* glow_create() = 0;


	// Models
	virtual IRenderVisual* model_CreateParticles(LPCSTR name) = 0;
	// virtual IRender_DetailModel* model_CreateDM (IReader* F) = 0;
	//virtual IRenderDetailModel* model_CreateDM (IReader* F) = 0;
	//virtual IRenderVisual* model_Create (LPCSTR name, IReader* data=0) = 0;
	virtual IRenderVisual* model_Create(LPCSTR name, IReader* data = 0) = 0;
	virtual IRenderVisual* model_CreateChild(LPCSTR name, IReader* data) = 0;
	virtual IRenderVisual* model_Duplicate(IRenderVisual* V) = 0;
	//virtual void model_Delete (IRenderVisual* & V, BOOL bDiscard=FALSE) = 0;
	virtual void model_Delete(IRenderVisual*& V, bool bDiscard = false) = 0;
	// virtual void model_Delete (IRender_DetailModel* & F) = 0;
	virtual void model_Logging(bool bEnable) = 0;
	virtual void models_Prefetch() = 0;
	virtual void models_Clear(bool b_complete) = 0; 
	
	//  antglobes: Sun Values
	// XR_MONOLITH_PORT: вариант openxray — по данным видимости.
	virtual bool occ_visible(vis_data& V) = 0;
	virtual bool occ_visible(Fbox& B) = 0;
	virtual bool occ_visible(sPoly& P) = 0;

	// Main
	virtual void Calculate() = 0;
	virtual void Render() = 0;

	virtual void Screenshot(ScreenshotMode mode = SM_NORMAL, LPCSTR name = 0) { }
	virtual void Screenshot(ScreenshotMode mode, CMemoryWriter& memory_writer) { }

	// Particles
	virtual void RenderToTarget(RRT target) { }
	// Constructor/destructor
	virtual ~IRender();
protected:
	virtual void ScreenshotImpl(ScreenshotMode mode, LPCSTR name, CMemoryWriter* memory_writer) { }

public:
	// ---------------------------------------------------------------------
	// XR_MONOLITH_PORT: методы openxray-интерфейса рендера.
	// ---------------------------------------------------------------------
	bool GenerationIsR1() const { return GetGeneration() == GENERATION_R1; }
	bool GenerationIsR2() const { return GetGeneration() == GENERATION_R2; }
	bool GenerationIsR2OrHigher() const { return GetGeneration() >= GENERATION_R2; }
	virtual BackendAPI GetBackendAPI() const = 0;
	virtual void DumpStatistics(IGameFont& font, IPerformanceAlert* alert) = 0;
	virtual xrImTextureData GetImGuiTextureId(pcstr texture_name) = 0;
	virtual void RenderMenu() = 0;
	virtual void BeforeWorldRender() = 0;
	virtual void AfterWorldRender() = 0;
	virtual void SetPostProcessParams(const SPPInfo& ppi) = 0;
	virtual void setGamma(float fGamma) = 0;
	virtual void setBrightness(float fGamma) = 0;
	virtual void setContrast(float fGamma) = 0;
	virtual void updateGamma() = 0;
	virtual void OnDeviceDestroy(bool bKeepTextures) = 0;
	virtual void Destroy() = 0;
	virtual void Reset(SDL_Window* hWnd, u32& dwWidth, u32& dwHeight, float& fWidth_2, float& fHeight_2) = 0;
	virtual void ObtainRequiredWindowFlags(u32& windowFlags) = 0;
	virtual void SetupStates() = 0;
	virtual void OnDeviceCreate(pcstr shName) = 0;
	virtual void Create(SDL_Window* hWnd, u32& dwWidth, u32& dwHeight, float& fWidth_2, float& fHeight_2) = 0;
	virtual void overdrawBegin() = 0;
	virtual void overdrawEnd() = 0;
	virtual void DeferredLoad(bool E) = 0;
	virtual void ResourcesDeferredUpload() = 0;
	virtual void ResourcesDeferredUnload() = 0;
	virtual void ResourcesGetMemoryUsage(u32& m_base, u32& c_base, u32& m_lmaps, u32& c_lmaps) = 0;
	virtual void ResourcesDestroyNecessaryTextures() = 0;
	virtual void ResourcesStoreNecessaryTextures() = 0;
	virtual void ResourcesDumpMemoryUsage() = 0;
	// XR_MONOLITH_PORT: предзагрузка текстуры в менеджер ресурсов.
	// В монолите это был метод IRenderDeviceRender (D3D-класс
	// dxRenderDeviceRender), но в Android-сборке слоя рендера того класса нет,
	// а вызывается он из игрового кода (IGame_Persistent, level_script).
	virtual void ResourcesPrefetchCreateTexture(LPCSTR name) = 0;
	virtual bool HWSupportsShaderYUV2RGB() = 0;
	virtual DeviceState GetDeviceState() = 0;
	virtual bool GetForceGPU_REF() = 0;
	virtual u32 GetCacheStatPolys() = 0;
	virtual void OnCameraUpdated() = 0;
	virtual void Begin() = 0;
	virtual void Clear() = 0;
	virtual void End() = 0;
	virtual void ClearTarget() = 0;
	virtual void SetCacheXform(Fmatrix& mView, Fmatrix& mProject) = 0;
	virtual void OnAssetsChanged() = 0;
	virtual RenderContext GetCurrentContext() const = 0;
	virtual void MakeContextCurrent(RenderContext context) = 0;
	virtual GenerationLevel GetGeneration() const = 0;
	// ---------------------------------------------------------------------
	// XR_MONOLITH_PORT: методы, добавленные в Anomaly-движке. В GL-реализации
	// (openxray) часть из них не имеет аналога — реализованы заглушками.
	// ---------------------------------------------------------------------
	virtual void Statistics(CGameFont* F) {}
	virtual void glow_destroy(IRender_Glow* p_) {}
	virtual void light_destroy(IRender_Light* p_) {}
	virtual void ExportParticles() {}
	virtual void ImportParticles() {}
	virtual Fvector GetSunPosition() { static Fvector default_pos; return default_pos; }
	virtual Fcolor GetSunColor() { static Fcolor default_color; return default_color; }
	virtual float GetSunIntensity() { static float default_intensity; return default_intensity; }
	virtual bool IsSun() { static bool is_sun_visible; return is_sun_visible; }
	virtual void TakeScreenshot(LPCSTR path, Fvector2 dimensions, DxEncoding encoding = eDXE_A8R8G8B8) {}
	virtual void ScreenshotAsyncBegin() {}
	virtual void ScreenshotAsyncEnd(CMemoryWriter& memory_writer) {}
	virtual u32 active_phase() { return 0; }
	virtual IRender_Sector* detectSector(const Fvector& P) { return nullptr; }
	virtual IRender_Target* getTarget() { return nullptr; }
	virtual BOOL get_HUD() { return FALSE; }
	virtual GenerationLevel get_generation() const { return GetGeneration(); }
	virtual u32 memory_usage() { u32 a = 0, b = 0, c = 0, d = 0; ResourcesGetMemoryUsage(a, b, c, d); return a + b + c + d; }
	virtual bool models_Exists(LPCSTR name) { return true; }
	virtual void models_PrefetchOne(LPCSTR name, bool assert = true) {}
	virtual void rmFar() {}
	virtual void rmNormal() {}
	virtual void set_CamAttached(BOOL V) {}
	virtual void set_HUD(BOOL V) {}
	virtual void set_Invisible(BOOL V) {}
	virtual void set_Object(IRenderable* O) {}
	virtual void set_Transform(Fmatrix* M) {}

};

//extern ENGINE_API IRender* Render;
// XR_MONOLITH_PORT: старое имя интерфейса оставлено как псевдоним,
// его использует код движка Anomaly.
typedef IRender IRender;

#endif
