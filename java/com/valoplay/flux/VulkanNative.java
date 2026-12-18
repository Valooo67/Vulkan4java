package com.valoplay.flux;

/**
 * Low-level entry point to the Android Vulkan loader.
 *
 * <p>This class deliberately exposes native Vulkan values rather than
 * introducing a rendering abstraction. The generated binding will expand
 * this API while preserving Vulkan's naming and semantics.</p>
 */
public final class VulkanNative {
    /** Bit pattern for Vulkan UINT64_MAX and VK_WHOLE_SIZE. */
    public static final long VK_WHOLE_SIZE = -1L;
    /** Bit pattern for an infinite Vulkan timeout. */
    public static final long VK_TIMEOUT_INFINITE = -1L;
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

    /** Enumerates device extension names for a physical device. */
    public static native int nativeEnumerateDeviceExtensions(long physicalDevice, String[] output);
    /** Enumerates instance layer names exposed by the Vulkan loader. */
    public static native int nativeEnumerateInstanceLayers(String[] output);

    /** Enumerates instance extensions exposed by a named layer. */
    public static native int nativeEnumerateInstanceExtensionsForLayer(String layerName, String[] output);

    /** Enumerates device extensions exposed by a named layer. */
    public static native int nativeEnumerateDeviceExtensionsForLayer(long physicalDevice, String layerName, String[] output);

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


    // Descriptor layouts, pools, sets, and updates.
    public static native int vkCreateDescriptorSetLayout(long device, long createInfo, long allocator, long outLayout);
    public static native void vkDestroyDescriptorSetLayout(long device, long layout, long allocator);
    public static native int vkCreateDescriptorPool(long device, long createInfo, long allocator, long outPool);
    public static native void vkDestroyDescriptorPool(long device, long pool, long allocator);
    public static native int vkResetDescriptorPool(long device, long pool, int flags);
    public static native int vkAllocateDescriptorSets(long device, long allocateInfo, long outSets);
    public static native int vkFreeDescriptorSets(long device, long pool, int setCount, long sets);
    public static native void vkUpdateDescriptorSets(long device, int writeCount, long writes, int copyCount, long copies);

    // Pipeline layouts, shader modules, and pipeline caches.
    public static native int vkCreatePipelineLayout(long device, long createInfo, long allocator, long outLayout);
    public static native void vkDestroyPipelineLayout(long device, long layout, long allocator);
    public static native int vkCreateShaderModule(long device, long createInfo, long allocator, long outShaderModule);
    public static native void vkDestroyShaderModule(long device, long shaderModule, long allocator);
    public static native int vkCreatePipelineCache(long device, long createInfo, long allocator, long outCache);
    public static native void vkDestroyPipelineCache(long device, long cache, long allocator);
    public static native int vkGetPipelineCacheData(long device, long cache, long dataSize, long data);
    public static native int vkMergePipelineCaches(long device, long dstCache, int srcCacheCount, long srcCaches);
    public static native int vkCreateGraphicsPipelines(long device, long cache, int createInfoCount, long createInfos, long allocator, long outPipelines);
    public static native int vkCreateComputePipelines(long device, long cache, int createInfoCount, long createInfos, long allocator, long outPipelines);
    public static native void vkDestroyPipeline(long device, long pipeline, long allocator);

    // Render passes and framebuffers.
    public static native int vkCreateRenderPass(long device, long createInfo, long allocator, long outRenderPass);
    public static native void vkDestroyRenderPass(long device, long renderPass, long allocator);
    public static native int vkCreateFramebuffer(long device, long createInfo, long allocator, long outFramebuffer);
    public static native void vkDestroyFramebuffer(long device, long framebuffer, long allocator);

