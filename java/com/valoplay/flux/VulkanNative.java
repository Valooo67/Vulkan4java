package com.valoplay.flux;

/**
 * Low-level entry point to the Android Vulkan loader.
 *
 * <p>This class deliberately exposes native Vulkan values rather than
 * introducing a rendering abstraction. The generated binding will expand
 * this API while preserving Vulkan's naming and semantics.</p>
 */
public final class VulkanNative {
    static {
        System.loadLibrary("Vulkan4java");
    }

    private VulkanNative() {
        throw new AssertionError("No instances");
    }

    /** Returns the Vulkan instance version supported by the system loader. */
    public static native int nativeGetInstanceVersion();

    /**
     * Enumerates instance extension names.
     *
     * @param output destination array, or null to query the required count
     * @return extension count, or a negative VkResult on failure
     */
    public static native int nativeEnumerateInstanceExtensions(String[] output);

    /** Resolves a global or instance-level Vulkan command address. */
    public static native long nativeGetInstanceProcAddr(long instance, String commandName);

    /** Resolves a device-level Vulkan command address. */
    public static native long nativeGetDeviceProcAddr(long device, String commandName);

    // Core Vulkan object lifecycle. All struct and output parameters are native
    // addresses; allocate correctly sized/aligned memory with the native memory API.
    public static native int vkCreateInstance(long createInfo, long allocator, long outInstance);
    public static native void vkDestroyInstance(long instance, long allocator);
    public static native int vkEnumeratePhysicalDevices(long instance, long count, long physicalDevices);
    public static native void vkGetPhysicalDeviceProperties(long physicalDevice, long properties);
    public static native int vkCreateDevice(long physicalDevice, long createInfo, long allocator, long outDevice);
    public static native void vkDestroyDevice(long device, long allocator);
    public static native void vkGetDeviceQueue(long device, int queueFamilyIndex, int queueIndex, long outQueue);

    // Buffer and device-memory operations (native addresses for Vulkan structs/outputs).
    public static native int vkCreateBuffer(long device, long createInfo, long allocator, long outBuffer);
    public static native void vkDestroyBuffer(long device, long buffer, long allocator);
    public static native void vkGetBufferMemoryRequirements(long device, long buffer, long requirements);
    public static native int vkAllocateMemory(long device, long allocateInfo, long allocator, long outMemory);
    public static native void vkFreeMemory(long device, long memory, long allocator);
    public static native int vkBindBufferMemory(long device, long buffer, long memory, long memoryOffset);
    public static native int vkMapMemory(long device, long memory, long offset, long size, int flags, long outData);
    public static native void vkUnmapMemory(long device, long memory);

    /** Returns VK_HEADER_VERSION from the NDK Vulkan headers used to build the library. */
    public static native int nativeGetHeaderVersion();

    public static int versionMajor(int version) {
        return (version >>> 22) & 0x7F;
    }

    public static int versionMinor(int version) {
        return (version >>> 12) & 0x3FF;
    }

    public static int versionPatch(int version) {
        return version & 0xFFF;
    }
}
