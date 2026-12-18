#include <jni.h>
#include <vulkan/vulkan.h>
#include "vulkan4java/jni_handles.hpp"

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


class ScopedUtfChars {
public:
    ScopedUtfChars(JNIEnv* env, jstring value)
        : env_(env), value_(value),
          chars_(value == nullptr ? nullptr : env->GetStringUTFChars(value, nullptr)) {}
    ~ScopedUtfChars() {
        if (value_ != nullptr && chars_ != nullptr) {
            env_->ReleaseStringUTFChars(value_, chars_);
        }
    }
    const char* get() const { return chars_; }
    bool valid() const { return value_ == nullptr || chars_ != nullptr; }

private:
    JNIEnv* env_;
    jstring value_;
    const char* chars_;
};

template <typename Enumerate>
jint enumerateExtensionProperties(JNIEnv* env, jobjectArray output, Enumerate enumerate) {
    uint32_t count = 0;
    VkResult result = enumerate(&count, nullptr);
    if (result != VK_SUCCESS) return static_cast<jint>(result);
    if (output == nullptr) return static_cast<jint>(count);

    std::vector<VkExtensionProperties> properties;
    bool complete = false;
    for (int attempt = 0; attempt < 4; ++attempt) {
        properties.resize(count);
        uint32_t written = count;
        result = enumerate(&written, properties.empty() ? nullptr : properties.data());
        if (result == VK_SUCCESS && written <= properties.size()) {
            properties.resize(written);
            count = written;
            complete = true;
            break;
        }
        if (result != VK_INCOMPLETE && result != VK_SUCCESS) {
            return static_cast<jint>(result);
        }
        count = written;
    }
    if (!complete) return static_cast<jint>(VK_ERROR_INITIALIZATION_FAILED);

    const jsize capacity = env->GetArrayLength(output);
    const jsize copied = static_cast<jsize>(
        count < static_cast<uint32_t>(capacity) ? count : static_cast<uint32_t>(capacity));
    for (jsize i = 0; i < copied; ++i) {
        jstring name = env->NewStringUTF(properties[static_cast<size_t>(i)].extensionName);
        if (name == nullptr) return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
        env->SetObjectArrayElement(output, i, name);
        env->DeleteLocalRef(name);
        if (env->ExceptionCheck()) return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
    }
    return static_cast<jint>(count);
}

template <typename Enumerate>
jint enumerateLayerProperties(JNIEnv* env, jobjectArray output, Enumerate enumerate) {
    uint32_t count = 0;
    VkResult result = enumerate(&count, nullptr);
    if (result != VK_SUCCESS) return static_cast<jint>(result);
    if (output == nullptr) return static_cast<jint>(count);

    std::vector<VkLayerProperties> properties;
    bool complete = false;
    for (int attempt = 0; attempt < 4; ++attempt) {
        properties.resize(count);
        uint32_t written = count;
        result = enumerate(&written, properties.empty() ? nullptr : properties.data());
        if (result == VK_SUCCESS && written <= properties.size()) {
            properties.resize(written);
            count = written;
            complete = true;
            break;
        }
        if (result != VK_INCOMPLETE && result != VK_SUCCESS) {
            return static_cast<jint>(result);
        }
        count = written;
    }
    if (!complete) return static_cast<jint>(VK_ERROR_INITIALIZATION_FAILED);

    const jsize capacity = env->GetArrayLength(output);
    const jsize copied = static_cast<jsize>(
        count < static_cast<uint32_t>(capacity) ? count : static_cast<uint32_t>(capacity));
    for (jsize i = 0; i < copied; ++i) {
        jstring name = env->NewStringUTF(properties[static_cast<size_t>(i)].layerName);
        if (name == nullptr) return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
        env->SetObjectArrayElement(output, i, name);
        env->DeleteLocalRef(name);
        if (env->ExceptionCheck()) return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
    }
    return static_cast<jint>(count);
}

