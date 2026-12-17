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
