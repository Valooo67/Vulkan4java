#pragma once
#include <jni.h>
#include <cstdint>
#include <type_traits>

namespace vk4j {
template <typename T>
inline T handle(jlong value) {
    if constexpr (std::is_pointer<T>::value) {
        return reinterpret_cast<T>(static_cast<uintptr_t>(value));
    } else {
        return static_cast<T>(static_cast<uint64_t>(value));
    }
}
template <typename T>
inline T* address(jlong value) {
    return reinterpret_cast<T*>(static_cast<uintptr_t>(value));
}
inline bool require_non_negative(JNIEnv* env, jint value, const char* parameter) {
    if (value >= 0) return true;
    jclass exceptionClass = env->FindClass("java/lang/IllegalArgumentException");
    if (exceptionClass != nullptr) env->ThrowNew(exceptionClass, parameter);
    return false;
}
inline bool require_non_negative_long(JNIEnv* env, jlong value, const char* parameter) {
    if (value >= 0) return true;
    jclass exceptionClass = env->FindClass("java/lang/IllegalArgumentException");
    if (exceptionClass != nullptr) env->ThrowNew(exceptionClass, parameter);
    return false;
}
inline bool require(JNIEnv* env, jlong value, const char* parameter) {
    if (value != 0) return true;
    jclass exceptionClass = env->FindClass("java/lang/IllegalArgumentException");
    if (exceptionClass != nullptr) env->ThrowNew(exceptionClass, parameter);
    return false;
}
} // namespace vk4j
