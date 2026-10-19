#pragma once

// XR_MONOLITH_PORT: заглушка Direct3D 9 для Android.
//
// Абстрактный слой рендера X-Ray (src/Layers/xrRender) написан поверх D3D9:
// константы состояний, форматы текстур, описание вершин. DirectX на
// Android не существует, а слой нужен — на нём строится GLES-бэкенд.
//
// Значения важных констант (форматы, стадии, блендинг, фильтры) взяты из
// оригинальных d3d9.h/d3dx9.h. Остальные — уникальные, но не
// влияющие на логику: слой рендера использует их лишь как теги.

#include "../../xrCore/xr_types.h"

// --- базовые скалярные типы ---
typedef DWORD D3DCOLOR;
#ifndef D3DFORMAT
typedef int D3DFORMAT;
#endif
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
typedef int D3DBLEND;
typedef int D3DBLENDOP;
typedef int D3DCMPFUNC;
typedef int D3DCULL;
typedef int D3DDECLTYPE;
typedef int D3DDECLTYPE_D3DCOLOR;
typedef int D3DDECLTYPE_DEC3N;
typedef int D3DDECLTYPE_FLOAT1;
typedef int D3DDECLTYPE_FLOAT2;
typedef int D3DDECLTYPE_FLOAT3;
typedef int D3DDECLTYPE_FLOAT4;
typedef int D3DDECLTYPE_SHORT2;
typedef int D3DDECLTYPE_SHORT2N;
typedef int D3DDECLTYPE_SHORT4;
typedef int D3DDECLTYPE_SHORT4N;
typedef int D3DDECLTYPE_UBYTE4;
typedef int D3DDECLTYPE_UBYTE4N;
typedef int D3DDECLTYPE_UDEC3;
typedef int D3DDECLTYPE_USHORT2N;
typedef int D3DDECLTYPE_USHORT4N;
typedef int D3DDECLUSAGE;
typedef int D3DDEVINFO_VCACHE;
typedef int D3DDEVTYPE;
typedef int D3DFILLMODE;
typedef int D3DINDEXBUFFER_DESC;
typedef int D3DLOCKED_BOX;
typedef int D3DLOCKED_RECT;
typedef int D3DPRIMITIVETYPE;
typedef int D3DQUERYTYPE;
typedef int D3DRENDERSTATETYPE;
typedef int D3DSAMPLERSTATETYPE;
typedef int D3DSTENCILOP;
typedef int D3DSURFACE_DESC;
typedef int D3DTEXTUREADDRESS;
typedef int D3DVERTEXBUFFER_DESC;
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
typedef int D3D_DEPTH_STENCIL_STATE;
typedef int D3D_DEPTH_STENCIL_VIEW_DESC;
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


