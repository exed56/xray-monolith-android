#!/usr/bin/env python3
"""XR_MONOLITH_PORT: генерация compat-заголовков D3D для Android.

Абстрактный слой рендера X-Ray (src/Layers/xrRender) написан поверх D3D9:
константы состояний, форматы текстур, типы вершинных описаний. На Android
DirectX нет, а слой нужен — на нём строится GLES-бэкенд.

Поэтому генерируем заглушки: реальные значения для констант, которые важны
по смыслу (форматы, стадии, блендинг, фильтры), и произвольные уникальные
для остальных. Главное — чтобы код компилировался и не было двух разных
констант с одинаковым значением.
"""
import os
import re

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "Common", "compat")

# Структуры, поля которых реально используются
STRUCTS = {
    "D3DVERTEXELEMENT9": """
struct D3DVERTEXELEMENT9
{
    WORD Stream;
    WORD Offset;
    BYTE Type;
    BYTE Usage;
    WORD UsageIndex;
};
""",
    "D3DMATERIAL9": """
struct D3DMATERIAL9
{
    D3DCOLOR Diffuse;
    D3DCOLOR Ambient;
    D3DCOLOR Specular;
    D3DCOLOR Emissive;
    float Power;
};
""",
    "D3D_TEXTURE2D_DESC": """
struct D3D_TEXTURE2D_DESC
{
    UINT Width;
    UINT Height;
    UINT MipLevels;
    UINT Usage;
    UINT BindFlags;
    UINT Format;
    UINT SampleDesc_Count;
    UINT SampleDesc_Quality;
    void* pSharedHandle;
};
""",
    "D3D_SURFACE_DESC": """
struct D3D_SURFACE_DESC
{
    UINT Width;
    UINT Height;
    D3DFORMAT Format;
    BOOL Lock;
};
""",
    "D3D_BUFFER_DESC": """
struct D3D_BUFFER_DESC
{
    UINT Size;
    UINT Usage;
    UINT BindFlags;
};
""",
    "D3D_DEPTH_STENCIL_DESC": """
struct D3D_DEPTH_STENCIL_DESC
{
    UINT Width;
    UINT Height;
    D3DFORMAT Format;
    D3DFORMAT StencilFormat;
    UINT StencilReadMask;
    UINT StencilWriteMask;
};
""",
    "D3D_RASTERIZER_DESC": """
struct D3D_RASTERIZER_DESC
{
    UINT FillMode;
    UINT CullMode;
    BOOL DepthClip;
    BOOL ScissorEnable;
};
""",
    "D3D_VERTEXBUFFER_DESC": """
struct D3D_VERTEXBUFFER_DESC
{
    UINT Length;
    UINT Usage;
};
""",
    "D3D_INDEXBUFFER_DESC": """
struct D3D_INDEXBUFFER_DESC
{
    UINT Size;
    UINT Usage;
    UINT Format;
};
""",
    "D3D_SAMPLER_DESC": """
struct D3D_SAMPLER_DESC
{
    UINT Filter;
    UINT AddressU;
    UINT AddressV;
    UINT AddressW;
    UINT MaxAnisotropy;
    UINT MipFilter;
    UINT MaxMipLevel;
    FLOAT MipLODBias;
    D3DCOLOR BorderColor;
};
""",
    "D3D_MAPPED_SUBRESOURCE": """
struct D3D_MAPPED_SUBRESOURCE
{
    void* pData;
    UINT RowPitch;
    UINT DepthPitch;
};
""",
    "D3D_SUBRESOURCE_DATA": """
struct D3D_SUBRESOURCE_DATA
{
    const void* pData;
    UINT RowPitch;
    UINT DepthPitch;
};
""",
    "D3D_RECT": """
struct D3D_RECT
{
    LONG left, top, right, bottom;
};
""",
    "D3D_VIEWPORT": """
struct D3D_VIEWPORT
{
    DWORD X, Y, Width, Height, MinZ, MaxZ;
};
""",
    "D3DPRESENT_PARAMETERS": """
struct D3DPRESENT_PARAMETERS
{
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    UINT BackBufferFormat;
    UINT BackBufferCount;
    UINT MultiSampleType;
    DWORD MultiSampleQuality;
    UINT SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    D3DFORMAT AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT FullScreen_PresentInterval;
};
""",
    "D3D_INPUT_ELEMENT_DESC": """
struct D3D_INPUT_ELEMENT_DESC
{
    UINT Stream;
    UINT Offset;
    UINT SemanticIndex;
    UINT SemanticFormat;
    UINT InputSlot;
    UINT InputSlotClass;
    UINT CPUByteOffset;
};
""",
    "D3D_FEATURE_LEVEL": """
enum D3D_FEATURE_LEVEL
{
    D3D_FEATURE_LEVEL_9_1 = 0x9100,
    D3D_FEATURE_LEVEL_9_2 = 0x9200,
    D3D_FEATURE_LEVEL_9_3 = 0x9300,
    D3D_FEATURE_LEVEL_10_0 = 0xa000,
    D3D_FEATURE_LEVEL_11_0 = 0xb000
};
""",
    "D3D_DRIVER_TYPE": """
enum D3D_DRIVER_TYPE
{
    D3D_DRIVER_TYPE_UNKNOWN = 0,
    D3D_DRIVER_TYPE_HARDWARE = 1,
    D3D_DRIVER_TYPE_REFERENCE = 2,
    D3D_DRIVER_TYPE_SOFTWARE = 3,
    D3D_DRIVER_TYPE_NULL = 4
};
""",
    "D3D_ADAPTER_IDENTIFIER9": """
struct D3D_ADAPTER_IDENTIFIER9
{
    UINT DriverVersion;
    UINT VendorId;
    UINT DeviceId;
    UINT SubSystemId;
    UINT Revision;
    SIZE_T DriverSize;
};
""",
    "D3DCAPS9": """
struct D3DCAPS9
{
    DWORD MaxTextureWidth;
    DWORD MaxTextureHeight;
    DWORD MaxVolumeDepth;
    DWORD MaxTexelShaderStages;
    DWORD MaxVertexShaderStages;
    DWORD MaxTextureCoordinates;
    DWORD MaxTextureBlendOps;
    DWORD MaxTextureBlendStages;
    DWORD MaxNPatchSegments;
    DWORD MaxPixelShader30InstructionSlots;
    DWORD MaxPixelShader31InstructionSlots;
    DWORD MaxPixelShader40InstructionSlots;
    DWORD MaxVertexShader30InstructionSlots;
    DWORD MaxVertexShader31InstructionSlots;
    DWORD MaxVertexShader40InstructionSlots;
    DWORD MaxTextureUnits;
    DWORD MaxVertexTextureUnits;
    DWORD MaxAddressModes;
    DWORD MaxVertexAddressModes;
    DWORD MaxTextureAddressModes;
    DWORD MaxPrimitiveCount;
    DWORD MaxVertexIndexCount;
    DWORD MaxVertexBlends;
    DWORD MaxVertexBlendState;
    DWORD MaxPixelShader40Caps;
};
""",
    "D3DLIGHT9": """
struct D3DLIGHT9
{
    D3DCOLOR Diffuse;
    D3DCOLOR Ambient;
    D3DCOLOR Specular;
    D3DCOLOR Emissive;
    float Position[4];
    float Direction[4];
    float Range;
    float Falloff;
    float CosTheta;
    float CosPhi;
    int Type;
    BOOL Enabled;
};
""",
    "D3DGAMMARAMP": """
struct D3DGAMMARAMP
{
    float Red[256];
    float Green[256];
    float Blue[256];
};
""",
    "D3DDISPLAYMODE": """
struct D3DDISPLAYMODE
{
    UINT Width;
    UINT Height;
    UINT Format;
};
""",
    "D3DVIEWPORT9": """
struct D3DVIEWPORT9
{
    DWORD X, Y, Width, Height, MinZ, MaxZ;
};
""",
    "D3D_LOCKED_BOX": """
struct D3D_LOCKED_BOX
{
    POINT Min;
    POINT Max;
    void* pBits;
};
""",
    "D3D_LOCKED_RECT": """
struct D3D_LOCKED_RECT
{
    RECT rArea;
    void* pBits;
};
""",
    "D3D_DEPTH_WRITE_MASK": """
enum D3D_DEPTH_WRITE_MASK
{
    D3D_DEPTH_WRITE_MASK_ZERO = 0,
    D3D_DEPTH_WRITE_MASK_ALL = 0xFFFFFFFF
};
""",
    "D3D_USAGE": """
enum D3D_USAGE
{
    D3DUSAGE_DYNAMIC = 0x00000020,
    D3DUSAGE_WRITEONLY = 0x00000040,
    D3DUSAGE_SOFTWAREPROCESSING = 0x00000080
};
""",
    "D3D_FEATURE": """
enum D3D_FEATURE
{
    D3D_FEATURE_MIP_VERTEX_LOD = 0x1
};
""",
    "D3D_FILTER": """
enum D3D_FILTER
{
    D3D_FILTER_NONE = 0,
    D3D_FILTER_POINT = 1,
    D3D_FILTER_LINEAR = 2
};
""",
    "D3D_MAP": """
enum D3D_MAP
{
    D3D_MAP_READ = 1,
    D3D_MAP_WRITE_DISCARD = 2,
    D3D_MAP_WRITE_NO_OVERWRITE = 4
};
""",
    "D3D_MAPPED_TEXTURE2D": """
struct D3D_MAPPED_TEXTURE2D
{
    void* pData;
    UINT Pitch;
};
""",
    "D3D_PRIMITIVE_TOPOLOGY": """
enum D3D_PRIMITIVE_TOPOLOGY
{
    D3DPT_TOPOLOGY_UNDEFINED = 0,
    D3DPT_TOPOLOGY_POINTLIST = 1,
    D3DPT_TOPOLOGY_LINELIST = 3,
    D3DPT_TOPOLOGY_TRIANGLELIST = 5
};
""",
    "D3D_RESOURCE_DIMENSION": """
enum D3D_RESOURCE_DIMENSION
{
    D3D_RESOURCE_DIMENSION_UNKNOWN = 0,
    D3D_RESOURCE_DIMENSION_BUFFER = 1,
    D3D_RESOURCE_DIMENSION_TEXTURE2D = 3
};
""",
    "D3D_FILL_MODE": """
enum D3D_FILL_MODE
{
    D3DFILL_POINT = 1,
    D3DFILL_WIREFRAME = 2,
    D3DFILL_SOLID = 3
};
""",
    "D3D_CULL_MODE": """
enum D3D_CULL_MODE
{
    D3DCULL_NONE = 1,
    D3DCULL_CCW = 2,
    D3DCULL_CW = 3
};
""",
    "D3D_COMPARISON_FUNC": """
enum D3D_COMPARISON_FUNC
{
    D3DCMP_NEVER = 1,
    D3DCMP_LESS = 2,
    D3DCMP_EQUAL = 3,
    D3DCMP_LESSEQUAL = 4,
    D3DCMP_GREATER = 5,
    D3DCMP_NOTEQUAL = 6,
    D3DCMP_GREATEREQUAL = 7,
    D3DCMP_ALWAYS = 8
};
""",
    "D3D_STENCIL_OP": """
enum D3D_STENCIL_OP
{
    D3DSTENCILOP_KEEP = 1,
    D3DSTENCILOP_ZERO = 2,
    D3DSTENCILOP_REPLACE = 3,
    D3DSTENCILOP_INCR = 4,
    D3DSTENCILOP_INCRSAT = 5,
    D3DSTENCILOP_DECR = 6,
    D3DSTENCILOP_DECRSAT = 7
};
""",
    "D3D_SHADER_MACRO": """
enum D3D_SHADER_MACRO
{
    D3DSHADER_PREPROCESSOR = 1,
    D3DSHADER_DEBUG = 2
};
""",
    "D3D_CBUFFER_TYPE": """
enum D3D_CBUFFER_TYPE
{
    D3D_CBUFFER_TYPE_CBUFFER = 0,
    D3D_CBUFFER_TYPE_CONSTANTBUFFER = 1
};
""",
    "D3D_TEXTURE_ADDRESS_MODE": """
enum D3D_TEXTURE_ADDRESS_MODE
{
    D3DTA_WRAP = 1,
    D3DTA_MIRROR = 2,
    D3DTA_CLAMP = 3,
    D3DTA_BORDER = 4
};
""",
    "D3D_BLEND": """
enum D3D_BLEND
{
    D3DBLEND_ZERO = 1,
    D3DBLEND_ONE = 2,
    D3DBLEND_SRCCOLOR = 3,
    D3DBLEND_DESTCOLOR = 9,
    D3DBLEND_SRCALPHA = 5,
    D3DBLEND_INVSRCALPHA = 6
};
""",
    "D3DRECT": """
struct D3DRECT
{
    LONG left, top, right, bottom;
};
""",
}


