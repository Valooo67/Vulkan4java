package com.valoplay.flux;

import java.util.Arrays;

/**
 * Java-side helpers for querying Vulkan loader and physical-device extensions.
 *
 * <p>This class reports what the current loader/device exposes. It does not
 * enable extensions or decide which features an application should use.</p>
 */
public final class VulkanCapabilities {
    private static final int MAX_ENUMERATION_ATTEMPTS = 4;

    private VulkanCapabilities() {
        throw new AssertionError("No instances");
    }

    /** Returns the instance layer names exposed by the active Vulkan loader. */
    public static String[] getInstanceLayers() {
        return enumerate(new ExtensionEnumerator() {
            @Override
            public int enumerate(String[] output) {
                return VulkanNative.nativeEnumerateInstanceLayers(output);
            }
        });
    }

    /** Returns global instance extensions exposed by the active Vulkan loader. */
    public static String[] getInstanceExtensions() {
        return getInstanceExtensions(null);
    }

    /** Returns instance extensions exposed by a layer, or global ones when layerName is null. */
    public static String[] getInstanceExtensions(final String layerName) {
        validateLayerName(layerName);
        return enumerate(new ExtensionEnumerator() {
            @Override
            public int enumerate(String[] output) {
                return layerName == null
                        ? VulkanNative.nativeEnumerateInstanceExtensions(output)
                        : VulkanNative.nativeEnumerateInstanceExtensionsForLayer(layerName, output);
            }
        });
    }

    /** Returns extensions exposed by the selected physical device. */
    public static String[] getDeviceExtensions(final long physicalDevice) {
        return getDeviceExtensions(physicalDevice, null);
    }

    /** Returns device extensions exposed by a layer, or global ones when layerName is null. */
    public static String[] getDeviceExtensions(final long physicalDevice, final String layerName) {
        if (physicalDevice == 0L) {
            throw new IllegalArgumentException("physicalDevice must be non-zero");
        }
        validateLayerName(layerName);
        return enumerate(new ExtensionEnumerator() {
            @Override
            public int enumerate(String[] output) {
                return layerName == null
                        ? VulkanNative.nativeEnumerateDeviceExtensions(physicalDevice, output)
                        : VulkanNative.nativeEnumerateDeviceExtensionsForLayer(
                                physicalDevice, layerName, output);
            }
        });
    }

    private static void validateLayerName(String layerName) {
        if (layerName != null && layerName.length() == 0) {
            throw new IllegalArgumentException("layerName must not be empty");
        }
    }

    private static String[] enumerate(ExtensionEnumerator enumerator) {
        int count = enumerator.enumerate(null);
        if (count < 0) {
            throw new VulkanEnumerationException("Vulkan extension enumeration failed", count);
        }
        for (int attempt = 0; attempt < MAX_ENUMERATION_ATTEMPTS; attempt++) {
            String[] names = new String[count];
            int actual = enumerator.enumerate(names);
            if (actual < 0) {
                throw new VulkanEnumerationException("Vulkan extension enumeration failed", actual);
            }
            if (actual <= names.length) {
                return actual == names.length ? names : Arrays.copyOf(names, actual);
            }
            count = actual;
        }
        throw new VulkanEnumerationException(
                "Vulkan extension list changed during repeated enumeration", -1);
    }

    private interface ExtensionEnumerator {
        int enumerate(String[] output);
    }

    /** Runtime exception retaining the native VkResult or enumeration error. */
    public static final class VulkanEnumerationException extends RuntimeException {
        private static final long serialVersionUID = 1L;
        private final int result;

        VulkanEnumerationException(String message, int result) {
            super(message + " (result/count=" + result + ")");
            this.result = result;
        }

        public int getResult() {
            return result;
        }
    }
}
