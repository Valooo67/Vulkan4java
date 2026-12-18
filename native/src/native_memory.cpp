#include <jni.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace {

void throwIllegalArgument(JNIEnv* env, const char* message) {
    jclass type = env->FindClass("java/lang/IllegalArgumentException");
    if (type != nullptr) {
        env->ThrowNew(type, message);
    }
}

void throwOutOfMemory(JNIEnv* env, const char* message) {
    jclass type = env->FindClass("java/lang/OutOfMemoryError");
    if (type != nullptr) {
        env->ThrowNew(type, message);
    }
}

} // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_com_valoplay_flux_NativeMemory_nativeAllocate(
    JNIEnv* env, jclass, jlong size, jint alignment, jboolean zeroed) {
    if (size <= 0) {
        throwIllegalArgument(env, "size must be greater than zero");
        return 0;
    }
    if (alignment < static_cast<jint>(sizeof(void*)) ||
        (alignment & (alignment - 1)) != 0) {
        throwIllegalArgument(env, "alignment must be a power of two and at least pointer-sized");
        return 0;
    }

    void* memory = nullptr;
    const int result = posix_memalign(
        &memory, static_cast<size_t>(alignment), static_cast<size_t>(size));
    if (result != 0 || memory == nullptr) {
        throwOutOfMemory(env, "posix_memalign failed");
        return 0;
    }
    if (zeroed == JNI_TRUE) {
        std::memset(memory, 0, static_cast<size_t>(size));
    }
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(memory));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_NativeMemory_nativeFree(JNIEnv*, jclass, jlong address) {
    if (address != 0) {
        std::free(reinterpret_cast<void*>(static_cast<uintptr_t>(address)));
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_com_valoplay_flux_NativeMemory_nativeCreateByteBuffer(
    JNIEnv* env, jclass, jlong address, jint capacity) {
    if (address == 0 || capacity < 0) {
        throwIllegalArgument(env, "address must be non-zero and capacity non-negative");
        return nullptr;
    }
    jobject buffer = env->NewDirectByteBuffer(
        reinterpret_cast<void*>(static_cast<uintptr_t>(address)),
        static_cast<jlong>(capacity));
    if (buffer == nullptr && !env->ExceptionCheck()) {
        throwOutOfMemory(env, "Unable to create direct ByteBuffer view");
    }
    return buffer;
}