# Константы, чьи значения имеют смысл (из d3d9.h / d3dx9.h)
KNOWN = {
    # D3DFORMAT
    "D3DFMT_UNKNOWN": 0, "D3DFMT_R8G8B8": 20, "D3DFMT_A8R8G8B8": 21,
    "D3DFMT_X8R8G8B8": 22, "D3DFMT_R5G6B5": 23, "D3DFMT_X1R5G5B5": 24,
    "D3DFMT_A1R5G5B5": 25, "D3DFMT_A4R4G4B4": 26, "D3DFMT_R3G3B3": 27,
    "D3DFMT_A8": 28, "D3DFMT_R8": 39, "D3DFMT_A4": 30, "D3DFMT_G16R16": 34,
    "D3DFMT_A16B16G16R16": 36, "D3DFMT_R16F": 111, "D3DFMT_G16R16F": 112,
    "D3DFMT_A16B16G16R16F": 113, "D3DFMT_R32F": 114, "D3DFMT_G32R32F": 115,
    "D3DFMT_A32B32G32R32F": 116, "D3DFMT_D16": 80, "D3DFMT_D24S8": 83,
    "D3DFMT_D24X4S4": 84, "D3DFMT_D24X8": 85, "D3DFMT_D32": 88,
    "D3DFMT_D15S1": 49, "D3DFMT_A2B10G10R10": 24 + 0, "D3DFMT_A2R10G10B10": 0,
    "D3DFMT_X4R4G4B4": 26, "D3DFMT_X8B8G8R8": 27, "D3DFMT_X8R8G8B8": 22,
    "D3DFMT_DXT1": 71, "D3DFMT_DXT3": 72, "D3DFMT_DXT5": 73,
    "D3DFMT_D16_LOCKABLE": 70, "D3DFMT_D32_LOCKABLE": 84,
    # D3DPRIMITIVETYPE
    "D3DPT_POINTLIST": 1, "D3DPT_LINELIST": 2, "D3DPT_LINESTRIP": 3,
    "D3DPT_TRIANGLELIST": 4, "D3DPT_TRIANGLESTRIP": 5, "D3DPT_TRIANGLEFAN": 6,
    # D3DRENDERSTATETYPE
    "D3DRS_ZENABLE": 7, "D3DRS_FILLMODE": 8, "D3DRS_SHADEMODE": 9,
    "D3DRS_ZWRITEENABLE": 14, "D3DRS_ALPHATESTENABLE": 15, "D3DRS_LASTPIXEL": 16,
    "D3DRS_SRCBLEND": 19, "D3DRS_DESTBLEND": 20, "D3DRS_CULLMODE": 22,
    "D3DRS_DEPTHBIAS": 23, "D3DRS_ALPHABLENDENABLE": 27, "D3DRS_FOGENABLE": 28,
    "D3DRS_SPECULARENABLE": 29, "D3DRS_LIGHTING": 30, "D3DRS_FOGSTART": 31,
    "D3DRS_FOGEND": 32, "D3DRS_FOGCOLOR": 33, "D3DRS_FOGTABLEMODE": 34,
    "D3DRS_FILLMODED": 35, "D3DRS_ZENABLE": 7, "D3DRS_ALPHAREFENABLE": 36,
    "D3DRS_DITHERENABLE": 38, "D3DRS_ALPHAREF": 39, "D3DRS_SCISSORTESTENABLE": 40,
    "D3DRS_TEXTUREFACTOR": 41, "D3DRS_CLIPPING": 136, "D3DRS_LOCALVIEWER": 137,
    "D3DRS_FOGVERTEXMODE": 138, "D3DRS_COLORWRITEENABLE": 168, "D3DRS_MULTISAMPLEANTIALIAS": 172,
    "D3DRS_NORMALIZENORMALS": 177, "D3DRS_DIFFUSEMATERIALSOURCE": 145,
    "D3DRS_SPECULARMATERIALSOURCE": 146, "D3DRS_AMBIENTMATERIALSOURCE": 148,
    "D3DRS_EMISSIVEMATERIALSOURCE": 149, "D3DRS_AMBIENT": 141, "D3DRS_COLORVERTEX": 141,
    "D3DRS_BLENDOP": 169, "D3DRS_BLENDOPALPHA": 170, "D3DRS_SEPARATEALPHABLENDENABLE": 173,
    "D3DRS_SRCBLENDALPHA": 141 + 2, "D3DRS_DESTBLENDALPHA": 142 + 2,
    "D3DRS_DEPTHFUNC": 23, "D3DRS_STENCILENABLE": 52, "D3DRS_STENCILFUNC": 53,
    "D3DRS_STENCILREF": 54, "D3DRS_STENCILMASK": 55, "D3DRS_STENCILFAIL": 56,
    "D3DRS_STENCILZFAIL": 57, "D3DRS_STENCILPASS": 58, "D3DRS_STENCILWRITEMASK": 59,
    "D3DRS_CCW_STENCILFAIL": 64, "D3DRS_CCW_STENCILZFAIL": 65, "D3DRS_CCW_STENCILPASS": 66,
    "D3DRS_CCW_STENCILFUNC": 63, "D3DRS_SLOPESCALEDEPTHBIAS": 175,
    # D3DBLEND
    "D3DBLEND_ZERO": 1, "D3DBLEND_ONE": 2, "D3DBLEND_SRCCOLOR": 3,
    "D3DBLEND_INVSRCCOLOR": 4, "D3DBLEND_SRCALPHA": 5, "D3DBLEND_INVSRCALPHA": 6,
    "D3DBLEND_DESTALPHA": 7, "D3DBLEND_INVDESTALPHA": 8, "D3DBLEND_DESTCOLOR": 9,
    "D3DBLEND_INVDESTCOLOR": 10, "D3DBLEND_SRCALPHASAT": 11,
    # D3DBLENDOP
    "D3DBLENDOP_ADD": 1, "D3DBLENDOP_SUB": 2, "D3DBLENDOP_REVSUB": 3,
    "D3DBLENDOP_MIN": 4, "D3DBLENDOP_MAX": 5,
    # D3DCMP
    "D3DCMP_NEVER": 1, "D3DCMP_LESS": 2, "D3DCMP_EQUAL": 3, "D3DCMP_LESSEQUAL": 4,
    "D3DCMP_GREATER": 5, "D3DCMP_NOTEQUAL": 6, "D3DCMP_GREATEREQUAL": 7, "D3DCMP_ALWAYS": 8,
    # D3DCULL
    "D3DCULL_NONE": 1, "D3DCULL_CW": 2, "D3DCULL_CCW": 3,
    # D3DSTENCILOP
    "D3DSTENCILOP_KEEP": 1, "D3DSTENCILOP_ZERO": 2, "D3DSTENCILOP_REPLACE": 3,
    "D3DSTENCILOP_INCR": 4, "D3DSTENCILOP_INCRSAT": 5, "D3DSTENCILOP_DECR": 6,
    "D3DSTENCILOP_DECRSAT": 7,
    # D3DTEXTURESTAGESTATE
    "D3DTSS_VIEW": 0, "D3DTSS_PROJECTION": 1, "D3DTSS_TEXTURE0": 2,
    "D3DTSS_TEXTURE1": 3, "D3DTSS_TEXTURE2": 4, "D3DTSS_TEXTURE3": 5,
    "D3DTSS_TEXTURE4": 6, "D3DTSS_TEXTURE5": 7, "D3DTSS_TEXTURE6": 8, "D3DTSS_TEXTURE7": 9,
    "D3DTSS_COLOR0": 16, "D3DTSS_COLOR1": 17,
    "D3DTSS_TEXCOORDINDEX": 12, "D3DTSS_TCI_CAMERASPACEPOSITION": 13,
    "D3DTSS_TCI_CAMERASPACENORMAL": 14, "D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR": 15,
    "D3DTSS_TCI_PASSTHRU": 18,
    # D3DTEXTURESTATE
    "D3DTA_SELECTARG1": 17, "D3DTA_SELECTARG2": 18, "D3DTA_DIFFUSE": 1,
    "D3DTA_TEXTURE": 2, "D3DTA_TFACTOR": 3, "D3DTA_CURRENT": 4,
    # D3DTOP
    "D3DTOP_MODULATE": 3, "D3DTOP_MODULATE2X": 4, "D3DTOP_MODULATE4X": 5,
    "D3DTOP_SELECTARG1": 6, "D3DTOP_SELECTARG2": 7,
    "D3DTOP_BLENDDIFFUSEALPHA": 8, "D3DTOP_BLENDTEXTUREALPHA": 9,
    "D3DTOP_DISABLE": 1,
    # D3DSAMPLERSTATETYPE
    "D3DSAMP_ADDRESSU": 1, "D3DSAMP_ADDRESSV": 2, "D3DSAMP_ADDRESSW": 3,
    "D3DSAMP_BORDERCOLOR": 4, "D3DSAMP_MAGFILTER": 5, "D3DSAMP_MINFILTER": 6,
    "D3DSAMP_MIPFILTER": 7, "D3DSAMP_MAXANISOTROPY": 10, "D3DSAMP_MIPMAPLODBIAS": 8,
    # D3DTEXTUREADDRESSMODE
    "D3DTADDRESS_WRAP": 1, "D3DTADDRESS_MIRROR": 2, "D3DTADDRESS_CLAMP": 3,
    "D3DTADDRESS_BORDER": 4,
    # D3DTEXTUREFILTERTYPE
    "D3DTEXF_NONE": 0, "D3DTEXF_POINT": 1, "D3DTEXF_LINEAR": 2,
    "D3DTEXF_ANISOTROPIC": 3, "D3DTEXF_GAUSSIANQUAD": 4, "D3DTEXF_PYRAMIDALQUAD": 5,
    # D3DFILLMODE
    "D3DFILL_SOLID": 2, "D3DFILL_WIREFRAME": 3,
    # D3DSHADEMODE
    "D3DSHADE_GOURAUD": 2, "D3DSHADE_PHONG": 3, "D3DSHADE_FLAT": 4,
    # D3DCLEAR
    "D3DCLEAR_TARGET": 1, "D3DCLEAR_ZBUFFER": 2, "D3DCLEAR_STENCIL": 4,
    # D3DRS / прочее — уникальные значения
    "D3DRS_COLORWRITEENABLE1": 169, "D3DRS_COLORWRITEENABLE2": 170, "D3DRS_COLORWRITEENABLE3": 171,
    "D3DPERF_BeginEvent": 1, "D3DPERF_EndEvent": 2,
    "D3DISSUE_BEGIN": 0, "D3DISSUE_END": 1,
    "D3DGETDATA_FLUSH": 0,
    "D3D_LOCK_DISCARD": 2, "D3D_LOCK_NOOVERWRITE": 1, "D3D_LOCK_NOSYSLOCK": 4, "D3D_LOCK_READONLY": 8,
    "D3D_MAP_READ": 1, "D3D_MAP_WRITE_DISCARD": 2, "D3D_MAP_WRITE_NO_OVERWRITE": 4,
    "D3D_USAGE_DEFAULT": 0, "D3D_USAGE_DYNAMIC": 1, "D3D_USAGE_IMMUTABLE": 2,
    "D3DPOOL_DEFAULT": 0, "D3DPOOL_MANAGED": 1, "D3DPOOL_SCRATCH": 2, "D3DPOOL_SYSTEMMEM": 3,
    "D3DCLEAR_DEPTH": 0,
    "D3D_SDK_VERSION": 32,
    "D3DDEVCAPS_HWTRANSFORMANDLIGHT": 0x00040000, "D3DDEVCAPS_NPATCHES": 0x00020000,
    "D3DDEVCAPS_PUREDEVICE": 0x00000040,
    "D3DDEVINFO_VCACHE": 36,
    "D3DDEVTYPE_HAL": 1, "D3DDEVTYPE_REF": 2, "D3DDEVTYPE_SW": 3,
    "D3DDEVTYPE_NULL": 4,
    "D3DDBLENDOP": 1, "D3DCMPFUNC": 1, "D3DCULL": 1, "D3DFOG": 1,
    "D3DLIGHT9": 1, "D3DMATERIAL9": 1, "D3DFILL_SOLID": 2, "D3DQUERYTYPE": 1, "D3DRENDERSTATETYPE": 1, "D3DSAMPLERSTATETYPE": 1, "D3DSTENCILOP": 1, "D3DTEXTUREFILTERTYPE": 1, "D3DTOP": 1, "D3DCLEAR": 1, "D3D_CLEAR_DEPTH": 0, "D3D_CLEAR_STENCIL": 4,
    "D3DPRASTERCAPS_FOGTABLE": 0x00000040, "D3DPRASTERCAPS_SCISSORTEST": 0x00000020,
    "D3DPTEXTURECAPS_CUBEMAP": 0x00000400, "D3DPTEXTURECAPS_MIPMAP": 0x00000200,
    "D3DPTEXTURECAPS_NONPOW2CONDITIONAL": 0x00000100, "D3DPTEXTURECAPS_POW2": 0x00000200,
    "D3DPT_FORCE_DWORD": 0x80000000,
    "D3DQUERYTYPE_OCCLUSION": 1, "D3DQUERYTYPE_VCACHE": 2,
    "D3D_QUERY_OCCLUSION": 1, "D3D_FILTER": 1, "D3D_DRIVER_TYPE": 1,
    "D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST": 4,
    "D3D11_BIND_SHADER_RESOURCE": 64, "D3D10_BIND_SHADER_RESOURCE": 64,
    "D3D10_SHADER_PACK_MATRIX_ROW_MAJOR": 1,
    "D3D10_DRIVER_TYPE": 1,
    "D3D_CPU_ACCESS_WRITE": 2,
    "D3D_BIND_VERTEX_BUFFER": 1, "D3D_BIND_INDEX_BUFFER": 2,
    "D3D_COMMONSHADER_SAMPLER_SLOT_COUNT": 16,
    "D3D_FEATURE_LEVEL": 1,
    "D3DCAPS9": 1, "D3DADAPTER_IDENTIFIER9": 1, "D3DADAPTER_DEFAULT": 0,
    "D3DDISPLAYMODE": 1, "D3DGAMMARAMP": 1,
    "D3DLIGHT_DIRECTIONAL": 1, "D3DLIGHT_POINT": 2,
    "D3DCUBEMAP_FACES": 6,
    "D3DMCS_COLOR1": 1, "D3DMCS_MATERIAL": 2,
    "D3DMULTISAMPLE_NONE": 0,
    "D3DPMISCCAPS_MRTINDEPENDENTBITDEPTHS": 0x00000040,
    "D3DPRESENT_INTERVAL_DEFAULT": 0, "D3DPRESENT_INTERVAL_IMMEDIATE": 1, "D3DPRESENT_INTERVAL_ONE": 2,
    "D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL": 0x00000001,
    "D3DPRESENT_RATE_DEFAULT": 0,
    "D3DPRESENT_PARAMETERS": 1, "REG_PRIORITY_NORMAL": 0, "REG_PRIORITY_HIGH": 1,
    "D3DSGR_NO_CALIBRATION": 0,
    "D3D_SHADER_MACRO": 1,
    "D3DSTENCILCAPS_DECR": 1, "D3DSTENCILCAPS_DECRSAT": 2,
    "D3DSTENCILCAPS_INCR": 4, "D3DSTENCILCAPS_INCRSAT": 8,
    "D3DSBT_ALL": 0, "D3DSBT_PIXELSHADER": 1, "D3DSBT_VERTEXSHADER": 2,
    "D3D_SAMPLER_DESC": 1, "D3D_TEXTURE2D_DESC": 1, "D3D_SURFACE_DESC": 1,
    "D3D_BUFFER_DESC": 1, "D3D_DEPTH_STENCIL_DESC": 1, "D3D_RASTERIZER_DESC": 1,
    "D3D_VERTEXBUFFER_DESC": 1, "D3D_INDEXBUFFER_DESC": 1, "D3D_VIEWPORT": 1,
    "D3D_RECT": 1, "D3DCOLOR": 1, "D3DCOLOR_ARGB": 1, "D3DCOLOR_XRGB": 1, "D3DCOLOR_RGBA": 1,
    "D3D_COLORM_WRITEENABLE_RED": 1, "D3D_COLORM_WRITEENABLE_GREEN": 2,
    "D3D_COLORM_WRITEENABLE_BLUE": 4, "D3D_COLORM_WRITEENABLE_ALPHA": 8,
    "D3D_DEPTH_WRITE_MASK_ALL": 0xFFFFFFFF, "D3D_DEPTH_WRITE_MASK_ZERO": 0,
    "D3D_SUBRESOURCE_DATA": 1, "D3D_MAPPED_SUBRESOURCE": 1, "D3D_MAPPED_TEXTURE2D": 1,
    "D3D_USAGE": 1, "D3DUSAGE_DEPTHSTENCIL": 1, "D3DUSAGE_DYNAMIC": 2,
    "D3DUSAGE_IMMUTABLE": 4, "D3DUSAGE_QUERY_VERTEXTEXTURE": 8,
    "D3DUSAGE_RENDERTARGET": 16, "D3DUSAGE_SOFTWAREPROCESSING": 32, "D3DUSAGE_WRITEONLY": 64,
    "D3DDBLEND": 1, "D3DBLEND_DESTCOLOR": 9,
    "__D3DVERTEXELEMENT9": 1, "D3DVERTEXBUFFER_DESC": 1,
    "D3DFVF_XYZ": 0x2, "D3DFVF_XYZRHW": 0x4, "D3DFVF_PSIZE": 0x20,
    "D3DFVF_DIFFUSE": 0x40, "D3DFVF_SPECULAR": 0x80, "D3DFVF_TEX0": 0x100,
    "D3DFVF_TEX1": 0x200, "D3DFVF_TEX2": 0x400, "D3DFVF_TEX4": 0x800,
    "D3DFVF_POSITION_MASK": 0xF, "D3DFVF_TEXCOUNT_MASK": 0xF00,
    "D3DFVF_TEXCOUNT_SHIFT": 8, "D3DFVF_TEXCOORDSIZE3": 0x200,
    "D3DFFILL_SOLID": 2, "D3DFILL_WIREFRAME": 3,
    "D3DBLENDOP_INV": 1,
    "D3DADAPTER_D": 1,
    "D3D_OK": 0, "D3DERR_DEVICELOST": 0x88760008, "D3DERR_DEVICENOTRESET": 0x88760007,
    "D3DZB_TRUE": 1, "D3DZB_FALSE": 0,
    "D3D_DEBUG_INFO": 1,
}

