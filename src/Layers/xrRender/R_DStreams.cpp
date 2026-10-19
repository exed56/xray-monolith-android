#include "../../xrCore/stdafx.h"
#pragma hdrstop
#include "ResourceManager.h"
#include "R_DStreams.h"

namespace xray::render::RENDER_NAMESPACE
{
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

int rsDVB_Size = 4096; //Fixed: (bytes_need<=mSize) && vl_Count
int rsDIB_Size = 512;

void _VertexStream::Create()
{
    ZoneScoped;

    RImplementation.Resources->Evict();

    mSize = rsDVB_Size * 1024;
    pVB.Create(mSize);

    mPosition = 0;
    mDiscardID = 0;

    Msg("* DVB created: %dK", mSize / 1024);
}

void _VertexStream::Destroy()
{
    pVB.Release();
    _clear();
}

void* _VertexStream::Lock(u32 vl_Count, u32 Stride, u32& vOffset)
{
#ifdef DEBUG
    PGO(Msg("PGO:VB_LOCK:%d", vl_Count));
    VERIFY(0 == dbg_lock);
    dbg_lock++;
#endif

    // A zero-length batch is legal: an empty LOD, a freshly (re)built device and
    // several renderers ask for an empty stream. Falling through the normal path
    // is not survivable -- glMapBufferRange() rejects a zero-size range (NULL +
    // GL_INVALID_VALUE) and the accompanying assert raised DEBUG_BREAK, which on
    // Android killed the process the moment a settings change rebuilt the
    // vertex stream. Hand back a valid pointer instead, without flushing the
    // stream or moving the cursor, and map a single byte so the pointer really
    // is mappable. Nothing is written: there are zero vertices.
    if (vl_Count == 0 || Stride == 0)
    {
        vOffset = 0;
        return pVB.Map(mPosition < mSize ? mPosition : 0, 1, false);
    }

    // Ensure there is enough space in the VB for this data
    const u32 bytes_need = vl_Count * Stride;
    R_ASSERT2(bytes_need <= mSize,
        make_string("bytes_need = %d, mSize = %d, vl_Count = %d", bytes_need, mSize, vl_Count));

    // Vertex-local info
    const u32 vl_mSize = mSize / Stride;
    const u32 vl_mPosition = mPosition / Stride + 1;

    // Check if there is need to flush and perform lock
    bool bFlush = false;
    if ((vl_Count + vl_mPosition) >= vl_mSize)
    {
        // FLUSH-LOCK
        mPosition = 0;
        vOffset = 0;
        mDiscardID++;
        bFlush = true;
    }
    else
    {
        // APPEND-LOCK
        mPosition = vl_mPosition * Stride;
        vOffset = vl_mPosition;
    }
    void* pData = pVB.Map(mPosition, bytes_need, bFlush);
    VERIFY(pData);
    return pData;
}

void _VertexStream::Unlock(u32 Count, u32 Stride)
{
#ifdef DEBUG
    PGO(Msg("PGO:VB_UNLOCK:%d", Count));
    VERIFY(1 == dbg_lock);
    dbg_lock--;
#endif
    mPosition += Count * Stride;

    pVB.Unmap();
}

void _VertexStream::reset_begin()
{
    old_pVB = pVB;
    Destroy();
}
void _VertexStream::reset_end()
{
    Create();
    //old_pVB = NULL;
}

//////////////////////////////////////////////////////////////////////////
void _IndexStream::Create()
{
    //dxRenderDeviceRender::Instance().Resources->Evict();
    RImplementation.Resources->Evict();

    mSize = rsDIB_Size * 1024;
    pIB.Create(mSize);

    mPosition = 0;
    mDiscardID = 0;

    Msg("* DIB created: %dK", mSize / 1024);
}

void _IndexStream::Destroy()
{
    pIB.Release();
    _clear();
}

u16* _IndexStream::Lock(u32 Count, u32& vOffset)
{
    PGO(Msg("PGO:IB_LOCK:%d", Count));
    vOffset = 0;

    // Same empty-batch case as _VertexStream::Lock: a zero index count must not
    // reach glMapBufferRange() (which rejects a zero-size range) nor the assert.
    // Nothing is written, so hand back a valid pointer and leave the cursor be.
    if (Count == 0)
        return static_cast<u16*>(pIB.Map((mPosition * 2) < mSize ? mPosition * sizeof(u16) : 0, sizeof(u16), false));

    // Ensure there is enough space in the VB for this data
    R_ASSERT(2 * Count <= mSize);

    // If either user forced us to flush,
    // or there is not enough space for the index data,
    // then flush the buffer contents
    bool bFlush = false;
    if (2 * (Count + mPosition) >= mSize)
    {
        mPosition = 0; // clear position
        bFlush = true; // discard it's contens
        mDiscardID++;
    }
    void* pLockedData = pIB.Map(mPosition * sizeof(u16), Count * sizeof(u16), bFlush);
    VERIFY(pLockedData);

    vOffset = mPosition;

    return static_cast<u16*>(pLockedData);
}

void _IndexStream::Unlock(u32 RealCount)
{
    PGO(Msg("PGO:IB_UNLOCK:%d", RealCount));
    mPosition += RealCount;
    pIB.Unmap();
}

void _IndexStream::reset_begin()
{
    old_pIB = pIB;
    Destroy();
}
void _IndexStream::reset_end()
{
    Create();
    //old_pIB = NULL;
}
} // namespace xray::render::RENDER_NAMESPACE
