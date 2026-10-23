// XR_MONOLITH_PORT: заглушки физики.
//
// Реализация коллайдера треугольников (tri-colliderknoopc/dTriList.cpp)
// требует GMLibrary из ODE — этой библиотеки в порте нет, поэтому весь
// коллайдер исключён из сборки. Но Physical.cpp обращается к символу
// dTriListClass (регистрация класса геометрии в ODE), поэтому здесь
// определяется он.

#include "stdafx.h"

#include "tri-colliderknoopc/dxTriList.h"

int dTriListClass = -1;

// XR_MONOLITH_PORT: регистрация класса геометрии треугольников в ODE
// (в монолите — tri-colliderknoopc/dTriList.cpp, который требует GMLibrary).
dxGeom* dCreateTriList(dSpaceID /*space*/, dTriCallback* /*Callback*/,
                       dTriArrayCallback* /*ArrayCallback*/)
{
    // XR_MONOLITH_PORT: коллайдер треугольников на Android не собирается
    // (нужна GMLibrary из ODE), поэтому геометрия не создаётся.
    return nullptr;
}
