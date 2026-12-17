#include <jni.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace {

jint packVersion(uint32_t version) {
    return static_cast<jint>(version);
}

uint32_t queryInstanceVersion() {
    // Vulkan 1.0 loaders do not expose vkEnumerateInstanceVersion.
    auto enumerateVersion = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
        vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));

    if (enumerateVersion == nullptr) {
        return VK_API_VERSION_1_0;
    }

    uint32_t version = VK_API_VERSION_1_0;
    const VkResult result = enumerateVersion(&version);
    return result == VK_SUCCESS ? version : VK_API_VERSION_1_0;
}

} // namespace

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeGetInstanceVersion(JNIEnv*, jclass) {
    return packVersion(queryInstanceVersion());
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeEnumerateInstanceExtensions(
    JNIEnv* env, jclass, jobjectArray output) {
    uint32_t count = 0;
    VkResult result = vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    if (result != VK_SUCCESS) {
        return static_cast<jint>(result);
    }

    std::vector<VkExtensionProperties> properties(count);
    result = vkEnumerateInstanceExtensionProperties(
        nullptr, &count, properties.empty() ? nullptr : properties.data());
    if (result != VK_SUCCESS) {
        return static_cast<jint>(result);
    }

    if (output == nullptr) {
        return static_cast<jint>(count);
    }

    const jsize capacity = env->GetArrayLength(output);
    const jsize copied = static_cast<jsize>(count < static_cast<uint32_t>(capacity)
        ? count : static_cast<uint32_t>(capacity));

    jclass stringClass = env->FindClass("java/lang/String");
    if (stringClass == nullptr) {
        return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
    }

    for (jsize i = 0; i < copied; ++i) {
        jstring name = env->NewStringUTF(properties[static_cast<size_t>(i)].extensionName);
        if (name == nullptr) {
            env->DeleteLocalRef(stringClass);
            return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
        }
        env->SetObjectArrayElement(output, i, name);
        env->DeleteLocalRef(name);
        if (env->ExceptionCheck()) {
            env->DeleteLocalRef(stringClass);
            return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
        }
    }

    env->DeleteLocalRef(stringClass);
    return static_cast<jint>(count);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeGetHeaderVersion(JNIEnv*, jclass) {
    return static_cast<jint>(VK_HEADER_VERSION);
}
