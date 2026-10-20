#pragma once

// XR_MONOLITH_PORT: макросы сборки цвета D3D. В d3d9compat.hpp их нет,
// а код (xr_ioc_cmd.h) их использует.
#ifndef D3DCOLOR_RGBA
#define D3DCOLOR_RGBA(r, g, b, a) ((((a) << 24) | ((r) << 16) | ((g) << 8) | (b)))
#endif

// XR_MONOLITH_PORT: штатная заглушка D3D9 из дерева monolith.
// Здесь объявляются только те имена, которых в ней нет.
#include "../d3d9compat.hpp"

// XR_MONOLITH_PORT: заглушка Direct3D 9 для Android.
//
// Абстрактный слой рендера X-Ray (src/Layers/xrRender) написан поверх D3D9:
// константы состояний, форматы текстур, описание вершин. DirectX на
// Android не существует, а слой нужен — на нём строится GLES-бэкенд.
//
// Значения важных констант (форматы, стадии, блендинг, фильтры) взяты из
// оригинальных d3d9.h/d3dx9.h. Остальные — уникальные, но не
// влияющие на логику: слой рендера использует их лишь как теги.

#include "xrCore/xr_types.h"

// --- базовые скалярные типы ---
typedef DWORD D3DCOLOR;
#ifndef FLOAT
typedef float FLOAT;
#endif
#ifndef SIZE_T
typedef unsigned long SIZE_T;
#endif
#ifndef D3DCOLOR
typedef DWORD D3DCOLOR;
#endif

// --- прочие типы (используются в объявлениях) ---
typedef int D3D10_BLEND;
typedef int D3D10_BLEND_DESC;
typedef int D3D10_BLEND_OP;
typedef int D3D10_BUFFER_DESC;
typedef int D3D10_CBUFFER_TYPE;
typedef int D3D10_COMPARISON_FUNC;
typedef int D3D10_CULL_MODE;
typedef int D3D10_DEPTH_STENCIL_DESC;
typedef int D3D10_DEPTH_STENCIL_VIEW_DESC;
typedef int D3D10_DRIVER_TYPE;
typedef int D3D10_FILL_MODE;
typedef int D3D10_FILTER;
typedef int D3D10_INCLUDE_TYPE;
typedef int D3D10_INPUT_ELEMENT_DESC;
typedef int D3D10_MAP;
typedef int D3D10_MAPPED_TEXTURE2D;
typedef int D3D10_MAPPED_TEXTURE3D;
typedef int D3D10_PRIMITIVE_TOPOLOGY;
typedef int D3D10_QUERY_DESC;
typedef int D3D10_RASTERIZER_DESC;
typedef int D3D10_RENDER_TARGET_VIEW_DESC;
typedef int D3D10_RESOURCE_DIMENSION;
typedef int D3D10_SAMPLER_DESC;
typedef int D3D10_SHADER_BUFFER_DESC;
typedef int D3D10_SHADER_DESC;
typedef int D3D10_SHADER_INPUT_BIND_DESC;
typedef int D3D10_SHADER_MACRO;
typedef int D3D10_SHADER_RESOURCE_VIEW_DESC;
typedef int D3D10_SHADER_TYPE_DESC;
typedef int D3D10_SHADER_VARIABLE_DESC;
typedef int D3D10_STENCIL_OP;
typedef int D3D10_SUBRESOURCE_DATA;
typedef int D3D10_TEXTURE1D_DESC;
typedef int D3D10_TEXTURE2D_DESC;
typedef int D3D10_TEXTURE3D_DESC;
typedef int D3D10_TEXTURE_ADDRESS_MODE;
typedef int D3D10_USAGE;
typedef int D3D10_VIEWPORT;
typedef int D3D11_BLEND;
typedef int D3D11_BLEND_DESC;
typedef int D3D11_BLEND_OP;
typedef int D3D11_BUFFER_DESC;
typedef int D3D11_CBUFFER_TYPE;
typedef int D3D11_COMPARISON_FUNC;
typedef int D3D11_CULL_MODE;
typedef int D3D11_DEPTH_STENCIL_DESC;
typedef int D3D11_DEPTH_STENCIL_VIEW_DESC;
typedef int D3D11_FILL_MODE;
typedef int D3D11_FILTER;
typedef int D3D11_INPUT_ELEMENT_DESC;
typedef int D3D11_MAP;
typedef int D3D11_MAPPED_SUBRESOURCE;
typedef int D3D11_PRIMITIVE_TOPOLOGY;
typedef int D3D11_QUERY_DESC;
typedef int D3D11_RASTERIZER_DESC;
typedef int D3D11_RENDER_TARGET_VIEW_DESC;
typedef int D3D11_RESOURCE_DIMENSION;
typedef int D3D11_SAMPLER_DESC;
typedef int D3D11_SHADER_BUFFER_DESC;
typedef int D3D11_SHADER_DESC;
typedef int D3D11_SHADER_INPUT_BIND_DESC;
typedef int D3D11_SHADER_RESOURCE_VIEW_DESC;
typedef int D3D11_SHADER_TYPE_DESC;
typedef int D3D11_SHADER_VARIABLE_DESC;
typedef int D3D11_STENCIL_OP;
typedef int D3D11_SUBRESOURCE_DATA;
typedef int D3D11_TEXTURE1D_DESC;
typedef int D3D11_TEXTURE2D_DESC;
typedef int D3D11_TEXTURE3D_DESC;
typedef int D3D11_TEXTURE_ADDRESS_MODE;
typedef int D3D11_UNORDERED_ACCESS_VIEW_DESC;
typedef int D3D11_USAGE;
typedef int D3D11_VIEWPORT;
typedef int D3D9;
typedef int D3DADAPTER_IDENTIFIER9;
typedef int D3DDEVINFO_VCACHE;
typedef int D3DDEVTYPE;
typedef int D3DLOCKED_BOX;
typedef int D3DLOCKED_RECT;
typedef int D3DPRESENT_PARAMETERS;
typedef int D3DSURFACE_DESC;
typedef int D3DX10_IMAGE_INFO;
typedef int D3DX10_IMAGE_LOAD_INFO;
typedef int D3DX11_IMAGE_INFO;
typedef int D3DX11_IMAGE_LOAD_INFO;
typedef int D3DXFLOAT16;
typedef int D3DXIMAGE_INFO;
typedef int D3DXINCLUDE_TYPE;
typedef int D3DXMACRO;
typedef int D3DXMATRIX;
typedef int D3DXPLANE;
typedef int D3DXVECTOR2;
typedef int D3DXVECTOR3;
typedef int D3DXVECTOR4;
typedef int D3D_BLEND_DESC;
typedef int D3D_BLEND_STATE;
typedef int D3D_DEPTH_STENCIL_DESC;
typedef int D3D_DEPTH_STENCIL_STATE;
typedef int D3D_DEPTH_STENCIL_VIEW_DESC;
typedef int D3D_QUERY;
typedef int D3D_QUERY_DESC;
typedef int D3D_RENDER_TARGET_VIEW_DESC;
typedef int D3D_SHADER_BUFFER_DESC;
typedef int D3D_SHADER_DESC;
typedef int D3D_SHADER_INPUT_BIND_DESC;
typedef int D3D_SHADER_RESOURCE_VIEW_DESC;
typedef int D3D_SHADER_TYPE_DESC;
typedef int D3D_SHADER_VARIABLE_DESC;
typedef int D3D_TEXTURE1D_DESC;
typedef int D3D_TEXTURE3D_DESC;
typedef int D3Dxx_COMPARISON_FUNC;
typedef int D3Dxx_DRIVER_TYPE;
typedef int D3Dxx_INPUT_ELEMENT_DESC;
typedef int D3Dxx_TEXTURE_ADDRESS_MODE;
typedef int Direct3D;
typedef int Direct3DCreate9;
class ID3D10BlendState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Blob
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Buffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10DepthStencilState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10DepthStencilView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Device
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Device1
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10GeometryShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Include
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10InputLayout
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10PixelShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Query
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10RasterizerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10RenderTargetView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Resource
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10SamplerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10ShaderReflection
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10ShaderReflectionConstantBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10ShaderReflectionType
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10ShaderReflectionVariable
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10ShaderResourceView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Texture1D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Texture2D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10Texture3D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D10VertexShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11BlendState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Buffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ClassLinkage
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11CommandList
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ComputeShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11DepthStencilState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11DepthStencilView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Device
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Device1
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11DeviceContext
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11DeviceContext1
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11DomainShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11GeometryShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11HullShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11InputLayout
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11PixelShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Query
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11RasterizerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11RenderTargetView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Resource
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11SamplerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ShaderReflection
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ShaderReflectionConstantBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ShaderReflectionType
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ShaderReflectionVariable
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11ShaderResourceView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Texture1D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Texture2D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11Texture3D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11UnorderedAccessView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3D11VertexShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DBaseTexture
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DBlendState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DBlob
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DDepthStencilState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DDepthStencilView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DDevice
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DDeviceContext
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DGeometryShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DInclude
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DIndexBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DInputLayout
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DPixelShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DQuery
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DRasterizerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DRenderTargetView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DResource
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DSamplerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DShaderReflection
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DShaderReflectionConstantBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DShaderReflectionType
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DShaderReflectionVariable
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DShaderResourceView
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DTexture1D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DTexture2D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DTexture3D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DUserDefinedAnnotation
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DVertexBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DVertexShader
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DXBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DXInclude
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DxxBlendState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DxxBuffer
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DxxDepthStencilState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DxxDevice
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DxxRasterizerState
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class ID3DxxTexture3D
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3D9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DBaseTexture9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DCubeTexture9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DDevice9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DIndexBuffer9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DPixelShader9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DQuery9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DStateBlock9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DSurface9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DTexture9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DVertexBuffer9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DVertexDeclaration9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DVertexShader9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};
class IDirect3DVolumeTexture9
{
public:
	virtual void Release() {}
	virtual void AddRef() {}
};