    // Command-buffer resource binding and render-pass recording.
    public static native void vkCmdBindDescriptorSets(long commandBuffer, int bindPoint, long layout, int firstSet, int setCount, long sets, int dynamicOffsetCount, long dynamicOffsets);
    public static native void vkCmdSetViewport(long commandBuffer, int firstViewport, int viewportCount, long viewports);
    public static native void vkCmdSetScissor(long commandBuffer, int firstScissor, int scissorCount, long scissors);
    public static native void vkCmdBindVertexBuffers(long commandBuffer, int firstBinding, int bindingCount, long buffers, long offsets);
    public static native void vkCmdBindIndexBuffer(long commandBuffer, long buffer, long offset, int indexType);
    public static native void vkCmdPushConstants(long commandBuffer, long layout, int stageFlags, int offset, int size, long values);
    public static native void vkCmdBeginRenderPass(long commandBuffer, long beginInfo, int contents);
    public static native void vkCmdNextSubpass(long commandBuffer, int contents);
    public static native void vkCmdEndRenderPass(long commandBuffer);


    // Query pools and GPU timestamp/result collection.
    public static native int vkCreateQueryPool(long device, long createInfo, long allocator, long outQueryPool);
    public static native void vkDestroyQueryPool(long device, long queryPool, long allocator);
    public static native int vkGetQueryPoolResults(long device, long queryPool, int firstQuery, int queryCount, long dataSize, long data, long stride, int flags);
    public static native void vkCmdResetQueryPool(long commandBuffer, long queryPool, int firstQuery, int queryCount);
    public static native void vkCmdBeginQuery(long commandBuffer, long queryPool, int query, int flags);
    public static native void vkCmdEndQuery(long commandBuffer, long queryPool, int query);
    public static native void vkCmdWriteTimestamp(long commandBuffer, int pipelineStage, long queryPool, int query);
    public static native void vkCmdCopyQueryPoolResults(long commandBuffer, long queryPool, int firstQuery, int queryCount, long dstBuffer, long dstOffset, long stride, int flags);


    // Vulkan command batch 1: vkGetPhysicalDeviceFeatures, vkGetPhysicalDeviceFormatProperties, vkGetPhysicalDeviceImageFormatProperties, vkGetPhysicalDeviceSparseImageFormatProperties, vkGetPhysicalDeviceProperties2.
    public static native void vkGetPhysicalDeviceFeatures(long physicalDevice, long features);
    public static native void vkGetPhysicalDeviceFormatProperties(long physicalDevice, int format, long properties);
    public static native int vkGetPhysicalDeviceImageFormatProperties(long physicalDevice, int format, int imageType, int tiling, int usage, int flags, long properties);
    public static native void vkGetPhysicalDeviceSparseImageFormatProperties(long physicalDevice, int format, int imageType, int samples, int usage, int tiling, long propertyCount, long properties);
    public static native int vkGetFenceStatus(long device, long fence);


    // Vulkan command batch 2: vkCreateEvent, vkDestroyEvent, vkGetEventStatus, vkSetEvent, vkResetEvent.
    public static native int vkCreateEvent(long device, long createInfo, long allocator, long outEvent);
    public static native void vkDestroyEvent(long device, long event, long allocator);
    public static native int vkGetEventStatus(long device, long event);
    public static native int vkSetEvent(long device, long event);
    public static native int vkResetEvent(long device, long event);


    // Vulkan command batch 3: vkCreateBufferView, vkDestroyBufferView, vkGetDeviceMemoryCommitment, vkGetImageSparseMemoryRequirements, vkQueueBindSparse.
    public static native int vkCreateBufferView(long device, long createInfo, long allocator, long outView);
    public static native void vkDestroyBufferView(long device, long bufferView, long allocator);
    public static native void vkGetDeviceMemoryCommitment(long device, long memory, long committedMemoryInBytes);
    public static native void vkGetImageSparseMemoryRequirements(long device, long image, long requirementCount, long requirements);
    public static native int vkQueueBindSparse(long queue, int bindInfoCount, long bindInfos, long fence);


    // Vulkan command batch 4: swapchain presentation.
    public static native int vkCreateSwapchainKHR(long device, long createInfo, long allocator, long outSwapchain);
    public static native void vkDestroySwapchainKHR(long device, long swapchain, long allocator);
    public static native int vkGetSwapchainImagesKHR(long device, long swapchain, long imageCount, long images);
    public static native int vkAcquireNextImageKHR(long device, long swapchain, long timeout, long semaphore, long fence, long imageIndex);
    public static native int vkQueuePresentKHR(long queue, long presentInfo);


