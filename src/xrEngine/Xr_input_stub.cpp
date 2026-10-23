// XR_MONOLITH_PORT: Android input backend.
//
// DirectInput не существует на Android. SDLActivity складывает события
// клавиатуры и мыши в очередь SDL, а CAndroidEventPump (x_ray.cpp) забирает
// их каждый кадр и передаёт сюда. Здесь события превращаются в вызовы
// IInputReceiver::IR_* — так же, как это делал DirectInput-код на Windows.
//
// Оригинал: src/xrEngine/Xr_input.cpp (DirectInput, только Windows).

#include "stdafx.h"

#include "xr_input.h"
#include "IInputReceiver.h"
#include "../xrCore/xr_ini.h"

#include <SDL.h>

// XR_MONOLITH_PORT: глобальный указатель на ввод (в монолите он определён
// в Xr_input.cpp). Без него код движка (device.cpp и др.) не линкуется.
CInput* pInput = NULL;

namespace
{
// Состояние для iGetAsyncKeyState()/iGetAsyncBtnState().
BOOL g_button_state[CInput::COUNT_MOUSE_BUTTONS] = {FALSE};
BOOL g_key_state[CInput::COUNT_KB_BUTTONS] = {FALSE};

// Стек получателей ввода. CMainMenu и CLevel захватывают ввод через
// IInputReceiver::IR_Capture(), поэтому без этого стека CurrentIR() всегда
// был nullptr и нажатия уходили в никуда.
xr_vector<IInputReceiver*> g_receivers;

IInputReceiver* current_receiver()
{
    return g_receivers.empty() ? nullptr : g_receivers.back();
}

// SDL scancode -> DirectInput DIK. Значения DIK_* берём из compat/dinput.h,
// потому что именно с ними сравнивает get_binded_action() и игровые таблицы
// клавиш.
int dik_from_scancode(SDL_Scancode sc)
{
    switch (sc)
    {
    case SDL_SCANCODE_ESCAPE: return DIK_ESCAPE;
    case SDL_SCANCODE_1: return DIK_1;
    case SDL_SCANCODE_2: return DIK_2;
    case SDL_SCANCODE_3: return DIK_3;
    case SDL_SCANCODE_4: return DIK_4;
    case SDL_SCANCODE_5: return DIK_5;
    case SDL_SCANCODE_6: return DIK_6;
    case SDL_SCANCODE_7: return DIK_7;
    case SDL_SCANCODE_8: return DIK_8;
    case SDL_SCANCODE_9: return DIK_9;
    case SDL_SCANCODE_0: return DIK_0;
    case SDL_SCANCODE_MINUS: return DIK_MINUS;
    case SDL_SCANCODE_EQUALS: return DIK_EQUALS;
    case SDL_SCANCODE_BACKSPACE: return DIK_BACK;
    case SDL_SCANCODE_TAB: return DIK_TAB;
    case SDL_SCANCODE_Q: return DIK_Q;
    case SDL_SCANCODE_W: return DIK_W;
    case SDL_SCANCODE_E: return DIK_E;
    case SDL_SCANCODE_R: return DIK_R;
    case SDL_SCANCODE_T: return DIK_T;
    case SDL_SCANCODE_Y: return DIK_Y;
    case SDL_SCANCODE_U: return DIK_U;
    case SDL_SCANCODE_I: return DIK_I;
    case SDL_SCANCODE_O: return DIK_O;
    case SDL_SCANCODE_P: return DIK_P;
    case SDL_SCANCODE_LEFTBRACKET: return DIK_LBRACKET;
    case SDL_SCANCODE_RIGHTBRACKET: return DIK_RBRACKET;
    case SDL_SCANCODE_RETURN: return DIK_RETURN;
    case SDL_SCANCODE_LCTRL: return DIK_LCONTROL;
    case SDL_SCANCODE_A: return DIK_A;
    case SDL_SCANCODE_S: return DIK_S;
    case SDL_SCANCODE_D: return DIK_D;
    case SDL_SCANCODE_F: return DIK_F;
    case SDL_SCANCODE_G: return DIK_G;
    case SDL_SCANCODE_H: return DIK_H;
    case SDL_SCANCODE_J: return DIK_J;
    case SDL_SCANCODE_K: return DIK_K;
    case SDL_SCANCODE_L: return DIK_L;
    case SDL_SCANCODE_SEMICOLON: return DIK_SEMICOLON;
    case SDL_SCANCODE_APOSTROPHE: return DIK_APOSTROPHE;
    case SDL_SCANCODE_GRAVE: return DIK_GRAVE;
    case SDL_SCANCODE_LSHIFT: return DIK_LSHIFT;
    case SDL_SCANCODE_BACKSLASH: return DIK_BACKSLASH;
    case SDL_SCANCODE_Z: return DIK_Z;
    case SDL_SCANCODE_X: return DIK_X;
    case SDL_SCANCODE_C: return DIK_C;
    case SDL_SCANCODE_V: return DIK_V;
    case SDL_SCANCODE_B: return DIK_B;
    case SDL_SCANCODE_N: return DIK_N;
    case SDL_SCANCODE_M: return DIK_M;
    case SDL_SCANCODE_COMMA: return DIK_COMMA;
    case SDL_SCANCODE_PERIOD: return DIK_PERIOD;
    case SDL_SCANCODE_SLASH: return DIK_SLASH;
    case SDL_SCANCODE_RSHIFT: return DIK_RSHIFT;
    case SDL_SCANCODE_LALT: return DIK_LMENU;
    case SDL_SCANCODE_SPACE: return DIK_SPACE;
    case SDL_SCANCODE_CAPSLOCK: return DIK_CAPITAL;
    case SDL_SCANCODE_F1: return DIK_F1;
    case SDL_SCANCODE_F2: return DIK_F2;
    case SDL_SCANCODE_F3: return DIK_F3;
    case SDL_SCANCODE_F4: return DIK_F4;
    case SDL_SCANCODE_F5: return DIK_F5;
    case SDL_SCANCODE_F6: return DIK_F6;
    case SDL_SCANCODE_F7: return DIK_F7;
    case SDL_SCANCODE_F8: return DIK_F8;
    case SDL_SCANCODE_F9: return DIK_F9;
    case SDL_SCANCODE_F10: return DIK_F10;
    case SDL_SCANCODE_F11: return DIK_F11;
    case SDL_SCANCODE_F12: return DIK_F12;
    case SDL_SCANCODE_NUMLOCKCLEAR: return DIK_NUMLOCK;
    case SDL_SCANCODE_SCROLLLOCK: return DIK_SCROLL;
    case SDL_SCANCODE_UP: return DIK_UP;
    case SDL_SCANCODE_LEFT: return DIK_LEFT;
    case SDL_SCANCODE_RIGHT: return DIK_RIGHT;
    case SDL_SCANCODE_DOWN: return DIK_DOWN;
    case SDL_SCANCODE_INSERT: return DIK_INSERT;
    case SDL_SCANCODE_DELETE: return DIK_DELETE;
    case SDL_SCANCODE_HOME: return DIK_HOME;
    case SDL_SCANCODE_END: return DIK_END;
    case SDL_SCANCODE_PAGEUP: return DIK_PRIOR;
    case SDL_SCANCODE_PAGEDOWN: return DIK_NEXT;
    case SDL_SCANCODE_RCTRL: return DIK_RCONTROL;
    case SDL_SCANCODE_RALT: return DIK_RMENU;
    default: return 0;
    }
}

// SDL: 1 = left, 2 = middle, 3 = right. X-Ray: 0 = left, 1 = right,
// 2 = middle. Именно этот порядок ожидает mouse_button_2_key[].
int mouse_index_from_sdl(Uint8 button)
{
    switch (button)
    {
    case SDL_BUTTON_LEFT: return 0;
    case SDL_BUTTON_RIGHT: return 1;
    case SDL_BUTTON_MIDDLE: return 2;
    case SDL_BUTTON_X1: return 3;
    case SDL_BUTTON_X2: return 4;
    default: return -1;
    }
}

void dispatch_key(const SDL_KeyboardEvent& event, bool pressed)
{
    SDL_Scancode sc = event.keysym.scancode;
    if (sc == SDL_SCANCODE_UNKNOWN)
        sc = SDL_GetScancodeFromKey(event.keysym.sym);

    const int dik = dik_from_scancode(sc);
    if (dik <= 0 || dik >= CInput::COUNT_KB_BUTTONS)
        return;

    g_key_state[dik] = pressed ? TRUE : FALSE;
    if (IInputReceiver* receiver = current_receiver())
    {
        if (pressed)
            receiver->IR_OnKeyboardPress(dik);
        else
            receiver->IR_OnKeyboardRelease(dik);
    }
}

void dispatch_mouse_button(const SDL_MouseButtonEvent& event, bool pressed)
{
    const int index = mouse_index_from_sdl(event.button);
    if (index < 0 || index >= CInput::COUNT_MOUSE_BUTTONS)
        return;

    g_button_state[index] = pressed ? TRUE : FALSE;
    if (IInputReceiver* receiver = current_receiver())
    {
        if (pressed)
            receiver->IR_OnMousePress(index);
        else
            receiver->IR_OnMouseRelease(index);
    }
}

void clear_input_state()
{
    ZeroMemory(g_key_state, sizeof(g_key_state));
    ZeroMemory(g_button_state, sizeof(g_button_state));
}
} // namespace