// --- структуры с реально используемыми полями ---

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


struct D3DDISPLAYMODE
{
    UINT Width;
    UINT Height;
    UINT Format;
};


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


struct D3DMATERIAL9
{
    D3DCOLOR Diffuse;
    D3DCOLOR Ambient;
    D3DCOLOR Specular;
    D3DCOLOR Emissive;
    float Power;
};


struct D3DVIEWPORT9
{
    DWORD X, Y, Width, Height, MinZ, MaxZ;
};


struct D3D_ADAPTER_IDENTIFIER9
{
    UINT DriverVersion;
    UINT VendorId;
    UINT DeviceId;
    UINT SubSystemId;
    UINT Revision;
    SIZE_T DriverSize;
};


struct D3D_BUFFER_DESC
{
    UINT Size;
    UINT Usage;
    UINT BindFlags;
};


enum D3D_CBUFFER_TYPE
{
    D3D_CBUFFER_TYPE_CBUFFER = 0,
    D3D_CBUFFER_TYPE_CONSTANTBUFFER = 1
};


enum D3D_DEPTH_WRITE_MASK
{
    D3D_DEPTH_WRITE_MASK_ZERO = 0,
    D3D_DEPTH_WRITE_MASK_ALL = 0xFFFFFFFF
};


enum D3D_DRIVER_TYPE
{
    D3D_DRIVER_TYPE_UNKNOWN = 0,
    D3D_DRIVER_TYPE_HARDWARE = 1,
    D3D_DRIVER_TYPE_REFERENCE = 2,
    D3D_DRIVER_TYPE_SOFTWARE = 3,
    D3D_DRIVER_TYPE_NULL = 4
};


enum D3D_FEATURE
{
    D3D_FEATURE_MIP_VERTEX_LOD = 0x1
};


enum D3D_FEATURE_LEVEL
{
    D3D_FEATURE_LEVEL_9_1 = 0x9100,
    D3D_FEATURE_LEVEL_9_2 = 0x9200,
    D3D_FEATURE_LEVEL_9_3 = 0x9300,
    D3D_FEATURE_LEVEL_10_0 = 0xa000,
    D3D_FEATURE_LEVEL_11_0 = 0xb000
};


enum D3D_FILTER
{
    D3D_FILTER_NONE = 0,
    D3D_FILTER_POINT = 1,
    D3D_FILTER_LINEAR = 2
};


struct D3D_INDEXBUFFER_DESC
{
    UINT Size;
    UINT Usage;
    UINT Format;
};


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


struct D3D_LOCKED_BOX
{
    POINT Min;
    POINT Max;
    void* pBits;
};


struct D3D_LOCKED_RECT
{
    RECT rArea;
    void* pBits;
};


enum D3D_MAP
{
    D3D_MAP_READ = 1,
    D3D_MAP_WRITE_DISCARD = 2,
    D3D_MAP_WRITE_NO_OVERWRITE = 4
};


struct D3D_MAPPED_SUBRESOURCE
{
    void* pData;
    UINT RowPitch;
    UINT DepthPitch;
};


struct D3D_MAPPED_TEXTURE2D
{
    void* pData;
    UINT Pitch;
};


enum D3D_PRIMITIVE_TOPOLOGY
{
    D3DPT_TOPOLOGY_UNDEFINED = 0,
    D3DPT_TOPOLOGY_POINTLIST = 1,
    D3DPT_TOPOLOGY_LINELIST = 3,
    D3DPT_TOPOLOGY_TRIANGLELIST = 5
};


struct D3D_RASTERIZER_DESC
{
    UINT FillMode;
    UINT CullMode;
    BOOL DepthClip;
    BOOL ScissorEnable;
};


struct D3D_RECT
{
    LONG left, top, right, bottom;
};


enum D3D_RESOURCE_DIMENSION
{
    D3D_RESOURCE_DIMENSION_UNKNOWN = 0,
    D3D_RESOURCE_DIMENSION_BUFFER = 1,
    D3D_RESOURCE_DIMENSION_TEXTURE2D = 3
};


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


enum D3D_SHADER_MACRO
{
    D3DSHADER_PREPROCESSOR = 1,
    D3DSHADER_DEBUG = 2
};


struct D3D_SUBRESOURCE_DATA
{
    const void* pData;
    UINT RowPitch;
    UINT DepthPitch;
};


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


enum D3D_TEXTURE_ADDRESS_MODE
{
    D3DTA_WRAP = 1,
    D3DTA_MIRROR = 2,
    D3DTA_CLAMP = 3,
    D3DTA_BORDER = 4
};


struct D3D_VERTEXBUFFER_DESC
{
    UINT Length;
    UINT Usage;
};


struct D3D_VIEWPORT
{
    DWORD X, Y, Width, Height, MinZ, MaxZ;
};