    // Vulkan command batch 5: surface capability queries.
    public static native void vkDestroySurfaceKHR(long instance, long surface, long allocator);
    public static native int vkGetPhysicalDeviceSurfaceSupportKHR(long physicalDevice, int queueFamilyIndex, long surface, long supported);
    public static native int vkGetPhysicalDeviceSurfaceCapabilitiesKHR(long physicalDevice, long surface, long capabilities);
    public static native int vkGetPhysicalDeviceSurfaceFormatsKHR(long physicalDevice, long surface, long formatCount, long formats);
    public static native int vkGetPhysicalDeviceSurfacePresentModesKHR(long physicalDevice, long surface, long presentModeCount, long presentModes);


    // Vulkan command batch 6: image clear and transfer operations.
    public static native void vkCmdClearColorImage(long commandBuffer, long image, int imageLayout, long color, int rangeCount, long ranges);
    public static native void vkCmdClearDepthStencilImage(long commandBuffer, long image, int imageLayout, long depthStencil, int rangeCount, long ranges);
    public static native void vkCmdBlitImage(long commandBuffer, long srcImage, int srcLayout, long dstImage, int dstLayout, int regionCount, long regions, int filter);
    public static native void vkCmdResolveImage(long commandBuffer, long srcImage, int srcLayout, long dstImage, int dstLayout, int regionCount, long regions);
    public static native void vkCmdFillBuffer(long commandBuffer, long dstBuffer, long dstOffset, long size, int data);


    // Vulkan command batch 7: dynamic state and attachment updates.
    public static native void vkCmdUpdateBuffer(long commandBuffer, long dstBuffer, long dstOffset, long dataSize, long data);
    public static native void vkCmdClearAttachments(long commandBuffer, int attachmentCount, long attachments, int rectCount, long rects);
    public static native void vkCmdSetBlendConstants(long commandBuffer, long blendConstants);
    public static native void vkCmdSetDepthBias(long commandBuffer, float constantFactor, float clamp, float slopeFactor);
    public static native void vkCmdSetLineWidth(long commandBuffer, float lineWidth);


    // Vulkan command batch 8: stencil, depth and indirect draw state.
    public static native void vkCmdSetDepthBounds(long commandBuffer, float minDepthBounds, float maxDepthBounds);
    public static native void vkCmdSetStencilCompareMask(long commandBuffer, int faceMask, int compareMask);
    public static native void vkCmdSetStencilWriteMask(long commandBuffer, int faceMask, int writeMask);
    public static native void vkCmdSetStencilReference(long commandBuffer, int faceMask, int reference);
    public static native void vkCmdDrawIndirect(long commandBuffer, long buffer, long offset, int drawCount, int stride);


    // Vulkan command batch 9: indirect dispatch and event synchronization.
    public static native void vkCmdDispatchIndirect(long commandBuffer, long buffer, long offset);
    public static native void vkCmdDrawIndexedIndirect(long commandBuffer, long buffer, long offset, int drawCount, int stride);
    public static native void vkCmdSetEvent(long commandBuffer, long event, int stageMask);
    public static native void vkCmdResetEvent(long commandBuffer, long event, int stageMask);
    public static native void vkCmdWaitEvents(long commandBuffer, int eventCount, long events, int srcStageMask, int dstStageMask, int memoryBarrierCount, long memoryBarriers, int bufferBarrierCount, long bufferBarriers, int imageBarrierCount, long imageBarriers);



    // Vulkan command batch 14: layer enumeration and secondary command buffers.
    public static native int vkEnumerateInstanceLayerProperties(long propertyCount, long properties);
    public static native int vkEnumerateDeviceLayerProperties(long physicalDevice, long propertyCount, long properties);
    public static native int vkEnumerateDeviceExtensionProperties(long physicalDevice, long layerName, long propertyCount, long properties);
    public static native void vkGetRenderAreaGranularity(long device, long renderPass, long granularity);
    public static native void vkCmdExecuteCommands(long commandBuffer, int commandBufferCount, long commandBuffers);


