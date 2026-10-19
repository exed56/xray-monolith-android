#include "texprep.h"

#include <jni.h>
#include "../../xrGame/detail_path_manager.h"

// JNI entry point for the launcher: org.openxray.TexPrepper.nativePrepare().
//
// The Java side drives the UI and passes a small callback object; everything
// runs on the calling thread, which is why the bridge can use the JNIEnv it
// was given directly (the native workers never touch JNI).

namespace
{
constexpr jint kResultSuccess = 0;
constexpr jint kResultError = 1;
constexpr jint kResultCancelled = 2;
constexpr jint kResultNotInstalled = 3;

jint ResultOf(texprep::Status status)
{
    switch (status)
    {
    case texprep::Status::Success:
        return kResultSuccess;
    case texprep::Status::Cancelled:
        return kResultCancelled;
    case texprep::Status::NotInstalled:
        return kResultNotInstalled;
    case texprep::Status::Error:
    default:
        return kResultError;
    }
}

class JniProgress final : public texprep::IProgress
{
public:
    JniProgress(JNIEnv* env, jobject callback, jmethodID onProgress, jmethodID isCancelled) :
        m_env(env), m_callback(callback), m_onProgress(onProgress), m_isCancelled(isCancelled)
    {
    }

    void OnProgress(size_t done, size_t total, const char* current) override
    {
        if (Abort())
            return;

        jstring name = m_env->NewStringUTF(current ? current : "");
        if (!name)
        {
            m_failed = true;
            return;
        }
        m_env->CallVoidMethod(m_callback, m_onProgress, jint(done), jint(total), name);
        m_env->DeleteLocalRef(name);
    }

    bool IsCancelled() override
    {
        if (Abort())
            return true;
        return m_env->CallBooleanMethod(m_callback, m_isCancelled) == JNI_TRUE;
    }

private:
    // True when the Java side went away (for example the activity was
    // destroyed while the conversion was running).
    bool Abort()
    {
        if (m_failed)
            return true;
        if (m_env->ExceptionCheck())
        {
            m_env->ExceptionClear();
            m_failed = true;
            return true;
        }
        return false;
    }

    JNIEnv* m_env;
    jobject m_callback;
    jmethodID m_onProgress;
    jmethodID m_isCancelled;
    bool m_failed = false;
};
} // namespace

extern "C"
{
JNIEXPORT jint JNICALL Java_org_openxray_TexPrepper_nativePrepare(
    JNIEnv* env, jclass /*clazz*/, jstring jGameDir, jobject jProgress)
{
    if (!jGameDir || !jProgress)
        return kResultError;

    const char* gameDir = env->GetStringUTFChars(jGameDir, nullptr);
    if (!gameDir)
        return kResultError;

    jint result = kResultError;

    jclass progressClass = env->GetObjectClass(jProgress);
    jmethodID onProgress = env->GetMethodID(progressClass, "onProgress", "(IILjava/lang/String;)V");
    jmethodID isCancelled = env->GetMethodID(progressClass, "isCancelled", "()Z");
    env->DeleteLocalRef(progressClass);

    if (onProgress && isCancelled && !env->ExceptionCheck())
    {
        JniProgress bridge(env, jProgress, onProgress, isCancelled);
        result = ResultOf(texprep::Run(gameDir, bridge));
    }
    else
    {
        env->ExceptionClear();
    }

    env->ReleaseStringUTFChars(jGameDir, gameDir);
    return result;
}
}
