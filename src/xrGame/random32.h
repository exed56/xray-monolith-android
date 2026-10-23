#pragma once

// XR_MONOLITH_PORT: реализация перенесена в src/xrCore/Math/Random32.hpp
// (там же версия из openxray). Здесь оставлена обёртка, иначе класс
// CRandom32 определялся дважды.

#include "../xrCore/Math/Random32.hpp"

// Глобальный генератор (определён в random32.cpp). В монолите это
// объявление было здесь же, при переносе класса в xrCore оно потерялось.
extern CRandom32 Random32;