jint enumerateInstanceExtensions(JNIEnv* env, const char* layerName, jobjectArray output) {
    return enumerateExtensionProperties(env, output,
        [layerName](uint32_t* count, VkExtensionProperties* properties) {
            return vkEnumerateInstanceExtensionProperties(layerName, count, properties);
        });
}

jint enumerateDeviceExtensions(JNIEnv* env, VkPhysicalDevice physicalDevice,
                               const char* layerName, jobjectArray output) {
    return enumerateExtensionProperties(env, output,
        [physicalDevice, layerName](uint32_t* count, VkExtensionProperties* properties) {
            return vkEnumerateDeviceExtensionProperties(
                physicalDevice, layerName, count, properties);
        });
}

jint enumerateInstanceLayers(JNIEnv* env, jobjectArray output) {
    return enumerateLayerProperties(env, output,
        [](uint32_t* count, VkLayerProperties* properties) {
            return vkEnumerateInstanceLayerProperties(count, properties);
        });
}

} // namespace

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeGetInstanceVersion(JNIEnv*, jclass) {
    return packVersion(queryInstanceVersion());
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeEnumerateInstanceExtensions(
    JNIEnv* env, jclass, jobjectArray output) {
    return enumerateInstanceExtensions(env, nullptr, output);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeEnumerateDeviceExtensions(
    JNIEnv* env, jclass, jlong physicalDeviceAddress, jobjectArray output) {
    if (physicalDeviceAddress == 0) {
        jclass errorClass = env->FindClass("java/lang/IllegalArgumentException");
        if (errorClass != nullptr) env->ThrowNew(errorClass, "physicalDevice must be non-zero");
        return static_cast<jint>(VK_ERROR_INITIALIZATION_FAILED);
    }
    const auto physicalDevice = reinterpret_cast<VkPhysicalDevice>(
        static_cast<uintptr_t>(physicalDeviceAddress));
    return enumerateDeviceExtensions(env, physicalDevice, nullptr, output);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeEnumerateInstanceLayers(
    JNIEnv* env, jclass, jobjectArray output) {
    return enumerateInstanceLayers(env, output);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeEnumerateInstanceExtensionsForLayer(
    JNIEnv* env, jclass, jstring layerName, jobjectArray output) {
    if (layerName == nullptr) {
        jclass errorClass = env->FindClass("java/lang/NullPointerException");
        if (errorClass != nullptr) env->ThrowNew(errorClass, "layerName");
        return static_cast<jint>(VK_ERROR_INITIALIZATION_FAILED);
    }
    ScopedUtfChars layer(env, layerName);
    if (!layer.valid()) return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
    return enumerateInstanceExtensions(env, layer.get(), output);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_nativeEnumerateDeviceExtensionsForLayer(
    JNIEnv* env, jclass, jlong physicalDeviceAddress, jstring layerName, jobjectArray output) {
    if (physicalDeviceAddress == 0 || layerName == nullptr) {
        jclass errorClass = env->FindClass("java/lang/IllegalArgumentException");
        if (errorClass != nullptr) {
            env->ThrowNew(errorClass, "physicalDevice and layerName must be non-null/non-zero");
        }
        return static_cast<jint>(VK_ERROR_INITIALIZATION_FAILED);
    }
    ScopedUtfChars layer(env, layerName);
    if (!layer.valid()) return static_cast<jint>(VK_ERROR_OUT_OF_HOST_MEMORY);
    const auto physicalDevice = reinterpret_cast<VkPhysicalDevice>(
        static_cast<uintptr_t>(physicalDeviceAddress));
    return enumerateDeviceExtensions(env, physicalDevice, layer.get(), output);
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
Java_com_valoplay_flux_VulkanNative_vkGetDeviceQueue(JNIEnv* env, jclass, jlong device, jint queueFamilyIndex, jint queueIndex, jlong outQueue) {
    if (!(vk4j::require(env, device, "device") &&
          vk4j::require_non_negative(env, queueFamilyIndex, "queueFamilyIndex") &&
          vk4j::require_non_negative(env, queueIndex, "queueIndex") &&
          vk4j::require(env, outQueue, "outQueue"))) return;
    vkGetDeviceQueue(
        reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)),
        static_cast<uint32_t>(queueFamilyIndex), static_cast<uint32_t>(queueIndex),
        reinterpret_cast<VkQueue*>(static_cast<uintptr_t>(outQueue)));
}

extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkCreateBuffer(JNIEnv*, jclass, jlong device, jlong createInfo, jlong allocator, jlong outBuffer) {
    return static_cast<jint>(vkCreateBuffer(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), reinterpret_cast<const VkBufferCreateInfo*>(static_cast<uintptr_t>(createInfo)), reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)), reinterpret_cast<VkBuffer*>(static_cast<uintptr_t>(outBuffer))));
}
extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkDestroyBuffer(JNIEnv*, jclass, jlong device, jlong buffer, jlong allocator) {
    vkDestroyBuffer(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), vk4j::handle<VkBuffer>(buffer), reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)));
}
extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkGetBufferMemoryRequirements(JNIEnv*, jclass, jlong device, jlong buffer, jlong requirements) {
    vkGetBufferMemoryRequirements(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), vk4j::handle<VkBuffer>(buffer), reinterpret_cast<VkMemoryRequirements*>(static_cast<uintptr_t>(requirements)));
}
extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkAllocateMemory(JNIEnv*, jclass, jlong device, jlong allocateInfo, jlong allocator, jlong outMemory) {
    return static_cast<jint>(vkAllocateMemory(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), reinterpret_cast<const VkMemoryAllocateInfo*>(static_cast<uintptr_t>(allocateInfo)), reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)), reinterpret_cast<VkDeviceMemory*>(static_cast<uintptr_t>(outMemory))));
}
extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkFreeMemory(JNIEnv*, jclass, jlong device, jlong memory, jlong allocator) {
    vkFreeMemory(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), vk4j::handle<VkDeviceMemory>(memory), reinterpret_cast<const VkAllocationCallbacks*>(static_cast<uintptr_t>(allocator)));
}
extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkBindBufferMemory(JNIEnv* env, jclass, jlong device, jlong buffer, jlong memory, jlong memoryOffset) {
    if (!(vk4j::require_non_negative_long(env, memoryOffset, "memoryOffset"))) return VK_ERROR_INITIALIZATION_FAILED;
    return static_cast<jint>(vkBindBufferMemory(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), vk4j::handle<VkBuffer>(buffer), vk4j::handle<VkDeviceMemory>(memory), static_cast<VkDeviceSize>(memoryOffset)));
}
extern "C" JNIEXPORT jint JNICALL
Java_com_valoplay_flux_VulkanNative_vkMapMemory(JNIEnv* env, jclass, jlong device, jlong memory, jlong offset, jlong size, jint flags, jlong outData) {
    if (!(vk4j::require_non_negative_long(env, offset, "offset") && vk4j::require_non_negative_long(env, size, "size"))) return VK_ERROR_INITIALIZATION_FAILED;
    return static_cast<jint>(vkMapMemory(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), vk4j::handle<VkDeviceMemory>(memory), static_cast<VkDeviceSize>(offset), static_cast<VkDeviceSize>(size), static_cast<VkMemoryMapFlags>(flags), reinterpret_cast<void**>(static_cast<uintptr_t>(outData))));
}
extern "C" JNIEXPORT void JNICALL
Java_com_valoplay_flux_VulkanNative_vkUnmapMemory(JNIEnv*, jclass, jlong device, jlong memory) {
    vkUnmapMemory(reinterpret_cast<VkDevice>(static_cast<uintptr_t>(device)), vk4j::handle<VkDeviceMemory>(memory));
}