CInput::CInput(BOOL /*bExclusive*/, int /*deviceForInit*/) {}

CInput::~CInput()
{
    g_receivers.clear();
    clear_input_state();
}

HRESULT CInput::CreateInputDevice(LPDIRECTINPUTDEVICE8* device, GUID guidDevice,
    const DIDATAFORMAT* pdidDataFormat, u32 dwFlags, u32 buf_size)
{
    // XR_MONOLITH_PORT: DirectInput на Android отсутствует.
    return E_FAIL;
}

void CInput::SetAllAcquire(BOOL bAcquire) {}

void CInput::SetMouseAcquire(BOOL bAcquire) {}

void CInput::SetKBDAcquire(BOOL bAcquire) {}

void CInput::KeyUpdate() {}

void CInput::resetMouseState()
{
    ZeroMemory(g_button_state, sizeof(g_button_state));
}

bool CInput::get_dik_name(int dik, LPSTR dest_str, int dest_sz) { return false; }

bool CInput::dik_to_text(int dik, bool shift, bool caps, bool ctrl, bool alt, bool altgr, LPSTR dest, int dest_sz)
{
    return false;
}

BOOL CInput::iGetAsyncKeyState(int dik)
{
    if (dik < 0 || dik >= CInput::COUNT_KB_BUTTONS)
        return FALSE;
    return g_key_state[dik];
}