# Идентификаторы, которые встречаются в коде, но не требуют точного значения.
GENERIC_PREFIXES = ("D3D", "D3DX", "D3Dxx", "D3D10", "D3D11", "REG_", "DPN", "XR_GUID",
                    "IEnum", "IDirectPlay", "ISerializable", "D3D_QUERY", "D3D_CLEAR",
                    "D3D_SAMPLER", "D3D_TEXTURE", "D3D_SURFACE", "D3D_BUFFER",
                    "D3D_DEPTH", "D3D_RASTERIZER", "D3D_VERTEXBUFFER", "D3D_INDEXBUFFER",
                    "D3D_VIEWPORT", "D3D_RECT", "D3DCOLOR", "D3D_COLORM", "D3D_USAGE",
                    "D3D_SUBRESOURCE", "D3D_MAPPED", "D3DUSAGE", "D3DFFILL", "D3DZB",
                    "D3DDEVINFO", "D3DDEVTYPE", "D3DDEV", "D3DDBLEND", "D3DCAPS",
                    "D3DADAPTER", "D3DPRASTERCAPS", "D3DPTEXTURECAPS", "D3DPT",
                    "D3DPRIORITY", "D3DPRESENT", "D3DQUERY", "D3D_DRIVER", "D3D_FILTER",
                    "D3D_FEATURE", "D3D_CPU", "D3D_BIND", "D3D_COMMON", "D3DDISPLAYMODE",
                    "D3DGAMMARAMP", "D3DLIGHT", "D3DMCS", "D3DMULTISAMPLE", "D3DPMI",
                    "D3DPOOL", "D3DCLEAR", "D3DCMP", "D3DCULL", "D3DSTENCILOP",
                    "D3DTEXTUREADDRESSMODE", "D3DTEXTUREFILTERTYPE", "D3DTOP", "D3DTS",
                    "D3DSAMP", "D3DSHADE", "D3DFILL", "D3DSTENCILCAPS", "D3DSBT",
                    "D3D3D", "D3D9", "D3DUtils", "D3DUtilsH", "D3D11_", "D3D10_",
                    "D3DX10_", "D3DX11_", "D3DXPC_", "D3DXPT_", "D3DXRS_", "D3DXFLOAT16",
                    "D3DXMACRO", "D3DXPC_", "D3DXSHADER_", "D3DXINCLUDE_", "D3DXIMAGE",
                    "D3DXIFF_", "D3DXMATRIX", "D3DXPLANE", "D3DXDEFAULT", "D3DX_FILTER",
                    "D3DX_CHANNEL", "D3DX_NORMALMAP", "D3DXPC", "D3DXVECTOR",
                    "D3DXVECTOR3", "D3DXVECTOR4", "D3DXVECTOR2", "D3DXCOLOR", "D3DXCOLORREF",
                    "D3DXFLOAT16", "D3DXMACRO", "D3DXDECLAREDATA", "D3DXCONSTANTDATA",
                    "D3DXTYPEINFO", "D3DXSHADERHANDLE", "D3DXINCLUDE", "D3DXIID",
                    "D3DXSHADERFLAG", "D3DXREGISTER", "D3DXGetDecl", "D3DXGetFV",
                    "D3DXGetImage", "D3DXCreate", "D3DXLoad", "D3DXSave", "D3DXFind",
                    "D3DXCompile", "D3DXCompute", "D3DXMatrix", "D3DXPlane", "D3DXFloat",
                    "D3DX10", "D3DX11", "D3DXTEX", "D3DX10Load", "D3DX10Save",
                    "D3DX11Load", "D3DX11Save", "D3DXGetDriver", "D3DXDeclarator",
                    "D3DXGetDeclLength", "D3DXGetDeclVertexSize", "D3DXLoadSurface",
                    "D3DXSaveSurface", "D3DXSaveTexture", "D3DXGetImageInfo",
                    "D3DXCreateTexture", "D3DXCreateTextureFrom", "D3DXCreateCube",
                    "D3DXCreateCubeTexture", "D3DXLoadTexture", "D3DXSaveTexture",
                    "D3DXFindShader", "D3DXCompileShader", "D3DXComputeNormalMap",
                    "D3DXGetDriver", "D3DXGetFV", "D3DXGetDecl", "D3DXMatrix", "D3DXPlane",
                    "D3DXFloat", "D3DXGetImage", "D3DXGetDriverLevel", "D3DXGetDeclLength",
                    "D3DXGetDeclVertexSize", "D3DXLoadTextureFromTexture",
                    "D3DXSaveTextureToMemory", "D3DXSaveTextureToFile", "D3DXTexture",
                    "D3DXFLOAT", "D3DXIID", "D3DX_", "D3DXWAV", "D3DXERR", "D3DXCONST",
                    "D3DXREF", "D3DXMACRO", "D3DXINCLUDE", "D3DXTEX", "D3DXPC",
                    "D3DXSHADER", "D3DXCONSTANT", "D3DXTYPE", "D3DXFLOAT16",
                    "D3DXMATRIX", "D3DXPLANE", "D3DXVECTOR", "D3DXCOLOR",
                    "D3DXIMAGE", "D3DXIFF", "D3DXNormalMap", "D3DX_CHANNEL",
                    "D3DX_FILTER", "D3DX_DEFAULT", "D3DXDECLAREDATA", "D3DXCONSTANTDATA",
                    "D3DXTYPEINFO", "D3DXSHADERHANDLE", "D3DXINCLUDE_TYPE",
                    "D3DXGetShaderComment", "D3DXSHADER_PACKMATRIX",
                    "D3DXSHADER_PREFER", "D3DXSHADER_DEBUG", "D3DXSHADER_CONSTANTINFO",
                    "D3DXPC_MATRIX", "D3DXPC_OBJECT", "D3DXPC_SCALAR", "D3DXPC_STRUCT",
                    "D3DXPC_VECTOR", "D3DXPC_MATRIX_ROWS", "D3DXPC_MATRIX_COLUMNS",
                    "D3DXPT_SAMPLER", "D3DXRS_BOOL", "D3DXRS_INT4", "D3DXMACRO",
                    "D3DX10_IFF", "D3DX11_IFF", "D3DX10Load", "D3DX10Save",
                    "D3DX11Load", "D3DX11Save", "D3DX10SaveTexture", "D3DX11SaveTexture",
                    "D3DX10LoadTexture", "D3DX11LoadTexture", "D3DX10LoadTextureFrom",
                    "D3DX11LoadTextureFrom", "D3DX10_SAVE", "D3DX10_LOAD",
                    "D3DXTEX_LOAD", "D3DX10Texture", "D3DX11Texture", "D3DXTEX",
                    "D3DXFLOAT16To32", "D3DXGetDriverLevel", "D3DXComputeNormalMap",
                    "D3DXLoadSurfaceFrom", "D3DXSaveSurfaceTo", "D3DXCreateCube",
                    "D3DXCreateTextureFrom", "D3DXCreateTexture", "D3DX10_",
                    "D3DX11_", "D3DX10I", "D3DX11I", "D3DX10T", "D3DX11T",
                    "D3DXFLOAT16", "D3DXPC", "D3DXPT", "D3DXRS", "D3DXI",
                    "D3DXSHADER", "D3DXINCLUDE", "D3DXTEX", "D3DXERR",
                    "D3DXNormalMap", "D3DXMatrix", "D3DXPlane", "D3DXFloat",
                    "D3DXFind", "D3DXCompile", "D3DXGet", "D3DXLoad", "D3DXSave",
                    "D3DXCreate", "D3DXDeclarator", "D3DXGetDriver", "D3DXGetFV",
                    "D3DXGetImage", "D3DXGetDecl", "D3DXSaveTexture", "D3DXLoadTexture",
                    "D3DXSaveSurface", "D3DXLoadSurface", "D3DXComputeNormalMap",
                    "D3DXSaveTextureTo", "D3DXLoadTextureFrom", "D3DXCreateCube",
                    "D3DXCreateTexture", "D3DXIID", "D3DXERR", "D3DXWAV",
                    "D3DXMACRO", "D3DXGetShaderComment", "D3DXFloat16To32",
                    "D3DX10LoadTexture", "D3DX11LoadTexture", "D3DX10SaveTexture",
                    "D3DX11SaveTexture", "D3DX10LoadTextureFromTexture",
                    "D3DX11LoadTextureFromTexture", "D3DXGetDeclLength",
                    "D3DXGetDeclVertexSize", "D3DXGetFV", "D3DXGetImageInfo",
                    "D3DXLoadTextureFromTexture", "D3DXSaveTextureToMemory",
                    "D3DXSaveTextureToFile", "D3DXSaveTextureToFileInMemory",
                    "D3DXPC_", "D3DXPT_", "D3DXRS_", "D3DXFLOAT16",
                    "D3DXMATRIX", "D3DXPLANE", "D3DXVECTOR", "D3DXCOLOR",
                    "D3DXIMAGE_INFO", "D3DXCONSTANTDATA", "D3DXDECLAREDATA",
                    "D3DXTYPEINFO", "D3DXSHADERHANDLE", "D3DXINCLUDE_TYPE",
                    "D3DXSHADER", "D3DXCHANNEL", "D3DXFILTER", "D3DXDEFAULT",
                    "D3DXMACRO", "D3DXERR", "D3DXIID", "D3DXNORMALMAP",
                    "D3DXSAVE", "D3DXLOAD", "D3DXCREATE", "D3DXGET", "D3DXFIND",
                    "D3DXCOMPILE", "D3DXCOMPUTE", "D3DXDECLARATOR",
                    "D3DXLOADSURFACE", "D3DXSAVESURFACE", "D3DXCREATETEXTURE",
                    "D3DXCREATECUBETEXTURE", "D3DXCREATETEXTUREFROMFILEINMEMORY",
                    "D3DXCREATECUBETEXTUREFROMFILEINMEMORY", "D3DXLOADSURFACEFROMSURFACE",
                    "D3DXMATRIXINVERSE", "D3DXMATRIXORTHOOFFCENTERLH",
                    "D3DXMATRIXTRANSPOSE", "D3DXPLANENORMALIZE", "D3DXPLANETRANSFORM",
                    "D3DXSHADER_PACKMATRIX_ROWMAJOR", "D3DXSHADER_PREFER_FLOW_CONTROL",
                    "D3DXSHADER_DEBUG", "D3DXSHADER_CONSTANTINFO", "D3DXSHADER_TYPEINFO",
                    "D3DXNORMALMAP_COMPUTE_OCCLUSION", "D3DXPC_MATRIX_ROWS",
                    "D3DXPC_MATRIX_COLUMNS", "D3DXPC_OBJECT", "D3DXPC_SCALAR",
                    "D3DXPC_STRUCT", "D3DXPC_VECTOR", "D3DXCHANNEL_RED",
                    "D3DXCHANNEL_GREEN", "D3DXCHANNEL_BLUE", "D3DXCHANNEL_ALPHA",
                    "D3DXCHANNEL_LUMINANCE", "D3DXFILTER_NONE", "D3DX_DEFAULT",
                    "D3DXPT_SAMPLER1D", "D3DXPT_SAMPLER2D", "D3DXPT_SAMPLER3D",
                    "D3DXPT_SAMPLERCUBE", "D3DXRS_BOOL", "D3DXRS_INT4", "D3DXRS_FLOAT4",
                    "D3DXIFF_", "D3DX10_IFF", "D3DX11_IFF", "D3DX10LoadTexture",
                    "D3DX10SaveTexture", "D3DX10LoadTextureFromTexture", "D3DX11LoadTexture",
                    "D3DX11SaveTexture", "D3DX11LoadTextureFromTexture", "D3DX10Texture",
                    "D3DX11Texture", "D3DXFLOAT16To32Array", "D3DXGetDriverLevel",
                    "D3DXComputeNormalMap", "D3DXLoadSurfaceFromSurface",
                    "D3DXSaveSurfaceToFileInMemory", "D3DXSaveTextureToFileInMemory",
                    "D3DXSaveTextureToFile", "D3DXSaveTextureToMemory", "D3DXCreateCube",
                    "D3DXCreateTexture", "D3DXCreateTextureFromFileInMemoryEx",
                    "D3DXCreateCubeTextureFromFileInMemoryEx", "D3DXFindShaderComment",
                    "D3DXGetDeclLength", "D3DXGetDeclVertexSize", "D3DXGetFVFVertexSize",
                    "D3DXGetImageInfoFromFileInMemory", "D3DXLoadTextureFromTexture",
                    "D3DX10LoadTextureFromTexture", "D3DX11LoadTextureFromTexture",
                    "D3DXMATRIX", "D3DXPLANE", "D3DXVECTOR", "D3DXVECTOR2",
                    "D3DXVECTOR3", "D3DXVECTOR4", "D3DXCOLOR", "D3DXCOLORREF",
                    "D3DXMACRO", "D3DXPC_", "D3DXPT_", "D3DXRS_", "D3DXIID",
                    "D3DXSHADER_", "D3DXINCLUDE_", "D3DXCONSTANTDATA", "D3DXTYPEINFO",
                    "D3DXDECLAREDATA", "D3DXSHADERHANDLE", "D3DXFLOAT16",
                    "D3DXSHADER_DEBUG", "D3DXSHADER_PREFER", "D3DXSHADER_PACKMATRIX",
                    "D3DXNORMALMAP_COMPUTE_OCCLUSION", "D3DXCHANNEL_", "D3DXFILTER_",
                    "D3DXIFF_", "D3DX10_", "D3DX11_", "D3DXERROR",
                    "D3DX10_SAVE", "D3DX10_LOAD", "D3DXTEX_", "D3DXFLOAT",
                    "D3DXDECLARATOR", "D3DXFVF", "D3DXGET", "D3DXSAVE", "D3DXLOAD",
                    "D3DXCREATE", "D3DXFIND", "D3DXCOMPILE", "D3DXCOMPUTE",
                    "D3DXMATRIXINVERSE", "D3DXMATRIXORTHO", "D3DXMATRIXTRANSPOSE",
                    "D3DXPLANENORMALIZE", "D3DXPLANETRANSFORM", "D3DXERR",
                    "D3DXDEVICE", "D3DXSTATE", "D3DXCONTEXT", "D3DXRESOURCE",
                    "D3DXSURFACE", "D3DXTEXTURE", "D3DXBUFFER", "D3DXVERTEX",
                    "D3DXINDEX", "D3DXVIEWPORT", "D3DXRECT", "D3DXCOLORREF",
                    "D3DXCONSTANT", "D3DXINCLUDE", "D3DXSHADER", "D3DXMACRO",
                    "D3DXDEFAULT", "D3DXPC", "D3DXPT", "D3DXRS", "D3DXIID",
                    "D3DXTEX", "D3DXFLOAT", "D3DXNORMAL", "D3DXCHANNEL",
                    "D3DXFILTER", "D3DXIFF", "D3DXERROR", "D3DXERR",
                    )


