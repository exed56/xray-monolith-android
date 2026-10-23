#pragma once

// XR_MONOLITH_PORT: определение GUID. На Windows тип приходит из windows.h,
// на Android его нет — объявляем здесь, чтобы одинаково работали
// заглушки DirectInput (dinput.h) и DirectPlay (dplay8.h).
struct GUID
{
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};
