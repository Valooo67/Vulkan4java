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


    // Images and image views.
    public static native int vkCreateImage(long device, long createInfo, long allocator, long outImage);
    public static native void vkDestroyImage(long device, long image, long allocator);
    public static native void vkGetImageMemoryRequirements(long device, long image, long requirements);
    public static native int vkBindImageMemory(long device, long image, long memory, long memoryOffset);
    public static native int vkCreateImageView(long device, long createInfo, long allocator, long outView);
    public static native void vkDestroyImageView(long device, long imageView, long allocator);
    public static native void vkGetImageSubresourceLayout(long device, long image, long subresource, long layout);

    // Command pools and command buffers.
    public static native int vkCreateCommandPool(long device, long createInfo, long allocator, long outPool);
    public static native void vkDestroyCommandPool(long device, long pool, long allocator);
    public static native int vkResetCommandPool(long device, long pool, int flags);
    public static native int vkAllocateCommandBuffers(long device, long allocateInfo, long outBuffers);
    public static native void vkFreeCommandBuffers(long device, long pool, int count, long buffers);
    public static native int vkBeginCommandBuffer(long commandBuffer, long beginInfo);
    public static native int vkEndCommandBuffer(long commandBuffer);
    public static native int vkResetCommandBuffer(long commandBuffer, int flags);

    // Queue synchronization and fences/semaphores.
    public static native int vkQueueSubmit(long queue, int submitCount, long submits, long fence);
    public static native int vkQueueWaitIdle(long queue);
    public static native int vkDeviceWaitIdle(long device);
    public static native int vkCreateFence(long device, long createInfo, long allocator, long outFence);
    public static native void vkDestroyFence(long device, long fence, long allocator);
    public static native int vkWaitForFences(long device, int fenceCount, long fences, int waitAll, long timeout);
    public static native int vkResetFences(long device, int fenceCount, long fences);
    public static native int vkCreateSemaphore(long device, long createInfo, long allocator, long outSemaphore);
    public static native void vkDestroySemaphore(long device, long semaphore, long allocator);

    // Recorded graphics, compute, transfer, and synchronization commands.
    public static native void vkCmdBindPipeline(long commandBuffer, int bindPoint, long pipeline);
    public static native void vkCmdDraw(long commandBuffer, int vertexCount, int instanceCount, int firstVertex, int firstInstance);
    public static native void vkCmdDrawIndexed(long commandBuffer, int indexCount, int instanceCount, int firstIndex, int vertexOffset, int firstInstance);
    public static native void vkCmdDispatch(long commandBuffer, int groupCountX, int groupCountY, int groupCountZ);
    public static native void vkCmdCopyBuffer(long commandBuffer, long srcBuffer, long dstBuffer, int regionCount, long regions);
    public static native void vkCmdPipelineBarrier(long commandBuffer, int srcStageMask, int dstStageMask, int dependencyFlags, int memoryBarrierCount, long memoryBarriers, int bufferBarrierCount, long bufferBarriers, int imageBarrierCount, long imageBarriers);
    public static native void vkCmdCopyImage(long commandBuffer, long srcImage, int srcLayout, long dstImage, int dstLayout, int regionCount, long regions);
    public static native void vkCmdCopyBufferToImage(long commandBuffer, long srcBuffer, long dstImage, int dstLayout, int regionCount, long regions);
    public static native void vkCmdCopyImageToBuffer(long commandBuffer, long srcImage, int srcLayout, long dstBuffer, int regionCount, long regions);

    // Samplers.
    public static native int vkCreateSampler(long device, long createInfo, long allocator, long outSampler);
    public static native void vkDestroySampler(long device, long sampler, long allocator);

    // Physical-device capability queries and mapped-memory cache maintenance.
    public static native void vkGetPhysicalDeviceMemoryProperties(long physicalDevice, long properties);
    public static native void vkGetPhysicalDeviceQueueFamilyProperties(long physicalDevice, long count, long properties);
    public static native int vkFlushMappedMemoryRanges(long device, int rangeCount, long ranges);
    public static native int vkInvalidateMappedMemoryRanges(long device, int rangeCount, long ranges);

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