def main():
    # собираем все D3D-идентификаторы, встречающиеся в исходниках
    src = os.path.join(os.path.dirname(OUT), "..")
    ids = set()
    files = []
    for dp, dn, fn in os.walk(src):
        dn[:] = [d for d in dn if d not in ("3rd party", ".git", "build")]
        for f in fn:
            if not f.endswith((".h", ".cpp", ".inl", ".hpp")):
                continue
            path = os.path.join(dp, f)
            files.append(path)
            txt = open(path, encoding="utf-8", errors="ignore").read()
            for m in re.finditer(r"\b(D3D[A-Za-z_0-9]+|D3DX[A-Za-z_0-9]+)\b", txt):
                ids.add(m.group(1))
    # выкидываем имена, похожие на наши собственные заглушки
    ids = {i for i in ids if not i.startswith("D3DCompat")}

    # имена, используемые как ТИПЫ: определяем по употреблению «TYPE name»
    types = set()
    for _p in files:
        _txt = open(_p, encoding="utf-8", errors="ignore").read()
        for _m in re.finditer(
                r"\b(D3D[A-Za-z_0-9]+|D3DX[A-Za-z_0-9]*)\s+[A-Za-z_][A-Za-z_0-9]*\s*[;,)\[]",
                _txt):
            types.add(_m.group(1))
        # интерфейсы Direct3D (IDirect3D9, ID3D10*) — тоже типы
        for _m in re.finditer(r"\b(I?Direct3D[A-Za-z_0-9]*|ID3D[A-Za-z_0-9]*)\b", _txt):
            types.add(_m.group(1))

    lines = []
    lines.append("#pragma once")
    lines.append("")
    lines.append("// XR_MONOLITH_PORT: заглушка Direct3D 9 для Android.")
    lines.append("//")
    lines.append("// Абстрактный слой рендера X-Ray (src/Layers/xrRender) написан поверх D3D9:")
    lines.append("// константы состояний, форматы текстур, описание вершин. DirectX на")
    lines.append("// Android не существует, а слой нужен — на нём строится GLES-бэкенд.")
    lines.append("//")
    lines.append("// Значения важных констант (форматы, стадии, блендинг, фильтры) взяты из")
    lines.append("// оригинальных d3d9.h/d3dx9.h. Остальные — уникальные, но не")
    lines.append("// влияющие на логику: слой рендера использует их лишь как теги.")
    lines.append("")
    lines.append('#include "xrCore/xr_types.h"')
    lines.append("")

    lines.append("// --- базовые скалярные типы ---")
    lines.append("typedef DWORD D3DCOLOR;")
    # NOTE: BOOL/DWORD/UINT/LONG/BYTE/WORD/HRESULT уже определены в
    # xrCore/_types.h и в платформенных заголовках — свои определения давали
    # «typedef redefinition with different types». Добавляем только то, чего
    # в движке нет.
    for _t, _d in (("D3DFORMAT", "int"), ("FLOAT", "float"), ("SIZE_T", "unsigned long"),
                   ("D3DCOLOR", "DWORD")):
        lines.append("#ifndef %s" % _t)
        lines.append("typedef %s %s;" % (_d, _t))
        lines.append("#endif")
    lines.append("")
    lines.append("// --- прочие типы (используются в объявлениях) ---")
    for _name in sorted(types):
        if _name in STRUCTS or _name in ("D3DCOLOR", "D3DFORMAT", "FLOAT", "SIZE_T",
                                          ):
            continue
        # Интерфейсы Direct3D (ID3DBaseTexture и т.п.) вызываются через
        # макрос _RELEASE как (x)->Release(), поэтому им нужен класс,
        # а не целое число.
        if _name.startswith("ID3D") or _name.startswith("IDirect3D"):
            lines.append("class %s" % _name)
            lines.append("{")
            lines.append("public:")
            lines.append("\tvirtual void Release() {}")
            lines.append("\tvirtual void AddRef() {}")
            lines.append("};")
        else:
            lines.append("typedef int %s;" % _name)
    lines.append("")

    lines.append("// --- структуры с реально используемыми полями ---")
    for _name in sorted(STRUCTS):
        lines.append(STRUCTS[_name])
    lines.append("")
    lines.append("// --- значения, взятые из оригинальных заголовков ---")
    for name in sorted(KNOWN):
        if name in types:
            continue
        lines.append("#define %-46s %d" % (name, KNOWN[name]))
    lines.append("")
    lines.append("// --- остальные идентификаторы: уникальные значения ---")
    auto = 0x4000
    for name in sorted(ids):
        if name in KNOWN or name in types:
            continue
        if name.startswith("D3DCompat"):
            continue
        lines.append("#define %-46s %d" % (name, auto))
        auto += 1
    lines.append("")
    with open(os.path.join(OUT, "d3d9.h"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print("d3d9.h: констант %d (известных %d)" % (len(ids), len(KNOWN)))


if __name__ == "__main__":
    main()
