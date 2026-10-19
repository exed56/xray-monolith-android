#pragma once

// XR_MONOLITH_PORT: заглушка Video for Windows (AVI). На Android нет.
#include <cstdint>

typedef struct
{
    long cType;
    long dwRate;
    long dwScale;
    long dwStart;
    long dwLength;
} AVISTREAMINFO;

typedef struct _AVISTREAM
{
    AVISTREAMINFO hdr;
} AVISTREAM, *PAVISTREAM;