// --- значения, взятые из оригинальных заголовков ---
#define D3D10_BIND_SHADER_RESOURCE                     64
#define D3D10_SHADER_PACK_MATRIX_ROW_MAJOR             1
#define D3D11_BIND_SHADER_RESOURCE                     64
#define D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST          4
#define D3DADAPTER_D                                   1
#define D3DADAPTER_DEFAULT                             0
#define D3DBLENDOP_INV                                 1
#define D3DBLENDOP_REVSUB                              3
#define D3DBLENDOP_SUB                                 2
#define D3DCLEAR                                       1
#define D3DCLEAR_DEPTH                                 0
#define D3DCLEAR_STENCIL                               4
#define D3DCLEAR_TARGET                                1
#define D3DCLEAR_ZBUFFER                               2
#define D3DCUBEMAP_FACES                               6
#define D3DDBLEND                                      1
#define D3DDBLENDOP                                    1
#define D3DDEVCAPS_HWTRANSFORMANDLIGHT                 262144
#define D3DDEVCAPS_NPATCHES                            131072
#define D3DDEVCAPS_PUREDEVICE                          64
#define D3DDEVTYPE_HAL                                 1
#define D3DDEVTYPE_NULL                                4
#define D3DDEVTYPE_REF                                 2
#define D3DDEVTYPE_SW                                  3
#define D3DERR_DEVICELOST                              2289434632
#define D3DERR_DEVICENOTRESET                          2289434631
#define D3DFFILL_SOLID                                 2
#define D3DFMT_A4                                      30
#define D3DFMT_D32_LOCKABLE                            84
#define D3DFMT_R3G3B3                                  27
#define D3DFMT_R8                                      39
#define D3DFOG                                         1
#define D3DGETDATA_FLUSH                               0
#define D3DISSUE_BEGIN                                 0
#define D3DISSUE_END                                   1
#define D3DMCS_COLOR1                                  1
#define D3DMCS_MATERIAL                                2
#define D3DMULTISAMPLE_NONE                            0
#define D3DPERF_BeginEvent                             1
#define D3DPERF_EndEvent                               2
#define D3DPMISCCAPS_MRTINDEPENDENTBITDEPTHS           64
#define D3DPOOL_DEFAULT                                0
#define D3DPOOL_MANAGED                                1
#define D3DPOOL_SCRATCH                                2
#define D3DPOOL_SYSTEMMEM                              3
#define D3DPRASTERCAPS_FOGTABLE                        64
#define D3DPRASTERCAPS_SCISSORTEST                     32
#define D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL            1
#define D3DPRESENT_INTERVAL_DEFAULT                    0
#define D3DPRESENT_INTERVAL_IMMEDIATE                  1
#define D3DPRESENT_INTERVAL_ONE                        2
#define D3DPRESENT_RATE_DEFAULT                        0
#define D3DPTEXTURECAPS_CUBEMAP                        1024
#define D3DPTEXTURECAPS_MIPMAP                         512
#define D3DPTEXTURECAPS_NONPOW2CONDITIONAL             256
#define D3DPTEXTURECAPS_POW2                           512
#define D3DQUERYTYPE                                   1
#define D3DQUERYTYPE_OCCLUSION                         1
#define D3DQUERYTYPE_VCACHE                            2
#define D3DRS_ALPHAREFENABLE                           36
#define D3DRS_DEPTHFUNC                                23
#define D3DRS_FILLMODED                                35
#define D3DSBT_ALL                                     0
#define D3DSBT_PIXELSHADER                             1
#define D3DSBT_VERTEXSHADER                            2
#define D3DSGR_NO_CALIBRATION                          0
#define D3DSTENCILCAPS_DECR                            1
#define D3DSTENCILCAPS_DECRSAT                         2
#define D3DSTENCILCAPS_INCR                            4
#define D3DSTENCILCAPS_INCRSAT                         8
#define D3DTA_SELECTARG1                               17
#define D3DTA_SELECTARG2                               18
#define D3DTOP                                         1
#define D3DTSS_COLOR0                                  16
#define D3DTSS_COLOR1                                  17
#define D3DTSS_PROJECTION                              1
#define D3DTSS_TEXTURE0                                2
#define D3DTSS_TEXTURE1                                3
#define D3DTSS_TEXTURE2                                4
#define D3DTSS_TEXTURE3                                5
#define D3DTSS_TEXTURE4                                6
#define D3DTSS_TEXTURE5                                7
#define D3DTSS_TEXTURE6                                8
#define D3DTSS_TEXTURE7                                9
#define D3DTSS_VIEW                                    0
#define D3DUSAGE_IMMUTABLE                             4
#define D3DUSAGE_QUERY_VERTEXTEXTURE                   8
#define D3DVERTEXBUFFER_DESC                           1
#define D3DZB_FALSE                                    0
#define D3DZB_TRUE                                     1
#define D3D_BIND_INDEX_BUFFER                          2
#define D3D_BIND_VERTEX_BUFFER                         1
#define D3D_COLORM_WRITEENABLE_ALPHA                   8
#define D3D_COLORM_WRITEENABLE_BLUE                    4
#define D3D_COLORM_WRITEENABLE_GREEN                   2
#define D3D_COLORM_WRITEENABLE_RED                     1
#define D3D_COMMONSHADER_SAMPLER_SLOT_COUNT            16
#define D3D_CPU_ACCESS_WRITE                           2
#define D3D_DEBUG_INFO                                 1
#define D3D_LOCK_DISCARD                               2
#define D3D_LOCK_NOOVERWRITE                           1
#define D3D_LOCK_NOSYSLOCK                             4
#define D3D_LOCK_READONLY                              8
#define D3D_OK                                         0
#define D3D_SDK_VERSION                                32
#define D3D_SURFACE_DESC                               1
#define D3D_USAGE                                      1
#define D3D_USAGE_DEFAULT                              0
#define D3D_USAGE_DYNAMIC                              1
#define D3D_USAGE_IMMUTABLE                            2
#define REG_PRIORITY_HIGH                              1
#define REG_PRIORITY_NORMAL                            0
#define __D3DVERTEXELEMENT9                            1

