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

extern "C" JNIEXPORT jlong JNICALL
Java_com_valoplay_flux_VulkanNative_nativeGetInstanceProcAddr(
    JNIEnv* env, jclass, jlong instanceAddress, jstring commandName) {
    if (commandName == nullptr) {
        return 0;
    }
    const char* name = env->GetStringUTFChars(commandName, nullptr);
    if (name == nullptr) {
        return 0;
    }
    const auto instance = reinterpret_cast<VkInstance>(
        static_cast<uintptr_t>(instanceAddress));
    const auto function = vkGetInstanceProcAddr(instance, name);
    env->ReleaseStringUTFChars(commandName, name);
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(function));
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_valoplay_flux_VulkanNative_nativeGetDeviceProcAddr(
    JNIEnv* env, jclass, jlong deviceAddress, jstring commandName) {
    if (commandName == nullptr) {
        return 0;
    }
    const char* name = env->GetStringUTFChars(commandName, nullptr);
    if (name == nullptr) {
        return 0;
    }
    const auto device = reinterpret_cast<VkDevice>(
        static_cast<uintptr_t>(deviceAddress));
    const auto function = vkGetDeviceProcAddr(device, name);
    env->ReleaseStringUTFChars(commandName, name);
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(function));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkCreateInstance(JNIEnv*, jclass, jlong createInfo, jlong allocator, jlong outInstance) {
    return static_cast<jint>(vkCreateInstance(
        reinterpret_cast<const VkInstanceCreateInfo*>(static_cast<uintptr_t>(createInfo)),
        reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)),
        reinterpret_cast<VkInstance*>(static_cast<uintptr_t>(outInstance))));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkDestroyInstance(JNIEnv*, jclass, jlong instance, jlong allocator) {
    vkDestroyInstance(reinterpret_cast<VkInstance>(static_cast<uintptr_t>(instance)),
        reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkEnumeratePhysicalDevices(JNIEnv*, jclass, jlong instance, jlong count, jlong physicalDevices) {
    return static_cast<jint>(vkEnumeratePhysicalDevices(
        reinterpret_cast<VkInstance>(static_cast<uintptr_t>(instance)),
        reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(count)),
        reinterpret_cast<VkPhysicalDevice*>(static_cast<uintptr_t>(physicalDevices))));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkGetPhysicalDeviceProperties(JNIEnv*, jclass, jlong physicalDevice, jlong properties) {
    vkGetPhysicalDeviceProperties(
        reinterpret_cast<VkPhysicalDevice>(static_cast<uintptr_t>(physicalDevice)),
        reinterpret_cast<VkPhysicalDeviceProperties*>(static_cast<uintptr_t>(properties)));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkCreateDevice(JNIEnv*, jclass, jlong physicalDevice, jlong createInfo, jlong allocator, jlong outDevice) {
    return static_cast<jint>(vkCreateDevice(
        reinterpret_cast<VkPhysicalDevice>(static_cast<uintptr_t>(physicalDevice)),
        reinterpret_cast<const VkDeviceCreateInfo*>(static_cast<uintptr_t>(createInfo)),
        reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)),
        reinterpret_cast<VkDevice*>(static_cast<uintptr_t>(outDevice))));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkDestroyDevice(JNIEnv*, jclass, jlong device, jlong allocator) {
    vkDestroyDevice(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)),
        reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)));
}

extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkGetDeviceQueue(JNIEnv*, jclass, jlong device, jint queueFamilyIndex, jint queueIndex, jlong outQueue) {
    vkGetDeviceQueue(
        reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)),
        static_cast<uint32_t>(queueFamilyIndex), static_cast<uint32_t>(queueIndex),
        reinterpret_cast<VkQueue*>(static_cast<uintptr_t>(outQueue)));
}
