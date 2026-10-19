#include "ui_touch_bridge.h"

#if defined(XR_PLATFORM_ANDROID) && !defined(_EDITOR)

#include <SDL.h>
#include <SDL_system.h>
#include <jni.h>

namespace
{
// What the overlay should be showing right now.
bool g_dialog_open = false;
// ...and what it was last told. Only a difference is worth a JNI call.
bool g_pushed = false;

// Resolved once. Both are process-wide and live for the whole session: the
// activity class is never unloaded, and holding a local ref would only leak.
jclass g_activity_class = nullptr;
jmethodID g_set_mode = nullptr;

// The class comes from GetObjectClass() on the live activity rather than from a
// hardcoded name: the name would be a second thing to keep in sync with Java for
// no benefit, and the instance is handed to us anyway.
constexpr const char* kSetModeName = "onNativeUiDialogMode";
constexpr char kSetModeSig[] = "(Z)V";

bool ensure_jni()
{
    if (g_set_mode != nullptr)
        return true;

    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    jobject activity = (jobject)SDL_AndroidGetActivity();
    // Either can legitimately be null: the frame can run before SDL has
    // attached the thread, and the activity is not up yet on the very first
    // frame. Both resolve on a later frame, so just try again next time.
    if (!env || !activity)
        return false;

    jclass local = env->GetObjectClass(activity);
    if (!local)
        return false;

    g_activity_class = (jclass)env->NewGlobalRef(local);
    env->DeleteLocalRef(local);
    if (!g_activity_class)
        return false;

    g_set_mode = env->GetStaticMethodID(g_activity_class, kSetModeName, kSetModeSig);
    if (!g_set_mode)
    {
        // The Java side was not rebuilt against this native code. Nothing to do
        // about it here; the overlay simply stays in gameplay mode.
        env->DeleteGlobalRef(g_activity_class);
        g_activity_class = nullptr;
    }
    return g_set_mode != nullptr;
}
} // namespace

namespace ui_touch
{
void set_dialog_open(bool open)
{
    g_dialog_open = open;
}

void tick()
{
    if (g_dialog_open == g_pushed)
        return;
    if (!ensure_jni())
        return;

    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    if (!env)
        return;

    env->CallStaticVoidMethod(g_activity_class, g_set_mode, (jboolean)g_dialog_open);
    // A pending exception here would poison every later JNI call on this thread,
    // and the next frame is very much still coming.
    if (env->ExceptionCheck())
        env->ExceptionClear();

    g_pushed = g_dialog_open;
}
} // namespace ui_touch

#else // !Android

namespace ui_touch
{
void set_dialog_open(bool) {}
void tick() {}
} // namespace ui_touch

#endif // XR_PLATFORM_ANDROID