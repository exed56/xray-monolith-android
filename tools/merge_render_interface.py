"""Слияние интерфейса рендера: monolith IRender_interface + openxray IRender.

openxray-modernизировал слой рендера: интерфейс переименован в IRender, часть
методов переехала в D3DXRenderBase, появились DeviceState/RenderContext/
BackendAPI/ScopedContext/RenderStatistics.

Anomaly-движок (monolith) опирается на старую форму интерфейса: там есть
28 методов, которых в openxray нет (set_HUD, get_generation, rmNear/rmFar/
rmNormal, Statistics, TakeScreenshot и т.д.).

Скрипт собирает единый интерфейс:
  * база — monolith Render.h (в нём остаются Anomaly-типы IRender_Sector,
    IRender_Target, IRender_Portal, RRT, DxEncoding);
  * добавляются типы и методы openxray;
  * имя класса приводится к IRender, а IRender_interface остаётся как псевдоним
    (его использует код движка).

Запуск:  python3 tools/merge_render_interface.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
MON = os.path.join(ROOT, 'src/xrEngine/Render.h')
OPX = '/home/lesad/project/stalker-mobilw/openxray-android/src/xrEngine/Render.h'

# методы openxray, которых нет в monolith
OPX_METHODS = [
    ('GenerationIsR1', 'bool GenerationIsR1() const { return GetGeneration() == GENERATION_R1; }'),
    ('GenerationIsR2', 'bool GenerationIsR2() const { return GetGeneration() == GENERATION_R2; }'),
    ('GenerationIsR2OrHigher', 'bool GenerationIsR2OrHigher() const { return GetGeneration() >= GENERATION_R2; }'),
    ('GetBackendAPI', 'virtual BackendAPI GetBackendAPI() const = 0'),
    ('DumpStatistics', 'virtual void DumpStatistics(IGameFont& font, IPerformanceAlert* alert) = 0'),
    ('GetImGuiTextureId', 'virtual xrImTextureData GetImGuiTextureId(pcstr texture_name) = 0'),
    ('RenderMenu', 'virtual void RenderMenu() = 0'),
    ('BeforeWorldRender', 'virtual void BeforeWorldRender() = 0'),
    ('AfterWorldRender', 'virtual void AfterWorldRender() = 0'),
    ('SetPostProcessParams', 'virtual void SetPostProcessParams(const SPPInfo& ppi) = 0'),
    ('setGamma', 'virtual void setGamma(float fGamma) = 0'),
    ('setBrightness', 'virtual void setBrightness(float fGamma) = 0'),
    ('setContrast', 'virtual void setContrast(float fGamma) = 0'),
    ('updateGamma', 'virtual void updateGamma() = 0'),
    ('OnDeviceDestroy', 'virtual void OnDeviceDestroy(bool bKeepTextures) = 0'),
    ('Destroy', 'virtual void Destroy() = 0'),
    ('Reset', 'virtual void Reset(SDL_Window* hWnd, u32& dwWidth, u32& dwHeight, float& fWidth_2, float& fHeight_2) = 0'),
    ('ObtainRequiredWindowFlags', 'virtual void ObtainRequiredWindowFlags(u32& windowFlags) = 0'),
    ('SetupStates', 'virtual void SetupStates() = 0'),
    ('OnDeviceCreate', 'virtual void OnDeviceCreate(pcstr shName) = 0'),
    ('Create', 'virtual void Create(SDL_Window* hWnd, u32& dwWidth, u32& dwHeight, float& fWidth_2, float& fHeight_2) = 0'),
    ('overdrawBegin', 'virtual void overdrawBegin() = 0'),
    ('overdrawEnd', 'virtual void overdrawEnd() = 0'),
    ('DeferredLoad', 'virtual void DeferredLoad(bool E) = 0'),
    ('ResourcesDeferredUpload', 'virtual void ResourcesDeferredUpload() = 0'),
    ('ResourcesDeferredUnload', 'virtual void ResourcesDeferredUnload() = 0'),
    ('ResourcesGetMemoryUsage', 'virtual void ResourcesGetMemoryUsage(u32& m_base, u32& c_base, u32& m_lmaps, u32& c_lmaps) = 0'),
    ('ResourcesDestroyNecessaryTextures', 'virtual void ResourcesDestroyNecessaryTextures() = 0'),
    ('ResourcesStoreNecessaryTextures', 'virtual void ResourcesStoreNecessaryTextures() = 0'),
    ('ResourcesDumpMemoryUsage', 'virtual void ResourcesDumpMemoryUsage() = 0'),
    ('HWSupportsShaderYUV2RGB', 'virtual bool HWSupportsShaderYUV2RGB() = 0'),
    ('GetDeviceState', 'virtual DeviceState GetDeviceState() = 0'),
    ('GetForceGPU_REF', 'virtual bool GetForceGPU_REF() = 0'),
    ('GetCacheStatPolys', 'virtual u32 GetCacheStatPolys() = 0'),
    ('OnCameraUpdated', 'virtual void OnCameraUpdated() = 0'),
    ('Begin', 'virtual void Begin() = 0'),
    ('Clear', 'virtual void Clear() = 0'),
    ('End', 'virtual void End() = 0'),
    ('ClearTarget', 'virtual void ClearTarget() = 0'),
    ('SetCacheXform', 'virtual void SetCacheXform(Fmatrix& mView, Fmatrix& mProject) = 0'),
    ('OnAssetsChanged', 'virtual void OnAssetsChanged() = 0'),
    ('GetCurrentContext', 'virtual RenderContext GetCurrentContext() const = 0'),
    ('MakeContextCurrent', 'virtual void MakeContextCurrent(RenderContext context) = 0'),
    ('GetGeneration', 'virtual GenerationLevel GetGeneration() const = 0'),
]

# методы monolith, которых нет в openxray: реализуются заглушками, кроме
# явно помеченных (те переопределяются в CRender)
MON_EXTRA = '''	// ---------------------------------------------------------------------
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
	virtual GenerationLevel get_generation() { return GetGeneration(); }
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
'''

OPX_TYPES = '''// XR_MONOLITH_PORT: типы, добавленные в openxray при модернизации слоя рендера
// (см. openxray-android/src/xrEngine/Render.h).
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

'''


def main():
    mon = open(MON, encoding='utf-8').read()
    opx = open(OPX, encoding='utf-8').read()

    # 1) имя класса
    mon = mon.replace('class ENGINE_API IRender_interface\n',
                      'class ENGINE_API IRender\n', 1)
    mon = mon.replace('virtual ~IRender_interface();', 'virtual ~IRender();', 1)
    mon = mon.replace('//extern ENGINE_API IRender_interface* Render;',
                      '//extern ENGINE_API IRender* Render;\n'
                      '// XR_MONOLITH_PORT: старое имя интерфейса оставлено как псевдоним,\n'
                      '// его использует код движка Anomaly.\n'
                      'typedef IRender IRender_interface;', 1)

    # 2) типы openxray — перед объявлением класса
    anchor = 'class ENGINE_API IRender\n'
    mon = mon.replace(anchor, OPX_TYPES + anchor, 1)

    # 3) дополнительные методы openxray — в конец тела класса
    extra = '\n\t// ---------------------------------------------------------------------\n'
    extra += '\t// XR_MONOLITH_PORT: методы openxray-интерфейса рендера.\n'
    extra += '\t// ---------------------------------------------------------------------\n'
    for name, decl in OPX_METHODS:
        extra += '\t' + decl + '\n'
    extra += MON_EXTRA + '\n'
    marker = 'protected:\n\tvirtual void ScreenshotImpl(ScreenshotMode mode, LPCSTR name, CMemoryWriter* memory_writer) = 0;\n};'
    assert marker in mon, 'anchor ScreenshotImpl'
    mon = mon.replace(marker,
                      marker[:-2] + extra + '};', 1)

    open(MON, 'w', encoding='utf-8').write(mon)
    print('Render.h: объединён (openxray-методов: %d)' % len(OPX_METHODS))


if __name__ == '__main__':
    main()