    // Vulkan command batch 15: dispatch-address Vulkan 1.1 physical-device queries.
    public static native void vkGetPhysicalDeviceProperties2(long functionAddress, long physicalDevice, long properties);
    public static native void vkGetPhysicalDeviceFeatures2(long functionAddress, long physicalDevice, long features);
    public static native void vkGetPhysicalDeviceMemoryProperties2(long functionAddress, long physicalDevice, long memoryProperties);
    public static native void vkGetPhysicalDeviceQueueFamilyProperties2(long functionAddress, long physicalDevice, long propertyCount, long properties);
    public static native void vkGetPhysicalDeviceFormatProperties2(long functionAddress, long physicalDevice, int format, long properties);


    // Vulkan command batch 16: dispatch-based Vulkan 1.1 device and memory operations.
    public static native void vkGetDeviceQueue2(long functionAddress, long device, long queueInfo, long outQueue);
    public static native int vkBindBufferMemory2(long functionAddress, long device, int bindInfoCount, long bindInfos);
    public static native int vkBindImageMemory2(long functionAddress, long device, int bindInfoCount, long bindInfos);
    public static native void vkGetBufferMemoryRequirements2(long functionAddress, long device, long info, long requirements);
    public static native void vkGetImageMemoryRequirements2(long functionAddress, long device, long info, long requirements);


    // Vulkan command batch 17: Vulkan 1.2 timeline semaphores and buffer device addresses.
    public static native int vkGetSemaphoreCounterValue(long functionAddress, long device, long semaphore, long value);
    public static native int vkWaitSemaphores(long functionAddress, long device, long waitInfo, long timeout);
    public static native int vkSignalSemaphore(long functionAddress, long device, long signalInfo);
    public static native long vkGetBufferDeviceAddress(long functionAddress, long device, long info);
    public static native long vkGetBufferOpaqueCaptureAddress(long functionAddress, long device, long info);


    // Vulkan command batch 18: Vulkan 1.3 synchronization2 and dynamic rendering.
    public static native void vkCmdPipelineBarrier2(long functionAddress, long commandBuffer, long dependencyInfo);
    public static native int vkQueueSubmit2(long functionAddress, long queue, int submitCount, long submits, long fence);
    public static native void vkCmdBeginRendering(long functionAddress, long commandBuffer, long renderingInfo);
    public static native void vkCmdEndRendering(long functionAddress, long commandBuffer);
    public static native void vkGetDeviceBufferMemoryRequirements(long functionAddress, long device, long info, long requirements);


    // Vulkan command batch 19: KHR ray-tracing acceleration structures.
    public static native int vkCreateAccelerationStructureKHR(long functionAddress, long device, long createInfo, long allocator, long outAccelerationStructure);
    public static native void vkDestroyAccelerationStructureKHR(long functionAddress, long device, long accelerationStructure, long allocator);
    public static native void vkGetAccelerationStructureBuildSizesKHR(long functionAddress, long device, int buildType, long buildInfo, long maxPrimitiveCounts, long sizeInfo);
    public static native void vkCmdBuildAccelerationStructuresKHR(long functionAddress, long commandBuffer, int infoCount, long infos, long buildRangeInfos);
    public static native long vkGetAccelerationStructureDeviceAddressKHR(long functionAddress, long device, long addressInfo);


    // Vulkan command batch 20: KHR ray-tracing pipeline and dispatch commands.
    public static native int vkCreateRayTracingPipelinesKHR(long functionAddress, long device, long deferredOperation, long pipelineCache, int createInfoCount, long createInfos, long allocator, long outPipelines);
    public static native int vkGetRayTracingShaderGroupHandlesKHR(long functionAddress, long device, long pipeline, int firstGroup, int groupCount, long dataSize, long data);
    public static native void vkCmdTraceRaysKHR(long functionAddress, long commandBuffer, long raygenRegion, long missRegion, long hitRegion, long callableRegion, int width, int height, int depth);
    public static native void vkCmdTraceRaysIndirectKHR(long functionAddress, long commandBuffer, long raygenRegion, long missRegion, long hitRegion, long callableRegion, long indirectDeviceAddress);
    public static native int vkGetRayTracingCaptureReplayShaderGroupHandlesKHR(long functionAddress, long device, long pipeline, int firstGroup, int groupCount, long dataSize, long data);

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
