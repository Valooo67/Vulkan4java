#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>

#include <cstdint>

extern "C" JNIEXPORT jlong JNICALL
Java_com_valoplay_flux_AndroidNativeWindow_nativeAcquire(
    JNIEnv* env, jclass, jobject surface) {
    if (surface == nullptr) {
        jclass errorClass = env->FindClass("java/lang/NullPointerException");
        if (errorClass != nullptr) env->ThrowNew(errorClass, "surface");
        return 0;
    }

    jclass surfaceClass = env->FindClass("android/view/Surface");
    if (surfaceClass == nullptr) return 0;
    const jboolean isSurface = env->IsInstanceOf(surface, surfaceClass);
    env->DeleteLocalRef(surfaceClass);
    if (isSurface != JNI_TRUE) {
        jclass errorClass = env->FindClass("java/lang/IllegalArgumentException");
        if (errorClass != nullptr) {
            env->ThrowNew(errorClass, "surface must be an android.view.Surface");
        }
        return 0;
    }

    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (window == nullptr && !env->ExceptionCheck()) {
        jclass errorClass = env->FindClass("java/lang/IllegalArgumentException");
        if (errorClass != nullptr) {
            env->ThrowNew(errorClass, "surface is not a valid Android Surface");
        }
        return 0;
    }
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(window));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_AndroidNativeWindow_nativeRelease(
    JNIEnv*, jclass, jlong windowAddress) {
    if (windowAddress == 0) return;
    ANativeWindow_release(reinterpret_cast<ANativeWindow*>(
        static_cast<uintptr_t>(windowAddress)));
}