// --- остальные идентификаторы: уникальные значения ---
#define D3D10GetGeometryShaderProfile                  16384
#define D3D10GetPixelShaderProfile                     16385
#define D3D10GetVertexShaderProfile                    16386
#define D3D10ReflectShader                             16387
#define D3D10_BIND_CONSTANT_BUFFER                     16388
#define D3D10_BIND_DEPTH_STENCIL                       16389
#define D3D10_BIND_INDEX_BUFFER                        16390
#define D3D10_BIND_RENDER_TARGET                       16391
#define D3D10_BIND_STREAM_OUTPUT                       16392
#define D3D10_BIND_UNORDERED_ACCESS                    16393
#define D3D10_BIND_VERTEX_BUFFER                       16394
#define D3D10_BLEND_BLEND_FACTOR                       16395
#define D3D10_BLEND_DEST_ALPHA                         16396
#define D3D10_BLEND_DEST_COLOR                         16397
#define D3D10_BLEND_INV_BLEND_FACTOR                   16398
#define D3D10_BLEND_INV_DEST_ALPHA                     16399
#define D3D10_BLEND_INV_DEST_COLOR                     16400
#define D3D10_BLEND_INV_SRC1_ALPHA                     16401
#define D3D10_BLEND_INV_SRC1_COLOR                     16402
#define D3D10_BLEND_INV_SRC_ALPHA                      16403
#define D3D10_BLEND_INV_SRC_COLOR                      16404
#define D3D10_BLEND_ONE                                16405
#define D3D10_BLEND_OP_ADD                             16406
#define D3D10_BLEND_OP_MAX                             16407
#define D3D10_BLEND_OP_MIN                             16408
#define D3D10_BLEND_OP_REV_SUBTRACT                    16409
#define D3D10_BLEND_OP_SUBTRACT                        16410
#define D3D10_BLEND_SRC1_ALPHA                         16411
#define D3D10_BLEND_SRC1_COLOR                         16412
#define D3D10_BLEND_SRC_ALPHA                          16413
#define D3D10_BLEND_SRC_ALPHA_SAT                      16414
#define D3D10_BLEND_SRC_COLOR                          16415
#define D3D10_BLEND_ZERO                               16416
#define D3D10_CLEAR_DEPTH                              16417
#define D3D10_CLEAR_STENCIL                            16418
#define D3D10_COLOR_WRITE_ENABLE_ALL                   16419
#define D3D10_COLOR_WRITE_ENABLE_BLUE                  16420
#define D3D10_COLOR_WRITE_ENABLE_GREEN                 16421
#define D3D10_COLOR_WRITE_ENABLE_RED                   16422
#define D3D10_COMMONSHADER_SAMPLER_SLOT_COUNT          16423
#define D3D10_COMPARISON_ALWAYS                        16424
#define D3D10_COMPARISON_EQUAL                         16425
#define D3D10_COMPARISON_GREATER                       16426
#define D3D10_COMPARISON_GREATER_EQUAL                 16427
#define D3D10_COMPARISON_LESS                          16428
#define D3D10_COMPARISON_LESS_EQUAL                    16429
#define D3D10_COMPARISON_NEVER                         16430
#define D3D10_COMPARISON_NOT_EQUAL                     16431
#define D3D10_CPU_ACCESS_READ                          16432
#define D3D10_CPU_ACCESS_WRITE                         16433
#define D3D10_CULL_BACK                                16434
#define D3D10_CULL_FRONT                               16435
#define D3D10_CULL_NONE                                16436
#define D3D10_DEPTH_WRITE_MASK_ALL                     16437
#define D3D10_DEPTH_WRITE_MASK_ZERO                    16438
#define D3D10_DRIVER_TYPE_HARDWARE                     16439
#define D3D10_DRIVER_TYPE_REFERENCE                    16440
#define D3D10_DSV_DIMENSION_TEXTURE1D                  16441
#define D3D10_DSV_DIMENSION_TEXTURE1DARRAY             16442
#define D3D10_DSV_DIMENSION_TEXTURE2D                  16443
#define D3D10_DSV_DIMENSION_TEXTURE2DARRAY             16444
#define D3D10_DSV_DIMENSION_TEXTURE2DMS                16445
#define D3D10_DSV_DIMENSION_TEXTURE2DMSARRAY           16446
#define D3D10_DSV_DIMENSION_UNKNOWN                    16447
#define D3D10_FILL_SOLID                               16448
#define D3D10_FILL_WIREFRAME                           16449
#define D3D10_FILTER_ANISOTROPIC                       16450
#define D3D10_FILTER_COMPARISON_ANISOTROPIC            16451
#define D3D10_FILTER_MIN_MAG_MIP_LINEAR                16452
#define D3D10_INPUT_PER_VERTEX_DATA                    16453
#define D3D10_MAP_READ                                 16454
#define D3D10_MAP_READ_WRITE                           16455
#define D3D10_MAP_WRITE                                16456
#define D3D10_MAP_WRITE_DISCARD                        16457
#define D3D10_MAP_WRITE_NO_OVERWRITE                   16458
#define D3D10_PRIMITIVE_TOPOLOGY_LINELIST              16459
#define D3D10_PRIMITIVE_TOPOLOGY_LINESTRIP             16460
#define D3D10_PRIMITIVE_TOPOLOGY_POINTLIST             16461
#define D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST          16462
#define D3D10_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP         16463
#define D3D10_PRIMITIVE_TOPOLOGY_UNDEFINED             16464
#define D3D10_QUERY_EVENT                              16465
#define D3D10_QUERY_OCCLUSION                          16466
#define D3D10_QUERY_OCCLUSION_PREDICATE                16467
#define D3D10_QUERY_PIPELINE_STATISTICS                16468
#define D3D10_QUERY_SO_OVERFLOW_PREDICATE              16469
#define D3D10_QUERY_SO_OVERFLOW_PREDICATE_STREAM0      16470
#define D3D10_QUERY_SO_OVERFLOW_PREDICATE_STREAM1      16471
#define D3D10_QUERY_SO_OVERFLOW_PREDICATE_STREAM2      16472
#define D3D10_QUERY_SO_OVERFLOW_PREDICATE_STREAM3      16473
#define D3D10_QUERY_SO_STATISTICS                      16474
#define D3D10_QUERY_SO_STATISTICS_STREAM0              16475
#define D3D10_QUERY_SO_STATISTICS_STREAM1              16476
#define D3D10_QUERY_SO_STATISTICS_STREAM2              16477
#define D3D10_QUERY_SO_STATISTICS_STREAM3              16478
#define D3D10_QUERY_TIMESTAMP                          16479
#define D3D10_QUERY_TIMESTAMP_DISJOINT                 16480
#define D3D10_REQ_TEXTURE2D_U_OR_V_DIMENSION           16481
#define D3D10_RESOURCE_DIMENSION_BUFFER                16482
#define D3D10_RESOURCE_DIMENSION_TEXTURE1D             16483
#define D3D10_RESOURCE_DIMENSION_TEXTURE2D             16484
#define D3D10_RESOURCE_DIMENSION_TEXTURE3D             16485
#define D3D10_RESOURCE_DIMENSION_UNKNOWN               16486
#define D3D10_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS     16487
#define D3D10_RESOURCE_MISC_BUFFER_STRUCTURED          16488
#define D3D10_RESOURCE_MISC_DRAWINDIRECT_ARGS          16489
#define D3D10_RESOURCE_MISC_GDI_COMPATIBLE             16490
#define D3D10_RESOURCE_MISC_GENERATE_MIPS              16491
#define D3D10_RESOURCE_MISC_RESOURCE_CLAMP             16492
#define D3D10_RESOURCE_MISC_SHARED                     16493
#define D3D10_RESOURCE_MISC_SHARED_KEYEDMUTEX          16494
#define D3D10_RESOURCE_MISC_TEXTURECUBE                16495
#define D3D10_RTV_DIMENSION_BUFFER                     16496
#define D3D10_RTV_DIMENSION_TEXTURE1D                  16497
#define D3D10_RTV_DIMENSION_TEXTURE1DARRAY             16498
#define D3D10_RTV_DIMENSION_TEXTURE2D                  16499
#define D3D10_RTV_DIMENSION_TEXTURE2DARRAY             16500
#define D3D10_RTV_DIMENSION_TEXTURE2DMS                16501
#define D3D10_RTV_DIMENSION_TEXTURE2DMSARRAY           16502
#define D3D10_RTV_DIMENSION_TEXTURE3D                  16503
#define D3D10_RTV_DIMENSION_UNKNOWN                    16504
#define D3D10_SIT_SAMPLER                              16505
#define D3D10_SIT_TEXTURE                              16506
#define D3D10_SRV_DIMENSION_BUFFER                     16507
#define D3D10_SRV_DIMENSION_BUFFEREX                   16508
#define D3D10_SRV_DIMENSION_TEXTURE1D                  16509
#define D3D10_SRV_DIMENSION_TEXTURE1DARRAY             16510
#define D3D10_SRV_DIMENSION_TEXTURE2D                  16511
#define D3D10_SRV_DIMENSION_TEXTURE2DARRAY             16512
#define D3D10_SRV_DIMENSION_TEXTURE2DMS                16513
#define D3D10_SRV_DIMENSION_TEXTURE2DMSARRAY           16514
#define D3D10_SRV_DIMENSION_TEXTURE3D                  16515
#define D3D10_SRV_DIMENSION_TEXTURECUBE                16516
#define D3D10_SRV_DIMENSION_TEXTURECUBEARRAY           16517
#define D3D10_SRV_DIMENSION_UNKNOWN                    16518
#define D3D10_STANDARD_MULTISAMPLE_PATTERN             16519
#define D3D10_STENCIL_OP_DECR                          16520
#define D3D10_STENCIL_OP_DECR_SAT                      16521
#define D3D10_STENCIL_OP_INCR                          16522
#define D3D10_STENCIL_OP_INCR_SAT                      16523
#define D3D10_STENCIL_OP_INVERT                        16524
#define D3D10_STENCIL_OP_KEEP                          16525
#define D3D10_STENCIL_OP_REPLACE                       16526
#define D3D10_STENCIL_OP_ZERO                          16527
#define D3D10_SVC_MATRIX_COLUMNS                       16528
#define D3D10_SVC_MATRIX_ROWS                          16529
#define D3D10_SVC_OBJECT                               16530
#define D3D10_SVC_SCALAR                               16531
#define D3D10_SVC_STRUCT                               16532
#define D3D10_SVC_VECTOR                               16533
#define D3D10_SVT_BOOL                                 16534
#define D3D10_SVT_FLOAT                                16535
#define D3D10_SVT_INT                                  16536
#define D3D10_SVT_UINT                                 16537
#define D3D10_TEXTURE_ADDRESS_BORDER                   16538
#define D3D10_TEXTURE_ADDRESS_CLAMP                    16539
#define D3D10_TEXTURE_ADDRESS_MIRROR                   16540
#define D3D10_TEXTURE_ADDRESS_MIRROR_ONCE              16541
#define D3D10_TEXTURE_ADDRESS_WRAP                     16542
#define D3D10_UAV_DIMENSION_BUFFER                     16543
#define D3D10_UAV_DIMENSION_TEXTURE1D                  16544
#define D3D10_UAV_DIMENSION_TEXTURE1DARRAY             16545
#define D3D10_UAV_DIMENSION_TEXTURE2D                  16546
#define D3D10_UAV_DIMENSION_TEXTURE2DARRAY             16547
#define D3D10_UAV_DIMENSION_TEXTURE3D                  16548
#define D3D10_UAV_DIMENSION_UNKNOWN                    16549
#define D3D10_USAGE_DEFAULT                            16550
#define D3D10_USAGE_DYNAMIC                            16551
#define D3D10_USAGE_IMMUTABLE                          16552
#define D3D10_USAGE_STAGING                            16553
#define D3D11CreateDevice                              16554
#define D3D11CreateDeviceAndSwapChain                  16555
#define D3D11_BIND_CONSTANT_BUFFER                     16556
#define D3D11_BIND_DEPTH_STENCIL                       16557
#define D3D11_BIND_INDEX_BUFFER                        16558
#define D3D11_BIND_RENDER_TARGET                       16559
#define D3D11_BIND_STREAM_OUTPUT                       16560
#define D3D11_BIND_UNORDERED_ACCESS                    16561
#define D3D11_BIND_VERTEX_BUFFER                       16562
#define D3D11_BLEND_BLEND_FACTOR                       16563
#define D3D11_BLEND_DEST_ALPHA                         16564
#define D3D11_BLEND_DEST_COLOR                         16565
#define D3D11_BLEND_INV_BLEND_FACTOR                   16566
#define D3D11_BLEND_INV_DEST_ALPHA                     16567
#define D3D11_BLEND_INV_DEST_COLOR                     16568
#define D3D11_BLEND_INV_SRC1_ALPHA                     16569
#define D3D11_BLEND_INV_SRC1_COLOR                     16570
#define D3D11_BLEND_INV_SRC_ALPHA                      16571
#define D3D11_BLEND_INV_SRC_COLOR                      16572
#define D3D11_BLEND_ONE                                16573
#define D3D11_BLEND_OP_ADD                             16574
#define D3D11_BLEND_OP_MAX                             16575
#define D3D11_BLEND_OP_MIN                             16576
#define D3D11_BLEND_OP_REV_SUBTRACT                    16577
#define D3D11_BLEND_OP_SUBTRACT                        16578
#define D3D11_BLEND_SRC1_ALPHA                         16579
#define D3D11_BLEND_SRC1_COLOR                         16580
#define D3D11_BLEND_SRC_ALPHA                          16581
#define D3D11_BLEND_SRC_ALPHA_SAT                      16582
#define D3D11_BLEND_SRC_COLOR                          16583
#define D3D11_BLEND_ZERO                               16584
#define D3D11_CLEAR_DEPTH                              16585
#define D3D11_CLEAR_STENCIL                            16586
#define D3D11_COLOR_WRITE_ENABLE_ALL                   16587
#define D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT          16588
#define D3D11_COMPARISON_ALWAYS                        16589
#define D3D11_COMPARISON_EQUAL                         16590
#define D3D11_COMPARISON_GREATER                       16591
#define D3D11_COMPARISON_GREATER_EQUAL                 16592
#define D3D11_COMPARISON_LESS                          16593
#define D3D11_COMPARISON_LESS_EQUAL                    16594
#define D3D11_COMPARISON_NEVER                         16595
#define D3D11_COMPARISON_NOT_EQUAL                     16596
#define D3D11_CPU_ACCESS_READ                          16597
#define D3D11_CPU_ACCESS_WRITE                         16598
#define D3D11_CREATE_DEVICE_BGRA_SUPPORT               16599
#define D3D11_CREATE_DEVICE_DEBUG                      16600
#define D3D11_CULL_BACK                                16601
#define D3D11_CULL_FRONT                               16602
#define D3D11_CULL_NONE                                16603
#define D3D11_DEPTH_WRITE_MASK_ALL                     16604
#define D3D11_DEPTH_WRITE_MASK_ZERO                    16605
#define D3D11_DRIVER_TYPE_HARDWARE                     16606
#define D3D11_DRIVER_TYPE_REFERENCE                    16607
#define D3D11_DSV_DIMENSION_TEXTURE1D                  16608
#define D3D11_DSV_DIMENSION_TEXTURE1DARRAY             16609
#define D3D11_DSV_DIMENSION_TEXTURE2D                  16610
#define D3D11_DSV_DIMENSION_TEXTURE2DARRAY             16611
#define D3D11_DSV_DIMENSION_TEXTURE2DMS                16612
#define D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY           16613
#define D3D11_DSV_DIMENSION_UNKNOWN                    16614
#define D3D11_FILL_SOLID                               16615
#define D3D11_FILL_WIREFRAME                           16616
#define D3D11_FILTER_ANISOTROPIC                       16617
#define D3D11_FILTER_COMPARISON_ANISOTROPIC            16618
#define D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT 16619
#define D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT          16620
#define D3D11_FILTER_MIN_MAG_MIP_LINEAR                16621
#define D3D11_FILTER_MIN_MAG_MIP_POINT                 16622
#define D3D11_INPUT_PER_VERTEX_DATA                    16623
#define D3D11_MAP_READ                                 16624
#define D3D11_MAP_READ_WRITE                           16625
#define D3D11_MAP_WRITE                                16626
#define D3D11_MAP_WRITE_DISCARD                        16627
#define D3D11_MAP_WRITE_NO_OVERWRITE                   16628
#define D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST 16629
#define D3D11_PRIMITIVE_TOPOLOGY_LINELIST              16630
#define D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP             16631
#define D3D11_PRIMITIVE_TOPOLOGY_POINTLIST             16632
#define D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP         16633
#define D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED             16634
#define D3D11_QUERY_EVENT                              16635
#define D3D11_QUERY_OCCLUSION                          16636
#define D3D11_QUERY_OCCLUSION_PREDICATE                16637
#define D3D11_QUERY_PIPELINE_STATISTICS                16638
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE              16639
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM0      16640
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM1      16641
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM2      16642
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM3      16643
#define D3D11_QUERY_SO_STATISTICS                      16644
#define D3D11_QUERY_SO_STATISTICS_STREAM0              16645
#define D3D11_QUERY_SO_STATISTICS_STREAM1              16646
#define D3D11_QUERY_SO_STATISTICS_STREAM2              16647
#define D3D11_QUERY_SO_STATISTICS_STREAM3              16648
#define D3D11_QUERY_TIMESTAMP                          16649
#define D3D11_QUERY_TIMESTAMP_DISJOINT                 16650
#define D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION           16651
#define D3D11_RESOURCE_DIMENSION_BUFFER                16652
#define D3D11_RESOURCE_DIMENSION_TEXTURE1D             16653
#define D3D11_RESOURCE_DIMENSION_TEXTURE2D             16654
#define D3D11_RESOURCE_DIMENSION_TEXTURE3D             16655
#define D3D11_RESOURCE_DIMENSION_UNKNOWN               16656
#define D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS     16657
#define D3D11_RESOURCE_MISC_BUFFER_STRUCTURED          16658
#define D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS          16659
#define D3D11_RESOURCE_MISC_GDI_COMPATIBLE             16660
#define D3D11_RESOURCE_MISC_GENERATE_MIPS              16661
#define D3D11_RESOURCE_MISC_RESOURCE_CLAMP             16662
#define D3D11_RESOURCE_MISC_SHARED                     16663
#define D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX          16664
#define D3D11_RESOURCE_MISC_TEXTURECUBE                16665
#define D3D11_RTV_DIMENSION_BUFFER                     16666
#define D3D11_RTV_DIMENSION_TEXTURE1D                  16667
#define D3D11_RTV_DIMENSION_TEXTURE1DARRAY             16668
#define D3D11_RTV_DIMENSION_TEXTURE2D                  16669
#define D3D11_RTV_DIMENSION_TEXTURE2DARRAY             16670
#define D3D11_RTV_DIMENSION_TEXTURE2DMS                16671
#define D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY           16672
#define D3D11_RTV_DIMENSION_TEXTURE3D                  16673
#define D3D11_RTV_DIMENSION_UNKNOWN                    16674
#define D3D11_SDK_VERSION                              16675
#define D3D11_SIT_UAV_RWTYPED                          16676
#define D3D11_SRV_DIMENSION_BUFFER                     16677
#define D3D11_SRV_DIMENSION_BUFFEREX                   16678
#define D3D11_SRV_DIMENSION_TEXTURE1D                  16679
#define D3D11_SRV_DIMENSION_TEXTURE1DARRAY             16680
#define D3D11_SRV_DIMENSION_TEXTURE2D                  16681
#define D3D11_SRV_DIMENSION_TEXTURE2DARRAY             16682
#define D3D11_SRV_DIMENSION_TEXTURE2DMS                16683
#define D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY           16684
#define D3D11_SRV_DIMENSION_TEXTURE3D                  16685
#define D3D11_SRV_DIMENSION_TEXTURECUBE                16686
#define D3D11_SRV_DIMENSION_TEXTURECUBEARRAY           16687
#define D3D11_SRV_DIMENSION_UNKNOWN                    16688
#define D3D11_STANDARD_MULTISAMPLE_PATTERN             16689
#define D3D11_STENCIL_OP_DECR                          16690
#define D3D11_STENCIL_OP_DECR_SAT                      16691
#define D3D11_STENCIL_OP_INCR                          16692
#define D3D11_STENCIL_OP_INCR_SAT                      16693
#define D3D11_STENCIL_OP_INVERT                        16694
#define D3D11_STENCIL_OP_KEEP                          16695
#define D3D11_STENCIL_OP_REPLACE                       16696
#define D3D11_STENCIL_OP_ZERO                          16697
#define D3D11_TEXTURE_ADDRESS_BORDER                   16698
#define D3D11_TEXTURE_ADDRESS_CLAMP                    16699
#define D3D11_TEXTURE_ADDRESS_MIRROR                   16700
#define D3D11_TEXTURE_ADDRESS_MIRROR_ONCE              16701
#define D3D11_TEXTURE_ADDRESS_WRAP                     16702
#define D3D11_UAV_DIMENSION_BUFFER                     16703
#define D3D11_UAV_DIMENSION_TEXTURE1D                  16704
#define D3D11_UAV_DIMENSION_TEXTURE1DARRAY             16705
#define D3D11_UAV_DIMENSION_TEXTURE2D                  16706
#define D3D11_UAV_DIMENSION_TEXTURE2DARRAY             16707
#define D3D11_UAV_DIMENSION_TEXTURE3D                  16708
#define D3D11_UAV_DIMENSION_UNKNOWN                    16709
#define D3D11_USAGE_DEFAULT                            16710
#define D3D11_USAGE_DYNAMIC                            16711
#define D3D11_USAGE_IMMUTABLE                          16712
#define D3D11_USAGE_STAGING                            16713
#define D3DBACKBUFFER_TYPE_MONO                        16714
#define D3DBLEND_INVSRCCOLOR2                          16715
#define D3DBLEND_SRCCOLOR2                             16716
#define D3DCOMPILE_DEBUG                               16717
#define D3DCOMPILE_ENABLE_BACKWARDS_COMPATIBILITY      16718
#define D3DCOMPILE_OPTIMIZATION_LEVEL3                 16719
#define D3DCOMPILE_PACK_MATRIX_ROW_MAJOR               16720
#define D3DCREATE_HARDWARE_VERTEXPROCESSING            16721
#define D3DCREATE_MIXED_VERTEXPROCESSING               16722
#define D3DCREATE_MULTITHREADED                        16723
#define D3DCREATE_PUREDEVICE                           16724
#define D3DCREATE_SOFTWARE_VERTEXPROCESSING            16725
#define D3DCompile                                     16726
#define D3DCompiler                                    16727
#define D3DDECLTYPED3DCOLOR                            16728
#define D3DDisassemble                                 16729
#define D3DFMT_AT1N                                    16730
#define D3DFMT_AT2N                                    16731
#define D3DFMT_ATI1                                    16732
#define D3DFMT_ATI2                                    16733
#define D3DFMT_BC4S                                    16734
#define D3DFMT_BC4U                                    16735
#define D3DFMT_BC5S                                    16736
#define D3DFMT_BC5U                                    16737
#define D3DFMT_DX10                                    16738
#define D3DFMT_GLI1                                    16739
#define D3DFMT_S1D15                                   16740
#define D3DFMT_S8D24                                   16741
#define D3DFMT_W11V11U10                               16742
#define D3DFMT_X4S4D24                                 16743
#define D3DFMT_X8D24                                   16744
#define D3DFOG_LINEAR                                  16745
#define D3DFOG_NONE                                    16746
#define D3DFormat                                      16747
#define D3DGetInputSignatureBlob                       16748
#define D3DHLSL                                        16749
#define D3DINDEXBUFFER_DESC                            16750
#define D3DLOCK_DISCARD                                16751
#define D3DLOCK_NOOVERWRITE                            16752
#define D3DLOCK_NOSYSLOCK                              16753
#define D3DLOCK_READONLY                               16754
#define D3DMATRIX                                      16755
#define D3DPRIORITY                                    16756
#define D3DQUERYTYPE_EVENT                             16757
#define D3DRESOURCETYPE                                16758
#define D3DRTYPE_CUBETEXTURE                           16759
#define D3DRTYPE_SURFACE                               16760
#define D3DRTYPE_TEXTURE                               16761
#define D3DReflect                                     16762
#define D3DReflectShader                               16763
#define D3DTEXTUREADDRESSMODE                          16764
#define D3DTEXTUREFILTER                               16765
#define D3DTOP_                                        16766
#define D3DTSS_                                        16767
#define D3DUSAGE_QUERY_FILTER                          16768
#define D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING        16769
#define D3DUtils                                       16770
#define D3DUtilsH                                      16771
#define D3DVERTEXTEXTURESAMPLER0                       16772
#define D3DX                                           16773
#define D3DX10Core                                     16774
#define D3DX10CreateDeviceAndSwapChain                 16775
#define D3DX10CreateTextureFromMemory                  16776
#define D3DX10FilterTexture                            16777
#define D3DX10GetFeatureLevel1                         16778
#define D3DX10GetImageInfoFromMemory                   16779
#define D3DX10LoadTextureFromTexture                   16780
#define D3DX10SaveTextureToFile                        16781
#define D3DX10SaveTextureToMemory                      16782
#define D3DX10Tex                                      16783
#define D3DX10_FILTER_POINT                            16784
#define D3DX10_IFF_BMP                                 16785
#define D3DX10_IFF_DDS                                 16786
#define D3DX10_IFF_JPG                                 16787
#define D3DX10_IFF_PNG                                 16788
#define D3DX10_TEXTURE_LOAD_INFO                       16789
#define D3DX11CreateTextureFromMemory                  16790
#define D3DX11FilterTexture                            16791
#define D3DX11GetImageInfoFromMemory                   16792
#define D3DX11LoadTextureFromTexture                   16793
#define D3DX11SaveTextureToFile                        16794
#define D3DX11SaveTextureToMemory                      16795
#define D3DX11_IFF_BMP                                 16796
#define D3DX11_IFF_DDS                                 16797
#define D3DX11_IFF_JPG                                 16798
#define D3DX11_IFF_PNG                                 16799
#define D3DXCompileShader                              16800
#define D3DXComputeNormalMap                           16801
#define D3DXCreateCubeTextureFromFileInMemoryEx        16802
#define D3DXCreateTexture                              16803
#define D3DXCreateTextureFromFileInMemoryEx            16804
#define D3DXCreateVolumeTexture                        16805
#define D3DXDeclaratorFromFVF                          16806
#define D3DXDisassembleShader                          16807
#define D3DXFindShaderComment                          16808
#define D3DXFloat16To32Array                           16809
#define D3DXFloat32To16Array                           16810
#define D3DXGetDeclLength                              16811
#define D3DXGetDeclVertexSize                          16812
#define D3DXGetDriverLevel                             16813
#define D3DXGetFVFVertexSize                           16814
#define D3DXGetImageInfoFromFileInMemory               16815
#define D3DXGetPixelShaderProfile                      16816
#define D3DXGetVertexShaderProfile                     16817
#define D3DXIFF_DDS                                    16818
#define D3DXIFF_JPG                                    16819
#define D3DXIFF_PNG                                    16820
#define D3DXIFF_TGA                                    16821
#define D3DXLoadSurfaceFromSurface                     16822
#define D3DXMatrixIdentity                             16823
#define D3DXMatrixInverse                              16824
#define D3DXMatrixMultiply                             16825
#define D3DXMatrixOrthoOffCenterLH                     16826
#define D3DXMatrixScaling                              16827
#define D3DXMatrixTranslation                          16828
#define D3DXMatrixTranspose                            16829
#define D3DXPC_MATRIX_COLUMNS                          16830
#define D3DXPC_MATRIX_ROWS                             16831
#define D3DXPC_OBJECT                                  16832
#define D3DXPC_SCALAR                                  16833
#define D3DXPC_STRUCT                                  16834
#define D3DXPC_VECTOR                                  16835
#define D3DXPT_SAMPLER                                 16836
#define D3DXPT_SAMPLER1D                               16837
#define D3DXPT_SAMPLER2D                               16838
#define D3DXPT_SAMPLER3D                               16839
#define D3DXPT_SAMPLERCUBE                             16840
#define D3DXPlaneDotCoord                              16841
#define D3DXPlaneDotNormal                             16842
#define D3DXPlaneNormalize                             16843
#define D3DXPlaneTransform                             16844
#define D3DXRS_BOOL                                    16845
#define D3DXRS_INT4                                    16846
#define D3DXSHADER_CONSTANTINFO                        16847
#define D3DXSHADER_CONSTANTTABLE                       16848
#define D3DXSHADER_DEBUG                               16849
#define D3DXSHADER_PACKMATRIX_ROWMAJOR                 16850
#define D3DXSHADER_PREFER_FLOW_CONTROL                 16851
#define D3DXSHADER_TYPEINFO                            16852
#define D3DXSHADER_USE_LEGACY_D3DX9_31_DLL             16853
#define D3DXSaveSurfaceToFileInMemory                  16854
#define D3DXSaveTextureToFile                          16855
#define D3DXSaveTextureToFileInMemory                  16856
#define D3DXVec2Dot                                    16857
#define D3DXVec2Length                                 16858
#define D3DXVec3Cross                                  16859
#define D3DXVec3Dot                                    16860
#define D3DXVec3Length                                 16861
#define D3DXVec3Normalize                              16862
#define D3DXVec3Transform                              16863
#define D3DXVec3TransformCoordArray                    16864
#define D3DXVec3TransformNormal                        16865
#define D3DX_CHANNEL_LUMINANCE                         16866
#define D3DX_CHANNEL_RED                               16867
#define D3DX_DEFAULT                                   16868
#define D3DX_FILTER_NONE                               16869
#define D3DX_NORMALMAP_COMPUTE_OCCLUSION               16870
#define D3DX_Wrapper                                   16871
#define D3D_BIND_CONSTANT_BUFFER                       16872
#define D3D_BIND_DEPTH_STENCIL                         16873
#define D3D_BIND_RENDER_TARGET                         16874
#define D3D_BIND_SHADER_RESOURCE                       16875
#define D3D_BIND_STREAM_OUTPUT                         16876
#define D3D_BIND_UNORDERED_ACCESS                      16877
#define D3D_BLEND                                      16878
#define D3D_BLEND_BLEND_FACTOR                         16879
#define D3D_BLEND_DEST_ALPHA                           16880
#define D3D_BLEND_DEST_COLOR                           16881
#define D3D_BLEND_INV_BLEND_FACTOR                     16882
#define D3D_BLEND_INV_DEST_ALPHA                       16883
#define D3D_BLEND_INV_DEST_COLOR                       16884
#define D3D_BLEND_INV_SRC1_ALPHA                       16885
#define D3D_BLEND_INV_SRC1_COLOR                       16886
#define D3D_BLEND_INV_SRC_ALPHA                        16887
#define D3D_BLEND_INV_SRC_COLOR                        16888
#define D3D_BLEND_ONE                                  16889
#define D3D_BLEND_OP                                   16890
#define D3D_BLEND_OP_ADD                               16891
#define D3D_BLEND_OP_MAX                               16892
#define D3D_BLEND_OP_MIN                               16893
#define D3D_BLEND_OP_REV_SUBTRACT                      16894
#define D3D_BLEND_OP_SUBTRACT                          16895
#define D3D_BLEND_SRC1_ALPHA                           16896
#define D3D_BLEND_SRC1_COLOR                           16897
#define D3D_BLEND_SRC_ALPHA                            16898
#define D3D_BLEND_SRC_ALPHA_SAT                        16899
#define D3D_BLEND_SRC_COLOR                            16900
#define D3D_BLEND_ZERO                                 16901
#define D3D_COLOR_WRITE_ENABLE_ALL                     16902
#define D3D_COLOR_WRITE_ENABLE_BLUE                    16903
#define D3D_COLOR_WRITE_ENABLE_GREEN                   16904
#define D3D_COLOR_WRITE_ENABLE_RED                     16905
#define D3D_CPU_ACCESS_READ                            16906
#define D3D_CULL_BACK                                  16907
#define D3D_CULL_FRONT                                 16908
#define D3D_CULL_MODE                                  16909
#define D3D_CULL_NONE                                  16910
#define D3D_DSV_DIMENSION_TEXTURE1D                    16911
#define D3D_DSV_DIMENSION_TEXTURE1DARRAY               16912
#define D3D_DSV_DIMENSION_TEXTURE2D                    16913
#define D3D_DSV_DIMENSION_TEXTURE2DARRAY               16914
#define D3D_DSV_DIMENSION_TEXTURE2DMS                  16915
#define D3D_DSV_DIMENSION_TEXTURE2DMSARRAY             16916
#define D3D_DSV_DIMENSION_UNKNOWN                      16917
#define D3D_FEATURE_LEVEL_10_1                         16918
#define D3D_FEATURE_LEVEL_11_1                         16919
#define D3D_FEATURE_LEVEL_12_0                         16920
#define D3D_FEATURE_LEVEL_12_1                         16921
#define D3D_FILL_MODE                                  16922
#define D3D_FILL_SOLID                                 16923
#define D3D_FILL_WIREFRAME                             16924
#define D3D_FILTER_ANISOTROPIC                         16925
#define D3D_FILTER_COMPARISON_ANISOTROPIC              16926
#define D3D_FILTER_MIN_MAG_MIP_LINEAR                  16927
#define D3D_INPUT_PER_VERTEX_DATA                      16928
#define D3D_MAPPED_TEXTURE3D                           16929
#define D3D_MAP_READ_WRITE                             16930
#define D3D_MAP_WRITE                                  16931
#define D3D_PRIMITIVE_TOPOLOGY_LINELIST                16932
#define D3D_PRIMITIVE_TOPOLOGY_LINESTRIP               16933
#define D3D_PRIMITIVE_TOPOLOGY_POINTLIST               16934
#define D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST            16935
#define D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP           16936
#define D3D_PRIMITIVE_TOPOLOGY_UNDEFINED               16937
#define D3D_QUERY_OCCLUSION_PREDICATE                  16938
#define D3D_QUERY_PIPELINE_STATISTICS                  16939
#define D3D_QUERY_SO_OVERFLOW_PREDICATE                16940
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM0        16941
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM1        16942
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM2        16943
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM3        16944
#define D3D_QUERY_SO_STATISTICS                        16945
#define D3D_QUERY_SO_STATISTICS_STREAM0                16946
#define D3D_QUERY_SO_STATISTICS_STREAM1                16947
#define D3D_QUERY_SO_STATISTICS_STREAM2                16948
#define D3D_QUERY_SO_STATISTICS_STREAM3                16949
#define D3D_QUERY_TIMESTAMP                            16950
#define D3D_QUERY_TIMESTAMP_DISJOINT                   16951
#define D3D_REQ_TEXTURE2D_U_OR_V_DIMENSION             16952
#define D3D_RESOURCE_DIMENSION_TEXTURE1D               16953
#define D3D_RESOURCE_DIMENSION_TEXTURE3D               16954
#define D3D_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS       16955
#define D3D_RESOURCE_MISC_BUFFER_STRUCTURED            16956
#define D3D_RESOURCE_MISC_DRAWINDIRECT_ARGS            16957
#define D3D_RESOURCE_MISC_GDI_COMPATIBLE               16958
#define D3D_RESOURCE_MISC_GENERATE_MIPS                16959
#define D3D_RESOURCE_MISC_RESOURCE_CLAMP               16960
#define D3D_RESOURCE_MISC_SHARED                       16961
#define D3D_RESOURCE_MISC_SHARED_KEYEDMUTEX            16962
#define D3D_RESOURCE_MISC_TEXTURECUBE                  16963
#define D3D_RTV_DIMENSION_BUFFER                       16964
#define D3D_RTV_DIMENSION_TEXTURE1D                    16965
#define D3D_RTV_DIMENSION_TEXTURE1DARRAY               16966
#define D3D_RTV_DIMENSION_TEXTURE2D                    16967
#define D3D_RTV_DIMENSION_TEXTURE2DARRAY               16968
#define D3D_RTV_DIMENSION_TEXTURE2DMS                  16969
#define D3D_RTV_DIMENSION_TEXTURE2DMSARRAY             16970
#define D3D_RTV_DIMENSION_TEXTURE3D                    16971
#define D3D_RTV_DIMENSION_UNKNOWN                      16972
#define D3D_SRV_DIMENSION_BUFFER                       16973
#define D3D_SRV_DIMENSION_BUFFEREX                     16974
#define D3D_SRV_DIMENSION_TEXTURE1D                    16975
#define D3D_SRV_DIMENSION_TEXTURE1DARRAY               16976
#define D3D_SRV_DIMENSION_TEXTURE2D                    16977
#define D3D_SRV_DIMENSION_TEXTURE2DARRAY               16978
#define D3D_SRV_DIMENSION_TEXTURE2DMS                  16979
#define D3D_SRV_DIMENSION_TEXTURE2DMSARRAY             16980
#define D3D_SRV_DIMENSION_TEXTURE3D                    16981
#define D3D_SRV_DIMENSION_TEXTURECUBE                  16982
#define D3D_SRV_DIMENSION_TEXTURECUBEARRAY             16983
#define D3D_SRV_DIMENSION_UNKNOWN                      16984
#define D3D_STANDARD_MULTISAMPLE_PATTERN               16985
#define D3D_STENCIL_OP                                 16986
#define D3D_STENCIL_OP_DECR                            16987
#define D3D_STENCIL_OP_DECR_SAT                        16988
#define D3D_STENCIL_OP_INCR                            16989
#define D3D_STENCIL_OP_INCR_SAT                        16990
#define D3D_STENCIL_OP_INVERT                          16991
#define D3D_STENCIL_OP_KEEP                            16992
#define D3D_STENCIL_OP_REPLACE                         16993
#define D3D_STENCIL_OP_ZERO                            16994
#define D3D_TEXTURE_ADDRESS_BORDER                     16995
#define D3D_TEXTURE_ADDRESS_CLAMP                      16996
#define D3D_TEXTURE_ADDRESS_MIRROR                     16997
#define D3D_TEXTURE_ADDRESS_MIRROR_ONCE                16998
#define D3D_TEXTURE_ADDRESS_WRAP                       16999
#define D3D_UAV_DIMENSION_BUFFER                       17000
#define D3D_UAV_DIMENSION_TEXTURE1D                    17001
#define D3D_UAV_DIMENSION_TEXTURE1DARRAY               17002
#define D3D_UAV_DIMENSION_TEXTURE2D                    17003
#define D3D_UAV_DIMENSION_TEXTURE2DARRAY               17004
#define D3D_UAV_DIMENSION_TEXTURE3D                    17005
#define D3D_UAV_DIMENSION_UNKNOWN                      17006
#define D3D_USAGE_STAGING                              17007
#define D3Dx10core                                     17008
#define D3Dx11core                                     17009
#define D3DxxCreateDeviceAndSwapChain                  17010
#define D3DxxGetInputSignatureBlob                     17011
#define D3Dxx_ASYNC_GETDATA_DONOTFLUSH                 17012
#define D3Dxx_BIND_VERTEX_BUFFER                       17013
#define D3Dxx_BLEND_ONE                                17014
#define D3Dxx_BLEND_OP_ADD                             17015
#define D3Dxx_BLEND_ZERO                               17016
#define D3Dxx_COLOR_WRITE_ENABLE_ALL                   17017
#define D3Dxx_COLOR_WRITE_ENABLE_BLUE                  17018
#define D3Dxx_COLOR_WRITE_ENABLE_GREEN                 17019
#define D3Dxx_COLOR_WRITE_ENABLE_RED                   17020
#define D3Dxx_COMPARISON_ALWAYS                        17021
#define D3Dxx_COMPARISON_LESS                          17022
#define D3Dxx_CREATE_DEVICE_DEBUG                      17023
#define D3Dxx_CULL_BACK                                17024
#define D3Dxx_CULL_FRONT                               17025
#define D3Dxx_CULL_NONE                                17026
#define D3Dxx_FORMAT_SUPPORT_DEPTH_STENCIL             17027
#define D3Dxx_FORMAT_SUPPORT_RENDER_TARGET             17028
#define D3Dxx_FORMAT_SUPPORT_TEXTURE2D                 17029
#define D3Dxx_INPUT_PER_VERTEX_DATA                    17030
#define D3Dxx_MAP_WRITE_DISCARD                        17031
#define D3Dxx_PRIMITIVE_TOPOLOGY_LINELIST              17032
#define D3Dxx_PRIMITIVE_TOPOLOGY_TRIANGLELIST          17033
#define D3Dxx_REQ_TEXTURECUBE_DIMENSION                17034
#define D3Dxx_STENCIL_OP_KEEP                          17035

