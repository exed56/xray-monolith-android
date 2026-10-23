#pragma once

// XR_MONOLITH_PORT: недостающие коды клавиш DirectInput.
//
// Заголовок src/Common/compat/dinput.h (заглушка DirectInput для Android)
// содержит только часть таблицы DIK_*. Коды ниже используются в игровых
// таблицах клавиш (xr_level_controller.cpp, Level_input.cpp), поэтому
// объявлены здесь — значения взяты из DirectInput 8 (dinput.h Windows SDK).
//
// ВНИМАНИЕ: значения в src/Common/compat/dinput.h частично не совпадают с
// оригиналом DirectInput (там вставлен DIK_RCONTROL и сдвинута нумерация,
// а часть кодов взята из диапазона OEM). Правильнее переписать
// src/Common/compat/dinput.h по оригинальному DirectInput 8 — тогда и эти
// определения станут не нужны.

#ifndef DIK_SUBTRACT
#define DIK_SUBTRACT 0x4A
#endif
#ifndef DIK_ADD
#define DIK_ADD 0x4E
#endif
#ifndef DIK_DECIMAL
#define DIK_DECIMAL 0x53
#endif
#ifndef DIK_F13
#define DIK_F13 0x64
#endif
#ifndef DIK_F14
#define DIK_F14 0x65
#endif
#ifndef DIK_F15
#define DIK_F15 0x66
#endif
#ifndef DIK_KANA
#define DIK_KANA 0x70
#endif
#ifndef DIK_CONVERT
#define DIK_CONVERT 0x79
#endif
#ifndef DIK_NOCONVERT
#define DIK_NOCONVERT 0x7B
#endif
#ifndef DIK_YEN
#define DIK_YEN 0x7D
#endif
#ifndef DIK_CIRCUMFLEX
#define DIK_CIRCUMFLEX 0x90
#endif
#ifndef DIK_AT
#define DIK_AT 0x91
#endif
#ifndef DIK_COLON
#define DIK_COLON 0x92
#endif
#ifndef DIK_UNDERLINE
#define DIK_UNDERLINE 0x93
#endif
#ifndef DIK_KANJI
#define DIK_KANJI 0x94
#endif
#ifndef DIK_STOP
#define DIK_STOP 0x95
#endif
#ifndef DIK_AX
#define DIK_AX 0x96
#endif
#ifndef DIK_SYSRQ
#define DIK_SYSRQ 0xB7
#endif
