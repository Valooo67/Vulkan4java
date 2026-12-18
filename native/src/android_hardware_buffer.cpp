#include <jni.h>
#include <android/hardware_buffer.h>
#include <android/hardware_buffer_jni.h>

#include <cstdint>

extern "C" JNIEXPORT jlong JNICALL
Java_com_valoplay_flux_AndroidHardwareBuffer_nativeAcquire(
    JNIEnv* env, jclass, jobject hardwareBufferObject) {
    if (hardwareBufferObject == nullptr) {
        jclass errorClass = env->FindClass("java/lang/NullPointerException");
        if (errorClass != nullptr) env->ThrowNew(errorClass, "hardwareBuffer");
        return 0;
    }

    jclass hardwareBufferClass = env->FindClass("android/hardware/HardwareBuffer");
    if (hardwareBufferClass == nullptr) return 0;
    const jboolean isHardwareBuffer = env->IsInstanceOf(
        hardwareBufferObject, hardwareBufferClass);
    env->DeleteLocalRef(hardwareBufferClass);
    if (isHardwareBuffer != JNI_TRUE) {
        jclass errorClass = env->FindClass("java/lang/IllegalArgumentException");
        if (errorClass != nullptr) {
            env->ThrowNew(errorClass,
                "hardwareBuffer must be an android.hardware.HardwareBuffer");
        }
        return 0;
    }

    AHardwareBuffer* buffer = AHardwareBuffer_fromHardwareBuffer(env, hardwareBufferObject);
    if (buffer == nullptr) {
        if (!env->ExceptionCheck()) {
            jclass errorClass = env->FindClass("java/lang/IllegalArgumentException");
            if (errorClass != nullptr) {
                env->ThrowNew(errorClass, "Unable to acquire native HardwareBuffer");
            }
        }
        return 0;
    }

    // fromHardwareBuffer() does not acquire a reference; retain one so this
    // owner remains valid even if the Java HardwareBuffer is closed.
    AHardwareBuffer_acquire(buffer);
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(buffer));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_AndroidHardwareBuffer_nativeRelease(
    JNIEnv*, jclass, jlong hardwareBufferAddress) {
    if (hardwareBufferAddress == 0) return;
    AHardwareBuffer_release(reinterpret_cast<AHardwareBuffer*>(
        static_cast<uintptr_t>(hardwareBufferAddress)));
}