struct D3DGAMMARAMP
{
    float Red[256];
    float Green[256];
    float Blue[256];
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


struct D3DRECT
{
    LONG left, top, right, bottom;
};


struct D3DVERTEXELEMENT9
{
    WORD Stream;
    WORD Offset;
    BYTE Type;
    BYTE Usage;
    WORD UsageIndex;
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


enum D3D_BLEND
{
    D3DBLEND_ZERO = 1,
    D3DBLEND_ONE = 2,
    D3DBLEND_SRCCOLOR = 3,
    D3DBLEND_DESTCOLOR = 9,
    D3DBLEND_SRCALPHA = 5,
    D3DBLEND_INVSRCALPHA = 6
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


enum D3D_CULL_MODE
{
    D3DCULL_NONE = 1,
    D3DCULL_CCW = 2,
    D3DCULL_CW = 3
};


struct D3D_DEPTH_STENCIL_DESC
{
    UINT Width;
    UINT Height;
    D3DFORMAT Format;
    D3DFORMAT StencilFormat;
    UINT StencilReadMask;
    UINT StencilWriteMask;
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


enum D3D_FILL_MODE
{
    D3DFILL_POINT = 1,
    D3DFILL_WIREFRAME = 2,
    D3DFILL_SOLID = 3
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


struct D3D_SUBRESOURCE_DATA
{
    const void* pData;
    UINT RowPitch;
    UINT DepthPitch;
};


struct D3D_SURFACE_DESC
{
    UINT Width;
    UINT Height;
    D3DFORMAT Format;
    BOOL Lock;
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


enum D3D_USAGE
{
    D3DUSAGE_DYNAMIC = 0x00000020,
    D3DUSAGE_WRITEONLY = 0x00000040,
    D3DUSAGE_SOFTWAREPROCESSING = 0x00000080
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
#define D3DBLENDOP_ADD                                 1
#define D3DBLENDOP_INV                                 1
#define D3DBLENDOP_MAX                                 5
#define D3DBLENDOP_MIN                                 4
#define D3DBLENDOP_REVSUB                              3
#define D3DBLENDOP_SUB                                 2
#define D3DBLEND_DESTALPHA                             7
#define D3DBLEND_DESTCOLOR                             9
#define D3DBLEND_INVDESTALPHA                          8
#define D3DBLEND_INVDESTCOLOR                          10
#define D3DBLEND_INVSRCALPHA                           6
#define D3DBLEND_INVSRCCOLOR                           4
#define D3DBLEND_ONE                                   2
#define D3DBLEND_SRCALPHA                              5
#define D3DBLEND_SRCALPHASAT                           11
#define D3DBLEND_SRCCOLOR                              3
#define D3DBLEND_ZERO                                  1
#define D3DCLEAR                                       1
#define D3DCLEAR_DEPTH                                 0
#define D3DCLEAR_STENCIL                               4
#define D3DCLEAR_TARGET                                1
#define D3DCLEAR_ZBUFFER                               2
#define D3DCMP_ALWAYS                                  8
#define D3DCMP_EQUAL                                   3
#define D3DCMP_GREATER                                 5
#define D3DCMP_GREATEREQUAL                            7
#define D3DCMP_LESS                                    2
#define D3DCMP_LESSEQUAL                               4
#define D3DCMP_NEVER                                   1
#define D3DCMP_NOTEQUAL                                6
#define D3DCOLOR_ARGB                                  1
#define D3DCOLOR_RGBA                                  1
#define D3DCOLOR_XRGB                                  1
#define D3DCUBEMAP_FACES                               6
#define D3DCULL_CCW                                    3
#define D3DCULL_CW                                     2
#define D3DCULL_NONE                                   1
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
#define D3DFILL_SOLID                                  2
#define D3DFILL_WIREFRAME                              3
#define D3DFMT_A16B16G16R16                            36
#define D3DFMT_A16B16G16R16F                           113
#define D3DFMT_A1R5G5B5                                25
#define D3DFMT_A2B10G10R10                             24
#define D3DFMT_A2R10G10B10                             0
#define D3DFMT_A32B32G32R32F                           116
#define D3DFMT_A4                                      30
#define D3DFMT_A4R4G4B4                                26
#define D3DFMT_A8                                      28
#define D3DFMT_A8R8G8B8                                21
#define D3DFMT_D15S1                                   49
#define D3DFMT_D16                                     80
#define D3DFMT_D16_LOCKABLE                            70
#define D3DFMT_D24S8                                   83
#define D3DFMT_D24X4S4                                 84
#define D3DFMT_D24X8                                   85
#define D3DFMT_D32                                     88
#define D3DFMT_D32_LOCKABLE                            84
#define D3DFMT_DXT1                                    71
#define D3DFMT_DXT3                                    72
#define D3DFMT_DXT5                                    73
#define D3DFMT_G16R16                                  34
#define D3DFMT_G16R16F                                 112
#define D3DFMT_G32R32F                                 115
#define D3DFMT_R16F                                    111
#define D3DFMT_R32F                                    114
#define D3DFMT_R3G3B3                                  27
#define D3DFMT_R5G6B5                                  23
#define D3DFMT_R8                                      39
#define D3DFMT_R8G8B8                                  20
#define D3DFMT_UNKNOWN                                 0
#define D3DFMT_X1R5G5B5                                24
#define D3DFMT_X4R4G4B4                                26
#define D3DFMT_X8B8G8R8                                27
#define D3DFMT_X8R8G8B8                                22
#define D3DFOG                                         1
#define D3DFVF_DIFFUSE                                 64
#define D3DFVF_POSITION_MASK                           15
#define D3DFVF_PSIZE                                   32
#define D3DFVF_SPECULAR                                128
#define D3DFVF_TEX0                                    256
#define D3DFVF_TEX1                                    512
#define D3DFVF_TEX2                                    1024
#define D3DFVF_TEX4                                    2048
#define D3DFVF_TEXCOORDSIZE3                           512
#define D3DFVF_TEXCOUNT_MASK                           3840
#define D3DFVF_TEXCOUNT_SHIFT                          8
#define D3DFVF_XYZ                                     2
#define D3DFVF_XYZRHW                                  4
#define D3DGETDATA_FLUSH                               0
#define D3DISSUE_BEGIN                                 0
#define D3DISSUE_END                                   1
#define D3DLIGHT9                                      1
#define D3DLIGHT_DIRECTIONAL                           1
#define D3DLIGHT_POINT                                 2
#define D3DMATERIAL9                                   1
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
#define D3DPT_FORCE_DWORD                              2147483648
#define D3DPT_LINELIST                                 2
#define D3DPT_LINESTRIP                                3
#define D3DPT_POINTLIST                                1
#define D3DPT_TRIANGLEFAN                              6
#define D3DPT_TRIANGLELIST                             4
#define D3DPT_TRIANGLESTRIP                            5
#define D3DQUERYTYPE_OCCLUSION                         1
#define D3DQUERYTYPE_VCACHE                            2
#define D3DRS_ALPHABLENDENABLE                         27
#define D3DRS_ALPHAREF                                 39
#define D3DRS_ALPHAREFENABLE                           36
#define D3DRS_ALPHATESTENABLE                          15
#define D3DRS_AMBIENT                                  141
#define D3DRS_AMBIENTMATERIALSOURCE                    148
#define D3DRS_BLENDOP                                  169
#define D3DRS_BLENDOPALPHA                             170
#define D3DRS_CCW_STENCILFAIL                          64
#define D3DRS_CCW_STENCILFUNC                          63
#define D3DRS_CCW_STENCILPASS                          66
#define D3DRS_CCW_STENCILZFAIL                         65
#define D3DRS_CLIPPING                                 136
#define D3DRS_COLORVERTEX                              141
#define D3DRS_COLORWRITEENABLE                         168
#define D3DRS_COLORWRITEENABLE1                        169
#define D3DRS_COLORWRITEENABLE2                        170
#define D3DRS_COLORWRITEENABLE3                        171
#define D3DRS_CULLMODE                                 22
#define D3DRS_DEPTHBIAS                                23
#define D3DRS_DEPTHFUNC                                23
#define D3DRS_DESTBLEND                                20
#define D3DRS_DESTBLENDALPHA                           144
#define D3DRS_DIFFUSEMATERIALSOURCE                    145
#define D3DRS_DITHERENABLE                             38
#define D3DRS_EMISSIVEMATERIALSOURCE                   149
#define D3DRS_FILLMODE                                 8
#define D3DRS_FILLMODED                                35
#define D3DRS_FOGCOLOR                                 33
#define D3DRS_FOGENABLE                                28
#define D3DRS_FOGEND                                   32
#define D3DRS_FOGSTART                                 31
#define D3DRS_FOGTABLEMODE                             34
#define D3DRS_FOGVERTEXMODE                            138
#define D3DRS_LASTPIXEL                                16
#define D3DRS_LIGHTING                                 30
#define D3DRS_LOCALVIEWER                              137
#define D3DRS_MULTISAMPLEANTIALIAS                     172
#define D3DRS_NORMALIZENORMALS                         177
#define D3DRS_SCISSORTESTENABLE                        40
#define D3DRS_SEPARATEALPHABLENDENABLE                 173
#define D3DRS_SHADEMODE                                9
#define D3DRS_SLOPESCALEDEPTHBIAS                      175
#define D3DRS_SPECULARENABLE                           29
#define D3DRS_SPECULARMATERIALSOURCE                   146
#define D3DRS_SRCBLEND                                 19
#define D3DRS_SRCBLENDALPHA                            143
#define D3DRS_STENCILENABLE                            52
#define D3DRS_STENCILFAIL                              56
#define D3DRS_STENCILFUNC                              53
#define D3DRS_STENCILMASK                              55
#define D3DRS_STENCILPASS                              58
#define D3DRS_STENCILREF                               54
#define D3DRS_STENCILWRITEMASK                         59
#define D3DRS_STENCILZFAIL                             57
#define D3DRS_TEXTUREFACTOR                            41
#define D3DRS_ZENABLE                                  7
#define D3DRS_ZWRITEENABLE                             14
#define D3DSAMP_ADDRESSU                               1
#define D3DSAMP_ADDRESSV                               2
#define D3DSAMP_ADDRESSW                               3
#define D3DSAMP_BORDERCOLOR                            4
#define D3DSAMP_MAGFILTER                              5
#define D3DSAMP_MAXANISOTROPY                          10
#define D3DSAMP_MINFILTER                              6
#define D3DSAMP_MIPFILTER                              7
#define D3DSAMP_MIPMAPLODBIAS                          8
#define D3DSBT_ALL                                     0
#define D3DSBT_PIXELSHADER                             1
#define D3DSBT_VERTEXSHADER                            2
#define D3DSGR_NO_CALIBRATION                          0
#define D3DSHADE_FLAT                                  4
#define D3DSHADE_GOURAUD                               2
#define D3DSHADE_PHONG                                 3
#define D3DSTENCILCAPS_DECR                            1
#define D3DSTENCILCAPS_DECRSAT                         2
#define D3DSTENCILCAPS_INCR                            4
#define D3DSTENCILCAPS_INCRSAT                         8
#define D3DSTENCILOP_DECR                              6
#define D3DSTENCILOP_DECRSAT                           7
#define D3DSTENCILOP_INCR                              4
#define D3DSTENCILOP_INCRSAT                           5
#define D3DSTENCILOP_KEEP                              1
#define D3DSTENCILOP_REPLACE                           3
#define D3DSTENCILOP_ZERO                              2
#define D3DTADDRESS_BORDER                             4
#define D3DTADDRESS_CLAMP                              3
#define D3DTADDRESS_MIRROR                             2
#define D3DTADDRESS_WRAP                               1
#define D3DTA_CURRENT                                  4
#define D3DTA_DIFFUSE                                  1
#define D3DTA_SELECTARG1                               17
#define D3DTA_SELECTARG2                               18
#define D3DTA_TEXTURE                                  2
#define D3DTA_TFACTOR                                  3
#define D3DTEXF_ANISOTROPIC                            3
#define D3DTEXF_GAUSSIANQUAD                           4
#define D3DTEXF_LINEAR                                 2
#define D3DTEXF_NONE                                   0
#define D3DTEXF_POINT                                  1
#define D3DTEXF_PYRAMIDALQUAD                          5
#define D3DTEXTUREFILTERTYPE                           1
#define D3DTOP                                         1
#define D3DTOP_BLENDDIFFUSEALPHA                       8
#define D3DTOP_BLENDTEXTUREALPHA                       9
#define D3DTOP_DISABLE                                 1
#define D3DTOP_MODULATE                                3
#define D3DTOP_MODULATE2X                              4
#define D3DTOP_MODULATE4X                              5
#define D3DTOP_SELECTARG1                              6
#define D3DTOP_SELECTARG2                              7
#define D3DTSS_COLOR0                                  16
#define D3DTSS_COLOR1                                  17
#define D3DTSS_PROJECTION                              1
#define D3DTSS_TCI_CAMERASPACENORMAL                   14
#define D3DTSS_TCI_CAMERASPACEPOSITION                 13
#define D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR         15
#define D3DTSS_TCI_PASSTHRU                            18
#define D3DTSS_TEXCOORDINDEX                           12
#define D3DTSS_TEXTURE0                                2
#define D3DTSS_TEXTURE1                                3
#define D3DTSS_TEXTURE2                                4
#define D3DTSS_TEXTURE3                                5
#define D3DTSS_TEXTURE4                                6
#define D3DTSS_TEXTURE5                                7
#define D3DTSS_TEXTURE6                                8
#define D3DTSS_TEXTURE7                                9
#define D3DTSS_VIEW                                    0
#define D3DUSAGE_DEPTHSTENCIL                          1
#define D3DUSAGE_DYNAMIC                               2
#define D3DUSAGE_IMMUTABLE                             4
#define D3DUSAGE_QUERY_VERTEXTEXTURE                   8
#define D3DUSAGE_RENDERTARGET                          16
#define D3DUSAGE_SOFTWAREPROCESSING                    32
#define D3DUSAGE_WRITEONLY                             64
#define D3DZB_FALSE                                    0
#define D3DZB_TRUE                                     1
#define D3D_BIND_INDEX_BUFFER                          2
#define D3D_BIND_VERTEX_BUFFER                         1
#define D3D_CLEAR_DEPTH                                0
#define D3D_CLEAR_STENCIL                              4
#define D3D_COLORM_WRITEENABLE_ALPHA                   8
#define D3D_COLORM_WRITEENABLE_BLUE                    4
#define D3D_COLORM_WRITEENABLE_GREEN                   2
#define D3D_COLORM_WRITEENABLE_RED                     1
#define D3D_COMMONSHADER_SAMPLER_SLOT_COUNT            16
#define D3D_CPU_ACCESS_WRITE                           2
#define D3D_DEBUG_INFO                                 1
#define D3D_DEPTH_WRITE_MASK_ALL                       4294967295
#define D3D_DEPTH_WRITE_MASK_ZERO                      0
#define D3D_INDEXBUFFER_DESC                           1
#define D3D_LOCK_DISCARD                               2
#define D3D_LOCK_NOOVERWRITE                           1
#define D3D_LOCK_NOSYSLOCK                             4
#define D3D_LOCK_READONLY                              8
#define D3D_MAPPED_SUBRESOURCE                         1
#define D3D_MAP_READ                                   1
#define D3D_MAP_WRITE_DISCARD                          2
#define D3D_MAP_WRITE_NO_OVERWRITE                     4
#define D3D_OK                                         0
#define D3D_QUERY_OCCLUSION                            1
#define D3D_RECT                                       1
#define D3D_SDK_VERSION                                32
#define D3D_SURFACE_DESC                               1
#define D3D_USAGE                                      1
#define D3D_USAGE_DEFAULT                              0
#define D3D_USAGE_DYNAMIC                              1
#define D3D_USAGE_IMMUTABLE                            2
#define D3D_VERTEXBUFFER_DESC                          1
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
#define D3D11                                          16554
#define D3D11CreateDevice                              16555
#define D3D11CreateDeviceAndSwapChain                  16556
#define D3D11_BIND_CONSTANT_BUFFER                     16557
#define D3D11_BIND_DEPTH_STENCIL                       16558
#define D3D11_BIND_INDEX_BUFFER                        16559
#define D3D11_BIND_RENDER_TARGET                       16560
#define D3D11_BIND_STREAM_OUTPUT                       16561
#define D3D11_BIND_UNORDERED_ACCESS                    16562
#define D3D11_BIND_VERTEX_BUFFER                       16563
#define D3D11_BLEND_BLEND_FACTOR                       16564
#define D3D11_BLEND_DEST_ALPHA                         16565
#define D3D11_BLEND_DEST_COLOR                         16566
#define D3D11_BLEND_INV_BLEND_FACTOR                   16567
#define D3D11_BLEND_INV_DEST_ALPHA                     16568
#define D3D11_BLEND_INV_DEST_COLOR                     16569
#define D3D11_BLEND_INV_SRC1_ALPHA                     16570
#define D3D11_BLEND_INV_SRC1_COLOR                     16571
#define D3D11_BLEND_INV_SRC_ALPHA                      16572
#define D3D11_BLEND_INV_SRC_COLOR                      16573
#define D3D11_BLEND_ONE                                16574
#define D3D11_BLEND_OP_ADD                             16575
#define D3D11_BLEND_OP_MAX                             16576
#define D3D11_BLEND_OP_MIN                             16577
#define D3D11_BLEND_OP_REV_SUBTRACT                    16578
#define D3D11_BLEND_OP_SUBTRACT                        16579
#define D3D11_BLEND_SRC1_ALPHA                         16580
#define D3D11_BLEND_SRC1_COLOR                         16581
#define D3D11_BLEND_SRC_ALPHA                          16582
#define D3D11_BLEND_SRC_ALPHA_SAT                      16583
#define D3D11_BLEND_SRC_COLOR                          16584
#define D3D11_BLEND_ZERO                               16585
#define D3D11_CLEAR_DEPTH                              16586
#define D3D11_CLEAR_STENCIL                            16587
#define D3D11_COLOR_WRITE_ENABLE_ALL                   16588
#define D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT          16589
#define D3D11_COMPARISON_ALWAYS                        16590
#define D3D11_COMPARISON_EQUAL                         16591
#define D3D11_COMPARISON_GREATER                       16592
#define D3D11_COMPARISON_GREATER_EQUAL                 16593
#define D3D11_COMPARISON_LESS                          16594
#define D3D11_COMPARISON_LESS_EQUAL                    16595
#define D3D11_COMPARISON_NEVER                         16596
#define D3D11_COMPARISON_NOT_EQUAL                     16597
#define D3D11_CPU_ACCESS_READ                          16598
#define D3D11_CPU_ACCESS_WRITE                         16599
#define D3D11_CREATE_DEVICE_BGRA_SUPPORT               16600
#define D3D11_CREATE_DEVICE_DEBUG                      16601
#define D3D11_CULL_BACK                                16602
#define D3D11_CULL_FRONT                               16603
#define D3D11_CULL_NONE                                16604
#define D3D11_DEPTH_WRITE_MASK_ALL                     16605
#define D3D11_DEPTH_WRITE_MASK_ZERO                    16606
#define D3D11_DRIVER_TYPE_HARDWARE                     16607
#define D3D11_DRIVER_TYPE_REFERENCE                    16608
#define D3D11_DSV_DIMENSION_TEXTURE1D                  16609
#define D3D11_DSV_DIMENSION_TEXTURE1DARRAY             16610
#define D3D11_DSV_DIMENSION_TEXTURE2D                  16611
#define D3D11_DSV_DIMENSION_TEXTURE2DARRAY             16612
#define D3D11_DSV_DIMENSION_TEXTURE2DMS                16613
#define D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY           16614
#define D3D11_DSV_DIMENSION_UNKNOWN                    16615
#define D3D11_FILL_SOLID                               16616
#define D3D11_FILL_WIREFRAME                           16617
#define D3D11_FILTER_ANISOTROPIC                       16618
#define D3D11_FILTER_COMPARISON_ANISOTROPIC            16619
#define D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT 16620
#define D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT          16621
#define D3D11_FILTER_MIN_MAG_MIP_LINEAR                16622
#define D3D11_FILTER_MIN_MAG_MIP_POINT                 16623
#define D3D11_INPUT_PER_VERTEX_DATA                    16624
#define D3D11_MAP_READ                                 16625
#define D3D11_MAP_READ_WRITE                           16626
#define D3D11_MAP_WRITE                                16627
#define D3D11_MAP_WRITE_DISCARD                        16628
#define D3D11_MAP_WRITE_NO_OVERWRITE                   16629
#define D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST 16630
#define D3D11_PRIMITIVE_TOPOLOGY_LINELIST              16631
#define D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP             16632
#define D3D11_PRIMITIVE_TOPOLOGY_POINTLIST             16633
#define D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP         16634
#define D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED             16635
#define D3D11_QUERY_EVENT                              16636
#define D3D11_QUERY_OCCLUSION                          16637
#define D3D11_QUERY_OCCLUSION_PREDICATE                16638
#define D3D11_QUERY_PIPELINE_STATISTICS                16639
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE              16640
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM0      16641
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM1      16642
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM2      16643
#define D3D11_QUERY_SO_OVERFLOW_PREDICATE_STREAM3      16644
#define D3D11_QUERY_SO_STATISTICS                      16645
#define D3D11_QUERY_SO_STATISTICS_STREAM0              16646
#define D3D11_QUERY_SO_STATISTICS_STREAM1              16647
#define D3D11_QUERY_SO_STATISTICS_STREAM2              16648
#define D3D11_QUERY_SO_STATISTICS_STREAM3              16649
#define D3D11_QUERY_TIMESTAMP                          16650
#define D3D11_QUERY_TIMESTAMP_DISJOINT                 16651
#define D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION           16652
#define D3D11_RESOURCE_DIMENSION_BUFFER                16653
#define D3D11_RESOURCE_DIMENSION_TEXTURE1D             16654
#define D3D11_RESOURCE_DIMENSION_TEXTURE2D             16655
#define D3D11_RESOURCE_DIMENSION_TEXTURE3D             16656
#define D3D11_RESOURCE_DIMENSION_UNKNOWN               16657
#define D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS     16658
#define D3D11_RESOURCE_MISC_BUFFER_STRUCTURED          16659
#define D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS          16660
#define D3D11_RESOURCE_MISC_GDI_COMPATIBLE             16661
#define D3D11_RESOURCE_MISC_GENERATE_MIPS              16662
#define D3D11_RESOURCE_MISC_RESOURCE_CLAMP             16663
#define D3D11_RESOURCE_MISC_SHARED                     16664
#define D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX          16665
#define D3D11_RESOURCE_MISC_TEXTURECUBE                16666
#define D3D11_RTV_DIMENSION_BUFFER                     16667
#define D3D11_RTV_DIMENSION_TEXTURE1D                  16668
#define D3D11_RTV_DIMENSION_TEXTURE1DARRAY             16669
#define D3D11_RTV_DIMENSION_TEXTURE2D                  16670
#define D3D11_RTV_DIMENSION_TEXTURE2DARRAY             16671
#define D3D11_RTV_DIMENSION_TEXTURE2DMS                16672
#define D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY           16673
#define D3D11_RTV_DIMENSION_TEXTURE3D                  16674
#define D3D11_RTV_DIMENSION_UNKNOWN                    16675
#define D3D11_SDK_VERSION                              16676
#define D3D11_SIT_UAV_RWTYPED                          16677
#define D3D11_SRV_DIMENSION_BUFFER                     16678
#define D3D11_SRV_DIMENSION_BUFFEREX                   16679
#define D3D11_SRV_DIMENSION_TEXTURE1D                  16680
#define D3D11_SRV_DIMENSION_TEXTURE1DARRAY             16681
#define D3D11_SRV_DIMENSION_TEXTURE2D                  16682
#define D3D11_SRV_DIMENSION_TEXTURE2DARRAY             16683
#define D3D11_SRV_DIMENSION_TEXTURE2DMS                16684
#define D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY           16685
#define D3D11_SRV_DIMENSION_TEXTURE3D                  16686
#define D3D11_SRV_DIMENSION_TEXTURECUBE                16687
#define D3D11_SRV_DIMENSION_TEXTURECUBEARRAY           16688
#define D3D11_SRV_DIMENSION_UNKNOWN                    16689
#define D3D11_STANDARD_MULTISAMPLE_PATTERN             16690
#define D3D11_STENCIL_OP_DECR                          16691
#define D3D11_STENCIL_OP_DECR_SAT                      16692
#define D3D11_STENCIL_OP_INCR                          16693
#define D3D11_STENCIL_OP_INCR_SAT                      16694
#define D3D11_STENCIL_OP_INVERT                        16695
#define D3D11_STENCIL_OP_KEEP                          16696
#define D3D11_STENCIL_OP_REPLACE                       16697
#define D3D11_STENCIL_OP_ZERO                          16698
#define D3D11_TEXTURE_ADDRESS_BORDER                   16699
#define D3D11_TEXTURE_ADDRESS_CLAMP                    16700
#define D3D11_TEXTURE_ADDRESS_MIRROR                   16701
#define D3D11_TEXTURE_ADDRESS_MIRROR_ONCE              16702
#define D3D11_TEXTURE_ADDRESS_WRAP                     16703
#define D3D11_UAV_DIMENSION_BUFFER                     16704
#define D3D11_UAV_DIMENSION_TEXTURE1D                  16705
#define D3D11_UAV_DIMENSION_TEXTURE1DARRAY             16706
#define D3D11_UAV_DIMENSION_TEXTURE2D                  16707
#define D3D11_UAV_DIMENSION_TEXTURE2DARRAY             16708
#define D3D11_UAV_DIMENSION_TEXTURE3D                  16709
#define D3D11_UAV_DIMENSION_UNKNOWN                    16710
#define D3D11_USAGE_DEFAULT                            16711
#define D3D11_USAGE_DYNAMIC                            16712
#define D3D11_USAGE_IMMUTABLE                          16713
#define D3D11_USAGE_STAGING                            16714
#define D3DBACKBUFFER_TYPE_MONO                        16715
#define D3DBLENDOP_FORCE_DWORD                         16716
#define D3DBLENDOP_REVSUBTRACT                         16717
#define D3DBLENDOP_SUBTRACT                            16718
#define D3DBLEND_BLENDFACTOR                           16719
#define D3DBLEND_BOTHINVSRCALPHA                       16720
#define D3DBLEND_BOTHSRCALPHA                          16721
#define D3DBLEND_FORCE_DWORD                           16722
#define D3DBLEND_INVBLENDFACTOR                        16723
#define D3DBLEND_INVSRCCOLOR2                          16724
#define D3DBLEND_SRCCOLOR2                             16725
#define D3DCMP_FORCE_DWORD                             16726
#define D3DCOLORWRITEENABLE_ALPHA                      16727
#define D3DCOLORWRITEENABLE_BLUE                       16728
#define D3DCOLORWRITEENABLE_GREEN                      16729
#define D3DCOLORWRITEENABLE_RED                        16730
#define D3DCOLOR_AYUV                                  16731
#define D3DCOLOR_COLORVALUE                            16732
#define D3DCOLOR_DEFINED                               16733
#define D3DCOLOR_XYUV                                  16734
#define D3DCREATE_HARDWARE_VERTEXPROCESSING            16735
#define D3DCREATE_MIXED_VERTEXPROCESSING               16736
#define D3DCREATE_MULTITHREADED                        16737
#define D3DCREATE_PUREDEVICE                           16738
#define D3DCREATE_SOFTWARE_VERTEXPROCESSING            16739
#define D3DCULL_FORCE_DWORD                            16740
#define D3DCompile                                     16741
#define D3DCompiler                                    16742
#define D3DDECLMETHOD                                  16743
#define D3DDECLMETHOD_CROSSUV                          16744
#define D3DDECLMETHOD_DEFAULT                          16745
#define D3DDECLMETHOD_LOOKUP                           16746
#define D3DDECLMETHOD_LOOKUPPRESAMPLED                 16747
#define D3DDECLMETHOD_PARTIALU                         16748
#define D3DDECLMETHOD_PARTIALV                         16749
#define D3DDECLMETHOD_UV                               16750
#define D3DDECLTYPED3DCOLOR                            16751
#define D3DDECLTYPE_FLOAT16_2                          16752
#define D3DDECLTYPE_FLOAT16_4                          16753
#define D3DDECLTYPE_UNUSED                             16754
#define D3DDECLUSAGE_BINORMAL                          16755
#define D3DDECLUSAGE_BLENDINDICES                      16756
#define D3DDECLUSAGE_BLENDWEIGHT                       16757
#define D3DDECLUSAGE_COLOR                             16758
#define D3DDECLUSAGE_DEPTH                             16759
#define D3DDECLUSAGE_FOG                               16760
#define D3DDECLUSAGE_NORMAL                            16761
#define D3DDECLUSAGE_POSITION                          16762
#define D3DDECLUSAGE_POSITIONT                         16763
#define D3DDECLUSAGE_PSIZE                             16764
#define D3DDECLUSAGE_SAMPLE                            16765
#define D3DDECLUSAGE_TANGENT                           16766
#define D3DDECLUSAGE_TESSFACTOR                        16767
#define D3DDECLUSAGE_TEXCOORD                          16768
#define D3DDECL_END                                    16769
#define D3DDisassemble                                 16770
#define D3DFILL_FORCE_DWORD                            16771
#define D3DFILL_POINT                                  16772
#define D3DFMT_A2W10V10U10                             16773
#define D3DFMT_A4L4                                    16774
#define D3DFMT_A8B8G8R8                                16775
#define D3DFMT_A8L8                                    16776
#define D3DFMT_A8P8                                    16777
#define D3DFMT_A8R3G3B2                                16778
#define D3DFMT_AT1N                                    16779
#define D3DFMT_AT2N                                    16780
#define D3DFMT_ATI1                                    16781
#define D3DFMT_ATI2                                    16782
#define D3DFMT_BC4S                                    16783
#define D3DFMT_BC4U                                    16784
#define D3DFMT_BC5S                                    16785
#define D3DFMT_BC5U                                    16786
#define D3DFMT_CxV8U8                                  16787
#define D3DFMT_D24FS8                                  16788
#define D3DFMT_D32F_LOCKABLE                           16789
#define D3DFMT_DX10                                    16790
#define D3DFMT_DXT2                                    16791
#define D3DFMT_DXT4                                    16792
#define D3DFMT_FORCE_DWORD                             16793
#define D3DFMT_G8R8_G8B8                               16794
#define D3DFMT_GLI1                                    16795
#define D3DFMT_INDEX16                                 16796
#define D3DFMT_INDEX32                                 16797
#define D3DFMT_L16                                     16798
#define D3DFMT_L6V5U5                                  16799
#define D3DFMT_L8                                      16800
#define D3DFMT_MULTI2_ARGB8                            16801
#define D3DFMT_P8                                      16802
#define D3DFMT_Q16W16V16U16                            16803
#define D3DFMT_Q8W8V8U8                                16804
#define D3DFMT_R3G3B2                                  16805
#define D3DFMT_R8G8_B8G8                               16806
#define D3DFMT_S1D15                                   16807
#define D3DFMT_S8D24                                   16808
#define D3DFMT_UYVY                                    16809
#define D3DFMT_V16U16                                  16810
#define D3DFMT_V8U8                                    16811
#define D3DFMT_VERTEXDATA                              16812
#define D3DFMT_W11V11U10                               16813
#define D3DFMT_X4S4D24                                 16814
#define D3DFMT_X8D24                                   16815
#define D3DFMT_X8L8V8U8                                16816
#define D3DFMT_YUY2                                    16817
#define D3DFOG_LINEAR                                  16818
#define D3DFOG_NONE                                    16819
#define D3DFVF_LASTBETA_D3DCOLOR                       16820
#define D3DFVF_LASTBETA_UBYTE4                         16821
#define D3DFVF_NORMAL                                  16822
#define D3DFVF_RESERVED0                               16823
#define D3DFVF_RESERVED2                               16824
#define D3DFVF_TEX3                                    16825
#define D3DFVF_TEX5                                    16826
#define D3DFVF_TEX6                                    16827
#define D3DFVF_TEX7                                    16828
#define D3DFVF_TEX8                                    16829
#define D3DFVF_TEXCOORDSIZE1                           16830
#define D3DFVF_TEXCOORDSIZE2                           16831
#define D3DFVF_TEXCOORDSIZE4                           16832
#define D3DFVF_TEXTUREFORMAT1                          16833
#define D3DFVF_TEXTUREFORMAT2                          16834
#define D3DFVF_TEXTUREFORMAT3                          16835
#define D3DFVF_TEXTUREFORMAT4                          16836
#define D3DFVF_XYZB1                                   16837
#define D3DFVF_XYZB2                                   16838
#define D3DFVF_XYZB3                                   16839
#define D3DFVF_XYZB4                                   16840
#define D3DFVF_XYZB5                                   16841
#define D3DFVF_XYZW                                    16842
#define D3DFormat                                      16843
#define D3DGetInputSignatureBlob                       16844
#define D3DHLSL                                        16845
#define D3DLIGHTTYPE                                   16846
#define D3DLIGHT_FORCE_DWORD                           16847
#define D3DLIGHT_SPOT                                  16848
#define D3DLOCK_DISCARD                                16849
#define D3DLOCK_NOOVERWRITE                            16850
#define D3DLOCK_NOSYSLOCK                              16851
#define D3DLOCK_READONLY                               16852
#define D3DMATRIX                                      16853
#define D3DMAXDECLMETHOD                               16854
#define D3DMAXDECLTYPE                                 16855
#define D3DPRIORITY                                    16856
#define D3DPT_TOPOLOGY_LINELIST                        16857
#define D3DPT_TOPOLOGY_POINTLIST                       16858
#define D3DPT_TOPOLOGY_TRIANGLELIST                    16859
#define D3DPT_TOPOLOGY_UNDEFINED                       16860
#define D3DQUERYTYPE_EVENT                             16861
#define D3DRECT_DEFINED                                16862
#define D3DRESOURCETYPE                                16863
#define D3DRS_ADAPTIVETESS_W                           16864
#define D3DRS_ADAPTIVETESS_X                           16865
#define D3DRS_ADAPTIVETESS_Y                           16866
#define D3DRS_ADAPTIVETESS_Z                           16867
#define D3DRS_ALPHAFUNC                                16868
#define D3DRS_ANTIALIASEDLINEENABLE                    16869
#define D3DRS_BLENDFACTOR                              16870
#define D3DRS_CLIPPLANEENABLE                          16871
#define D3DRS_DEBUGMONITORTOKEN                        16872
#define D3DRS_ENABLEADAPTIVETESSELLATION               16873
#define D3DRS_FOGDENSITY                               16874
#define D3DRS_FORCE_DWORD                              16875
#define D3DRS_INDEXEDVERTEXBLENDENABLE                 16876
#define D3DRS_MAXTESSELLATIONLEVEL                     16877
#define D3DRS_MINTESSELLATIONLEVEL                     16878
#define D3DRS_MULTISAMPLEMASK                          16879
#define D3DRS_NORMALDEGREE                             16880
#define D3DRS_PATCHEDGESTYLE                           16881
#define D3DRS_POINTSCALEENABLE                         16882
#define D3DRS_POINTSCALE_A                             16883
#define D3DRS_POINTSCALE_B                             16884
#define D3DRS_POINTSCALE_C                             16885
#define D3DRS_POINTSIZE                                16886
#define D3DRS_POINTSIZE_MAX                            16887
#define D3DRS_POINTSIZE_MIN                            16888
#define D3DRS_POINTSPRITEENABLE                        16889
#define D3DRS_POSITIONDEGREE                           16890
#define D3DRS_RANGEFOGENABLE                           16891
#define D3DRS_SRGBWRITEENABLE                          16892
#define D3DRS_TWEENFACTOR                              16893
#define D3DRS_TWOSIDEDSTENCILMODE                      16894
#define D3DRS_VERTEXBLEND                              16895
#define D3DRS_WRAP0                                    16896
#define D3DRS_WRAP1                                    16897
#define D3DRS_WRAP10                                   16898
#define D3DRS_WRAP11                                   16899
#define D3DRS_WRAP12                                   16900
#define D3DRS_WRAP13                                   16901
#define D3DRS_WRAP14                                   16902
#define D3DRS_WRAP15                                   16903
#define D3DRS_WRAP2                                    16904
#define D3DRS_WRAP3                                    16905
#define D3DRS_WRAP4                                    16906
#define D3DRS_WRAP5                                    16907
#define D3DRS_WRAP6                                    16908
#define D3DRS_WRAP7                                    16909
#define D3DRS_WRAP8                                    16910
#define D3DRS_WRAP9                                    16911
#define D3DRS_ZFUNC                                    16912
#define D3DRTYPE_CUBETEXTURE                           16913
#define D3DRTYPE_SURFACE                               16914
#define D3DRTYPE_TEXTURE                               16915
#define D3DReflect                                     16916
#define D3DReflectShader                               16917
#define D3DSAMP_DMAPOFFSET                             16918
#define D3DSAMP_ELEMENTINDEX                           16919
#define D3DSAMP_FORCE_DWORD                            16920
#define D3DSAMP_MAXMIPLEVEL                            16921
#define D3DSAMP_SRGBTEXTURE                            16922
#define D3DSHADEMODE                                   16923
#define D3DSHADER_DEBUG                                16924
#define D3DSHADER_PREPROCESSOR                         16925
#define D3DSHADE_FORCE_DWORD                           16926
#define D3DSTENCILOP_FORCE_DWORD                       16927
#define D3DSTENCILOP_INVERT                            16928
#define D3DSWAPEFFECT                                  16929
#define D3DSWAPEFFECT_COPY                             16930
#define D3DSWAPEFFECT_DISCARD                          16931
#define D3DSWAPEFFECT_FLIP                             16932
#define D3DSWAPEFFECT_FLIPEX                           16933
#define D3DSWAPEFFECT_FORCE_DWORD                      16934
#define D3DSWAPEFFECT_OVERLAY                          16935
#define D3DTADDRESS_FORCE_DWORD                        16936
#define D3DTADDRESS_MIRRORONCE                         16937
#define D3DTA_ALPHAREPLICATE                           16938
#define D3DTA_BORDER                                   16939
#define D3DTA_CLAMP                                    16940
#define D3DTA_COMPLEMENT                               16941
#define D3DTA_CONSTANT                                 16942
#define D3DTA_MIRROR                                   16943
#define D3DTA_SELECTMASK                               16944
#define D3DTA_SPECULAR                                 16945
#define D3DTA_TEMP                                     16946
#define D3DTA_WRAP                                     16947
#define D3DTEXF_FLATCUBIC                              16948
#define D3DTEXF_FORCE_DWORD                            16949
#define D3DTEXF_GAUSSIANCUBIC                          16950
#define D3DTEXTUREADDRESSMODE                          16951
#define D3DTEXTUREFILTER                               16952
#define D3DTEXTUREOP                                   16953
#define D3DTEXTURESTAGESTATETYPE                       16954
#define D3DTEXTURETRANSFORMFLAGS                       16955
#define D3DTOP_                                        16956
#define D3DTOP_ADD                                     16957
#define D3DTOP_ADDSIGNED                               16958
#define D3DTOP_ADDSIGNED2X                             16959
#define D3DTOP_ADDSMOOTH                               16960
#define D3DTOP_BLENDCURRENTALPHA                       16961
#define D3DTOP_BLENDFACTORALPHA                        16962
#define D3DTOP_BLENDTEXTUREALPHAPM                     16963
#define D3DTOP_BUMPENVMAP                              16964
#define D3DTOP_BUMPENVMAPLUMINANCE                     16965
#define D3DTOP_DOTPRODUCT3                             16966
#define D3DTOP_FORCE_DWORD                             16967
#define D3DTOP_LERP                                    16968
#define D3DTOP_MODULATEALPHA_ADDCOLOR                  16969
#define D3DTOP_MODULATECOLOR_ADDALPHA                  16970
#define D3DTOP_MODULATEINVALPHA_ADDCOLOR               16971
#define D3DTOP_MODULATEINVCOLOR_ADDALPHA               16972
#define D3DTOP_MULTIPLYADD                             16973
#define D3DTOP_PREMODULATE                             16974
#define D3DTOP_SUBTRACT                                16975
#define D3DTRANSFORMSTATETYPE                          16976
#define D3DTSS_                                        16977
#define D3DTSS_ALPHAARG0                               16978
#define D3DTSS_ALPHAARG1                               16979
#define D3DTSS_ALPHAARG2                               16980
#define D3DTSS_ALPHAOP                                 16981
#define D3DTSS_BUMPENVLOFFSET                          16982
#define D3DTSS_BUMPENVLSCALE                           16983
#define D3DTSS_BUMPENVMAT00                            16984
#define D3DTSS_BUMPENVMAT01                            16985
#define D3DTSS_BUMPENVMAT10                            16986
#define D3DTSS_BUMPENVMAT11                            16987
#define D3DTSS_COLORARG0                               16988
#define D3DTSS_COLORARG1                               16989
#define D3DTSS_COLORARG2                               16990
#define D3DTSS_COLOROP                                 16991
#define D3DTSS_CONSTANT                                16992
#define D3DTSS_FORCE_DWORD                             16993
#define D3DTSS_RESULTARG                               16994
#define D3DTSS_TCI_SPHEREMAP                           16995
#define D3DTSS_TEXTURETRANSFORMFLAGS                   16996
#define D3DTS_FORCE_DWORD                              16997
#define D3DTS_PROJECTION                               16998
#define D3DTS_TEXTURE0                                 16999
#define D3DTS_TEXTURE1                                 17000
#define D3DTS_TEXTURE2                                 17001
#define D3DTS_TEXTURE3                                 17002
#define D3DTS_TEXTURE4                                 17003
#define D3DTS_TEXTURE5                                 17004
#define D3DTS_TEXTURE6                                 17005
#define D3DTS_TEXTURE7                                 17006
#define D3DTS_VIEW                                     17007
#define D3DTS_WORLD                                    17008
#define D3DTS_WORLD1                                   17009
#define D3DTS_WORLD2                                   17010
#define D3DTS_WORLD3                                   17011
#define D3DTS_WORLDMATRIX                              17012
#define D3DTTFF_COUNT1                                 17013
#define D3DTTFF_COUNT2                                 17014
#define D3DTTFF_COUNT3                                 17015
#define D3DTTFF_COUNT4                                 17016
#define D3DTTFF_DISABLE                                17017
#define D3DTTFF_FORCE_DWORD                            17018
#define D3DTTFF_PROJECTED                              17019
#define D3DUSAGE_AUTOGENMIPMAP                         17020
#define D3DUSAGE_DMAP                                  17021
#define D3DUSAGE_DONOTCLIP                             17022
#define D3DUSAGE_NPATCHES                              17023
#define D3DUSAGE_POINTS                                17024
#define D3DUSAGE_QUERY_FILTER                          17025
#define D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING        17026
#define D3DUSAGE_RTPATCHES                             17027
#define D3DUtils                                       17028
#define D3DUtilsH                                      17029
#define D3DVERTEXTEXTURESAMPLER0                       17030
#define D3DX                                           17031
#define D3DX10Core                                     17032
#define D3DX10CreateDeviceAndSwapChain                 17033
#define D3DX10CreateTextureFromMemory                  17034
#define D3DX10FilterTexture                            17035
#define D3DX10GetFeatureLevel1                         17036
#define D3DX10GetImageInfoFromMemory                   17037
#define D3DX10LoadTextureFromTexture                   17038
#define D3DX10SaveTextureToFile                        17039
#define D3DX10SaveTextureToMemory                      17040
#define D3DX10Tex                                      17041
#define D3DX10_FILTER_POINT                            17042
#define D3DX10_IFF_BMP                                 17043
#define D3DX10_IFF_DDS                                 17044
#define D3DX10_IFF_JPG                                 17045
#define D3DX10_IFF_PNG                                 17046
#define D3DX10_TEXTURE_LOAD_INFO                       17047
#define D3DX11CreateTextureFromMemory                  17048
#define D3DX11FilterTexture                            17049
#define D3DX11GetImageInfoFromMemory                   17050
#define D3DX11LoadTextureFromTexture                   17051
#define D3DX11SaveTextureToFile                        17052
#define D3DX11SaveTextureToMemory                      17053
#define D3DX11_IFF_BMP                                 17054
#define D3DX11_IFF_DDS                                 17055
#define D3DX11_IFF_JPG                                 17056
#define D3DX11_IFF_PNG                                 17057
#define D3DXCompileShader                              17058
#define D3DXComputeNormalMap                           17059
#define D3DXCreateCubeTextureFromFileInMemoryEx        17060
#define D3DXCreateTexture                              17061
#define D3DXCreateTextureFromFileInMemoryEx            17062
#define D3DXCreateVolumeTexture                        17063
#define D3DXDeclaratorFromFVF                          17064
#define D3DXDisassembleShader                          17065
#define D3DXFindShaderComment                          17066
#define D3DXFloat16To32Array                           17067
#define D3DXFloat32To16Array                           17068
#define D3DXGetDeclLength                              17069
#define D3DXGetDeclVertexSize                          17070
#define D3DXGetDriverLevel                             17071
#define D3DXGetFVFVertexSize                           17072
#define D3DXGetImageInfoFromFileInMemory               17073
#define D3DXGetPixelShaderProfile                      17074
#define D3DXGetVertexShaderProfile                     17075
#define D3DXIFF_DDS                                    17076
#define D3DXIFF_JPG                                    17077
#define D3DXIFF_PNG                                    17078
#define D3DXIFF_TGA                                    17079
#define D3DXLoadSurfaceFromSurface                     17080
#define D3DXMatrixIdentity                             17081
#define D3DXMatrixInverse                              17082
#define D3DXMatrixMultiply                             17083
#define D3DXMatrixOrthoOffCenterLH                     17084
#define D3DXMatrixScaling                              17085
#define D3DXMatrixTranslation                          17086
#define D3DXMatrixTranspose                            17087
#define D3DXPC_MATRIX_COLUMNS                          17088
#define D3DXPC_MATRIX_ROWS                             17089
#define D3DXPC_OBJECT                                  17090
#define D3DXPC_SCALAR                                  17091
#define D3DXPC_STRUCT                                  17092
#define D3DXPC_VECTOR                                  17093
#define D3DXPT_SAMPLER                                 17094
#define D3DXPT_SAMPLER1D                               17095
#define D3DXPT_SAMPLER2D                               17096
#define D3DXPT_SAMPLER3D                               17097
#define D3DXPT_SAMPLERCUBE                             17098
#define D3DXPlaneDotCoord                              17099
#define D3DXPlaneDotNormal                             17100
#define D3DXPlaneNormalize                             17101
#define D3DXPlaneTransform                             17102
#define D3DXRS_BOOL                                    17103
#define D3DXRS_INT4                                    17104
#define D3DXSHADER_CONSTANTINFO                        17105
#define D3DXSHADER_CONSTANTTABLE                       17106
#define D3DXSHADER_DEBUG                               17107
#define D3DXSHADER_PACKMATRIX_ROWMAJOR                 17108
#define D3DXSHADER_PREFER_FLOW_CONTROL                 17109
#define D3DXSHADER_TYPEINFO                            17110
#define D3DXSHADER_USE_LEGACY_D3DX9_31_DLL             17111
#define D3DXSaveSurfaceToFileInMemory                  17112
#define D3DXSaveTextureToFile                          17113
#define D3DXSaveTextureToFileInMemory                  17114
#define D3DXVec2Dot                                    17115
#define D3DXVec2Length                                 17116
#define D3DXVec3Cross                                  17117
#define D3DXVec3Dot                                    17118
#define D3DXVec3Length                                 17119
#define D3DXVec3Normalize                              17120
#define D3DXVec3Transform                              17121
#define D3DXVec3TransformCoordArray                    17122
#define D3DXVec3TransformNormal                        17123
#define D3DX_CHANNEL_LUMINANCE                         17124
#define D3DX_CHANNEL_RED                               17125
#define D3DX_DEFAULT                                   17126
#define D3DX_FILTER_NONE                               17127
#define D3DX_NORMALMAP_COMPUTE_OCCLUSION               17128
#define D3DX_Wrapper                                   17129
#define D3D_ADAPTER_IDENTIFIER9                        17130
#define D3D_BIND_CONSTANT_BUFFER                       17131
#define D3D_BIND_DEPTH_STENCIL                         17132
#define D3D_BIND_RENDER_TARGET                         17133
#define D3D_BIND_SHADER_RESOURCE                       17134
#define D3D_BIND_STREAM_OUTPUT                         17135
#define D3D_BIND_UNORDERED_ACCESS                      17136
#define D3D_BLEND                                      17137
#define D3D_BLEND_BLEND_FACTOR                         17138
#define D3D_BLEND_DEST_ALPHA                           17139
#define D3D_BLEND_DEST_COLOR                           17140
#define D3D_BLEND_INV_BLEND_FACTOR                     17141
#define D3D_BLEND_INV_DEST_ALPHA                       17142
#define D3D_BLEND_INV_DEST_COLOR                       17143
#define D3D_BLEND_INV_SRC1_ALPHA                       17144
#define D3D_BLEND_INV_SRC1_COLOR                       17145
#define D3D_BLEND_INV_SRC_ALPHA                        17146
#define D3D_BLEND_INV_SRC_COLOR                        17147
#define D3D_BLEND_ONE                                  17148
#define D3D_BLEND_OP                                   17149
#define D3D_BLEND_OP_ADD                               17150
#define D3D_BLEND_OP_MAX                               17151
#define D3D_BLEND_OP_MIN                               17152
#define D3D_BLEND_OP_REV_SUBTRACT                      17153
#define D3D_BLEND_OP_SUBTRACT                          17154
#define D3D_BLEND_SRC1_ALPHA                           17155
#define D3D_BLEND_SRC1_COLOR                           17156
#define D3D_BLEND_SRC_ALPHA                            17157
#define D3D_BLEND_SRC_ALPHA_SAT                        17158
#define D3D_BLEND_SRC_COLOR                            17159
#define D3D_BLEND_ZERO                                 17160
#define D3D_CBUFFER_TYPE_CBUFFER                       17161
#define D3D_CBUFFER_TYPE_CONSTANTBUFFER                17162
#define D3D_CLEAR_FLAG                                 17163
#define D3D_COLOR_WRITE_ENABLE_ALL                     17164
#define D3D_COMPARISON_ALWAYS                          17165
#define D3D_COMPARISON_EQUAL                           17166
#define D3D_COMPARISON_FUNC                            17167
#define D3D_COMPARISON_GREATER                         17168
#define D3D_COMPARISON_GREATER_EQUAL                   17169
#define D3D_COMPARISON_LESS                            17170
#define D3D_COMPARISON_LESS_EQUAL                      17171
#define D3D_COMPARISON_NEVER                           17172
#define D3D_COMPARISON_NOT_EQUAL                       17173
#define D3D_CPU_ACCESS_READ                            17174
#define D3D_CULL_BACK                                  17175
#define D3D_CULL_FRONT                                 17176
#define D3D_CULL_MODE                                  17177
#define D3D_CULL_NONE                                  17178
#define D3D_DEPTH_WRITE_MASK                           17179
#define D3D_DRIVER_TYPE_HARDWARE                       17180
#define D3D_DRIVER_TYPE_NULL                           17181
#define D3D_DRIVER_TYPE_REFERENCE                      17182
#define D3D_DRIVER_TYPE_SOFTWARE                       17183
#define D3D_DRIVER_TYPE_UNKNOWN                        17184
#define D3D_DSV_DIMENSION_TEXTURE1D                    17185
#define D3D_DSV_DIMENSION_TEXTURE1DARRAY               17186
#define D3D_DSV_DIMENSION_TEXTURE2D                    17187
#define D3D_DSV_DIMENSION_TEXTURE2DARRAY               17188
#define D3D_DSV_DIMENSION_TEXTURE2DMS                  17189
#define D3D_DSV_DIMENSION_TEXTURE2DMSARRAY             17190
#define D3D_DSV_DIMENSION_UNKNOWN                      17191
#define D3D_FEATURE                                    17192
#define D3D_FEATURE_LEVEL_10_0                         17193
#define D3D_FEATURE_LEVEL_10_1                         17194
#define D3D_FEATURE_LEVEL_11_0                         17195
#define D3D_FEATURE_LEVEL_11_1                         17196
#define D3D_FEATURE_LEVEL_9_1                          17197
#define D3D_FEATURE_LEVEL_9_2                          17198
#define D3D_FEATURE_LEVEL_9_3                          17199
#define D3D_FEATURE_MIP_VERTEX_LOD                     17200
#define D3D_FILL_MODE                                  17201
#define D3D_FILL_SOLID                                 17202
#define D3D_FILL_WIREFRAME                             17203
#define D3D_FILTER_ANISOTROPIC                         17204
#define D3D_FILTER_COMPARISON_ANISOTROPIC              17205
#define D3D_FILTER_LINEAR                              17206
#define D3D_FILTER_MIN_MAG_MIP_LINEAR                  17207
#define D3D_FILTER_NONE                                17208
#define D3D_FILTER_POINT                               17209
#define D3D_INPUT_ELEMENT_DESC                         17210
#define D3D_INPUT_PER_VERTEX_DATA                      17211
#define D3D_LOCKED_BOX                                 17212
#define D3D_LOCKED_RECT                                17213
#define D3D_MAP                                        17214
#define D3D_MAPPED_TEXTURE3D                           17215
#define D3D_MAP_READ_WRITE                             17216
#define D3D_MAP_WRITE                                  17217
#define D3D_PRIMITIVE_TOPOLOGY_LINELIST                17218
#define D3D_PRIMITIVE_TOPOLOGY_LINESTRIP               17219
#define D3D_PRIMITIVE_TOPOLOGY_POINTLIST               17220
#define D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST            17221
#define D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP           17222
#define D3D_PRIMITIVE_TOPOLOGY_UNDEFINED               17223
#define D3D_QUERY                                      17224
#define D3D_QUERY_EVENT                                17225
#define D3D_QUERY_OCCLUSION_PREDICATE                  17226
#define D3D_QUERY_PIPELINE_STATISTICS                  17227
#define D3D_QUERY_SO_OVERFLOW_PREDICATE                17228
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM0        17229
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM1        17230
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM2        17231
#define D3D_QUERY_SO_OVERFLOW_PREDICATE_STREAM3        17232
#define D3D_QUERY_SO_STATISTICS                        17233
#define D3D_QUERY_SO_STATISTICS_STREAM0                17234
#define D3D_QUERY_SO_STATISTICS_STREAM1                17235
#define D3D_QUERY_SO_STATISTICS_STREAM2                17236
#define D3D_QUERY_SO_STATISTICS_STREAM3                17237
#define D3D_QUERY_TIMESTAMP                            17238
#define D3D_QUERY_TIMESTAMP_DISJOINT                   17239
#define D3D_REQ_TEXTURE2D_U_OR_V_DIMENSION             17240
#define D3D_RESOURCE_DIMENSION_BUFFER                  17241
#define D3D_RESOURCE_DIMENSION_TEXTURE1D               17242
#define D3D_RESOURCE_DIMENSION_TEXTURE2D               17243
#define D3D_RESOURCE_DIMENSION_TEXTURE3D               17244
#define D3D_RESOURCE_DIMENSION_UNKNOWN                 17245
#define D3D_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS       17246
#define D3D_RESOURCE_MISC_BUFFER_STRUCTURED            17247
#define D3D_RESOURCE_MISC_DRAWINDIRECT_ARGS            17248
#define D3D_RESOURCE_MISC_GDI_COMPATIBLE               17249
#define D3D_RESOURCE_MISC_GENERATE_MIPS                17250
#define D3D_RESOURCE_MISC_RESOURCE_CLAMP               17251
#define D3D_RESOURCE_MISC_SHARED                       17252
#define D3D_RESOURCE_MISC_SHARED_KEYEDMUTEX            17253
#define D3D_RESOURCE_MISC_TEXTURECUBE                  17254
#define D3D_RTV_DIMENSION_BUFFER                       17255
#define D3D_RTV_DIMENSION_TEXTURE1D                    17256
#define D3D_RTV_DIMENSION_TEXTURE1DARRAY               17257
#define D3D_RTV_DIMENSION_TEXTURE2D                    17258
#define D3D_RTV_DIMENSION_TEXTURE2DARRAY               17259
#define D3D_RTV_DIMENSION_TEXTURE2DMS                  17260
#define D3D_RTV_DIMENSION_TEXTURE2DMSARRAY             17261
#define D3D_RTV_DIMENSION_TEXTURE3D                    17262
#define D3D_RTV_DIMENSION_UNKNOWN                      17263
#define D3D_SRV_DIMENSION_BUFFER                       17264
#define D3D_SRV_DIMENSION_BUFFEREX                     17265
#define D3D_SRV_DIMENSION_TEXTURE1D                    17266
#define D3D_SRV_DIMENSION_TEXTURE1DARRAY               17267
#define D3D_SRV_DIMENSION_TEXTURE2D                    17268
#define D3D_SRV_DIMENSION_TEXTURE2DARRAY               17269
#define D3D_SRV_DIMENSION_TEXTURE2DMS                  17270
#define D3D_SRV_DIMENSION_TEXTURE2DMSARRAY             17271
#define D3D_SRV_DIMENSION_TEXTURE3D                    17272
#define D3D_SRV_DIMENSION_TEXTURECUBE                  17273
#define D3D_SRV_DIMENSION_TEXTURECUBEARRAY             17274
#define D3D_SRV_DIMENSION_UNKNOWN                      17275
#define D3D_STANDARD_MULTISAMPLE_PATTERN               17276
#define D3D_STENCIL_OP                                 17277
#define D3D_STENCIL_OP_DECR                            17278
#define D3D_STENCIL_OP_DECR_SAT                        17279
#define D3D_STENCIL_OP_INCR                            17280
#define D3D_STENCIL_OP_INCR_SAT                        17281
#define D3D_STENCIL_OP_INVERT                          17282
#define D3D_STENCIL_OP_KEEP                            17283
#define D3D_STENCIL_OP_REPLACE                         17284
#define D3D_STENCIL_OP_ZERO                            17285
#define D3D_TEXTURE_ADDRESS_BORDER                     17286
#define D3D_TEXTURE_ADDRESS_CLAMP                      17287
#define D3D_TEXTURE_ADDRESS_MIRROR                     17288
#define D3D_TEXTURE_ADDRESS_MIRROR_ONCE                17289
#define D3D_TEXTURE_ADDRESS_MODE                       17290
#define D3D_TEXTURE_ADDRESS_WRAP                       17291
#define D3D_UAV_DIMENSION_BUFFER                       17292
#define D3D_UAV_DIMENSION_TEXTURE1D                    17293
#define D3D_UAV_DIMENSION_TEXTURE1DARRAY               17294
#define D3D_UAV_DIMENSION_TEXTURE2D                    17295
#define D3D_UAV_DIMENSION_TEXTURE2DARRAY               17296
#define D3D_UAV_DIMENSION_TEXTURE3D                    17297
#define D3D_UAV_DIMENSION_UNKNOWN                      17298
#define D3D_USAGE_STAGING                              17299
#define D3Dx10core                                     17300
#define D3Dx11core                                     17301
#define D3DxxCreateDeviceAndSwapChain                  17302
#define D3DxxGetInputSignatureBlob                     17303
#define D3Dxx_ASYNC_GETDATA_DONOTFLUSH                 17304
#define D3Dxx_BIND_VERTEX_BUFFER                       17305
#define D3Dxx_BLEND_ONE                                17306
#define D3Dxx_BLEND_OP_ADD                             17307
#define D3Dxx_BLEND_ZERO                               17308
#define D3Dxx_COLOR_WRITE_ENABLE_ALL                   17309
#define D3Dxx_COLOR_WRITE_ENABLE_BLUE                  17310
#define D3Dxx_COLOR_WRITE_ENABLE_GREEN                 17311
#define D3Dxx_COLOR_WRITE_ENABLE_RED                   17312
#define D3Dxx_COMPARISON_ALWAYS                        17313
#define D3Dxx_COMPARISON_LESS                          17314
#define D3Dxx_CREATE_DEVICE_DEBUG                      17315
#define D3Dxx_CULL_BACK                                17316
#define D3Dxx_CULL_FRONT                               17317
#define D3Dxx_CULL_NONE                                17318
#define D3Dxx_FORMAT_SUPPORT_DEPTH_STENCIL             17319
#define D3Dxx_FORMAT_SUPPORT_RENDER_TARGET             17320
#define D3Dxx_FORMAT_SUPPORT_TEXTURE2D                 17321
#define D3Dxx_INPUT_PER_VERTEX_DATA                    17322
#define D3Dxx_MAP_WRITE_DISCARD                        17323
#define D3Dxx_PRIMITIVE_TOPOLOGY_LINELIST              17324
#define D3Dxx_PRIMITIVE_TOPOLOGY_TRIANGLELIST          17325
#define D3Dxx_REQ_TEXTURECUBE_DIMENSION                17326
#define D3Dxx_STENCIL_OP_KEEP                          17327