BOOL CInput::iGetAsyncBtnState(int btn)
{
    if (btn < 0 || btn >= CInput::COUNT_MOUSE_BUTTONS)
        return FALSE;
    return g_button_state[btn];
}

void CInput::MouseUpdate() {}

void CInput::iCapture(IInputReceiver* p)
{
    if (!p)
        return;

    if (!g_receivers.empty())
    {
        if (g_receivers.back() == p)
            return;

        g_receivers.back()->IR_OnDeactivate();
    }

    // Пришедшие с предыдущего экрана нажатия не должны «залипнуть» в меню.
    clear_input_state();

    g_receivers.push_back(p);
    p->IR_OnActivate();
}

void CInput::iRelease(IInputReceiver* p)
{
    if (!p || g_receivers.empty())
        return;

    if (g_receivers.back() == p)
    {
        g_receivers.back()->IR_OnDeactivate();
        g_receivers.pop_back();
        clear_input_state();

        if (!g_receivers.empty())
            g_receivers.back()->IR_OnActivate();
        return;
    }

    for (auto it = g_receivers.begin(); it != g_receivers.end(); ++it)
    {
        if (*it == p)
        {
            g_receivers.erase(it);
            return;
        }
    }
}

void CInput::OnAppActivate(void)
{
    clear_input_state();
    if (IInputReceiver* receiver = current_receiver())
        receiver->IR_OnActivate();
}

void CInput::OnAppDeactivate(void)
{
    if (IInputReceiver* receiver = current_receiver())
        receiver->IR_OnDeactivate();
    clear_input_state();
}

void CInput::DeactivateSoft()
{
    if (IInputReceiver* receiver = current_receiver())
        receiver->IR_OnDeactivate();
    clear_input_state();
}

void CInput::OnFrame(void) {}

IInputReceiver* CInput::CurrentIR()
{
    return current_receiver();
}

void CInput::unacquire() {}

void CInput::acquire(const bool& exclusive) {}

void CInput::exclusive_mode(const bool& exclusive) {}

bool CInput::get_exclusive_mode() { return false; }

void CInput::feedback(u16 s1, u16 s2, float time) {}

// Вызывается из CAndroidEventPump (x_ray.cpp) для каждого события SDL.
void AndroidInput_HandleEvent(const SDL_Event& event)
{
    if (!pInput)
        return;

    switch (event.type)
    {
    case SDL_KEYDOWN:
        if (!event.key.repeat)
            dispatch_key(event.key, true);
        break;

    case SDL_KEYUP:
        dispatch_key(event.key, false);
        break;

    case SDL_MOUSEMOTION:
        if (IInputReceiver* receiver = current_receiver())
        {
            const int dx = event.motion.xrel;
            const int dy = event.motion.yrel;
            if (dx || dy)
                receiver->IR_OnMouseMove(dx, dy);
        }
        break;

    case SDL_MOUSEBUTTONDOWN:
        dispatch_mouse_button(event.button, true);
        break;

    case SDL_MOUSEBUTTONUP:
        dispatch_mouse_button(event.button, false);
        break;

    case SDL_MOUSEWHEEL:
        if (event.wheel.y != 0)
        {
            if (IInputReceiver* receiver = current_receiver())
                receiver->IR_OnMouseWheel(event.wheel.y);
        }
        break;

    default:
        break;
    }
}

// Вызывается раз в кадр после обработки очереди SDL: удерживаемые клавиши
// должны получать IR_OnKeyboardHold(), иначе, например, не работают
// постоянные действия вроде бега или прицеливания.
void AndroidInput_Frame()
{
    if (!pInput)
        return;

    IInputReceiver* receiver = current_receiver();
    if (!receiver)
        return;

    for (int i = 0; i < CInput::COUNT_KB_BUTTONS; ++i)
    {
        if (g_key_state[i])
            receiver->IR_OnKeyboardHold(i);
    }

    for (int i = 0; i < CInput::COUNT_MOUSE_BUTTONS; ++i)
    {
        if (g_button_state[i])
            receiver->IR_OnMouseHold(i);
    }
}
