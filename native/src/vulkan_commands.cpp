#include <jni.h>
#include <vulkan/vulkan.h>
#include "vulkan4java/jni_handles.hpp"
#include <cstdint>
#include <cmath>

#define H(T, v) vk4j::handle<T>(v)
#define P(T, v) vk4j::address<T>(v)
#define R(v) vk4j::require(env, v, #v)
#define N(v) vk4j::require_non_negative(env, v, #v)
#define Q(v) vk4j::require_non_negative_long(env, v, #v)
#define VK4J_RESULT(name, params, valid, call) \
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_##name params { \
    if (!(valid)) return VK_ERROR_INITIALIZATION_FAILED; \
    return static_cast<jint>(call); \
}
#define VK4J_VOID(name, params, valid, call) \
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_##name params { \
    if (!(valid)) return; \
    call; \
}

VK4J_RESULT(vkCreateImage, (JNIEnv* env, jclass, jlong device, jlong ci, jlong allocator, jlong out),
    (R(device) && R(ci) && R(out)),
    vkCreateImage(H(VkDevice,device), P(const VkImageCreateInfo,ci), P(const VkAllocationCallbacks,allocator), P(VkImage,out)))
VK4J_VOID(vkDestroyImage, (JNIEnv* env, jclass, jlong device, jlong image, jlong allocator),
    (R(device) && R(image)),
    vkDestroyImage(H(VkDevice,device), H(VkImage,image), P(const VkAllocationCallbacks,allocator)))
VK4J_VOID(vkGetImageMemoryRequirements, (JNIEnv* env, jclass, jlong device, jlong image, jlong req),
    (R(device) && R(image) && R(req)),
    vkGetImageMemoryRequirements(H(VkDevice,device), H(VkImage,image), P(VkMemoryRequirements,req)))
VK4J_RESULT(vkBindImageMemory, (JNIEnv* env, jclass, jlong device, jlong image, jlong memory, jlong offset),
    (R(device) && R(image) && R(memory) && Q(offset)),
    vkBindImageMemory(H(VkDevice,device), H(VkImage,image), H(VkDeviceMemory,memory), static_cast<VkDeviceSize>(offset)))
VK4J_RESULT(vkCreateImageView, (JNIEnv* env, jclass, jlong device, jlong ci, jlong allocator, jlong out),
    (R(device) && R(ci) && R(out)),
    vkCreateImageView(H(VkDevice,device), P(const VkImageViewCreateInfo,ci), P(const VkAllocationCallbacks,allocator), P(VkImageView,out)))
VK4J_VOID(vkDestroyImageView, (JNIEnv* env, jclass, jlong device, jlong view, jlong allocator),
    (R(device) && R(view)),
    vkDestroyImageView(H(VkDevice,device), H(VkImageView,view), P(const VkAllocationCallbacks,allocator)))
VK4J_VOID(vkGetImageSubresourceLayout, (JNIEnv* env, jclass, jlong device, jlong image, jlong sub, jlong layout),
    (R(device) && R(image) && R(sub) && R(layout)),
    vkGetImageSubresourceLayout(H(VkDevice,device), H(VkImage,image), P(const VkImageSubresource,sub), P(VkSubresourceLayout,layout)))

VK4J_RESULT(vkCreateCommandPool, (JNIEnv* env, jclass, jlong device, jlong ci, jlong allocator, jlong out),
    (R(device) && R(ci) && R(out)),
    vkCreateCommandPool(H(VkDevice,device), P(const VkCommandPoolCreateInfo,ci), P(const VkAllocationCallbacks,allocator), P(VkCommandPool,out)))
VK4J_VOID(vkDestroyCommandPool, (JNIEnv* env, jclass, jlong device, jlong pool, jlong allocator),
    (R(device) && R(pool)),
    vkDestroyCommandPool(H(VkDevice,device), H(VkCommandPool,pool), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkResetCommandPool, (JNIEnv* env, jclass, jlong device, jlong pool, jint flags),
    (R(device) && R(pool)),
    vkResetCommandPool(H(VkDevice,device), H(VkCommandPool,pool), static_cast<VkCommandPoolResetFlags>(flags)))
VK4J_RESULT(vkAllocateCommandBuffers, (JNIEnv* env, jclass, jlong device, jlong info, jlong out),
    (R(device) && R(info) && R(out)),
    vkAllocateCommandBuffers(H(VkDevice,device), P(const VkCommandBufferAllocateInfo,info), P(VkCommandBuffer,out)))
VK4J_VOID(vkFreeCommandBuffers, (JNIEnv* env, jclass, jlong device, jlong pool, jint count, jlong buffers),
    (R(device) && R(pool) && (N(count) && (count == 0 || R(buffers)))),
    vkFreeCommandBuffers(H(VkDevice,device), H(VkCommandPool,pool), static_cast<uint32_t>(count), P(const VkCommandBuffer,buffers)))
VK4J_RESULT(vkBeginCommandBuffer, (JNIEnv* env, jclass, jlong cb, jlong info),
    (R(cb) && R(info)),
    vkBeginCommandBuffer(H(VkCommandBuffer,cb), P(const VkCommandBufferBeginInfo,info)))
VK4J_RESULT(vkEndCommandBuffer, (JNIEnv* env, jclass, jlong cb),
    (R(cb)),
    vkEndCommandBuffer(H(VkCommandBuffer,cb)))
VK4J_RESULT(vkResetCommandBuffer, (JNIEnv* env, jclass, jlong cb, jint flags),
    (R(cb)),
    vkResetCommandBuffer(H(VkCommandBuffer,cb), static_cast<VkCommandBufferResetFlags>(flags)))

VK4J_RESULT(vkQueueSubmit, (JNIEnv* env, jclass, jlong queue, jint count, jlong submits, jlong fence),
    (R(queue) && (N(count) && (count == 0 || R(submits)))),
    vkQueueSubmit(H(VkQueue,queue), static_cast<uint32_t>(count), P(const VkSubmitInfo,submits), H(VkFence,fence)))
VK4J_RESULT(vkQueueWaitIdle, (JNIEnv* env, jclass, jlong queue),
    (R(queue)),
    vkQueueWaitIdle(H(VkQueue,queue)))
VK4J_RESULT(vkDeviceWaitIdle, (JNIEnv* env, jclass, jlong device),
    (R(device)),
    vkDeviceWaitIdle(H(VkDevice,device)))
VK4J_RESULT(vkCreateFence, (JNIEnv* env, jclass, jlong device, jlong ci, jlong allocator, jlong out),
    (R(device) && R(ci) && R(out)),
    vkCreateFence(H(VkDevice,device), P(const VkFenceCreateInfo,ci), P(const VkAllocationCallbacks,allocator), P(VkFence,out)))
VK4J_VOID(vkDestroyFence, (JNIEnv* env, jclass, jlong device, jlong fence, jlong allocator),
    (R(device) && R(fence)),
    vkDestroyFence(H(VkDevice,device), H(VkFence,fence), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkWaitForFences, (JNIEnv* env, jclass, jlong device, jint count, jlong fences, jint waitAll, jlong timeout),
    (R(device) && N(count) && count > 0 && R(fences) && (timeout >= 0 || timeout == -1)),
    vkWaitForFences(H(VkDevice,device), static_cast<uint32_t>(count), P(const VkFence,fences), static_cast<VkBool32>(waitAll), static_cast<uint64_t>(timeout)))
VK4J_RESULT(vkResetFences, (JNIEnv* env, jclass, jlong device, jint count, jlong fences),
    (R(device) && (N(count) && (count == 0 || R(fences)))),
    vkResetFences(H(VkDevice,device), static_cast<uint32_t>(count), P(const VkFence,fences)))
VK4J_RESULT(vkCreateSemaphore, (JNIEnv* env, jclass, jlong device, jlong ci, jlong allocator, jlong out),
    (R(device) && R(ci) && R(out)),
    vkCreateSemaphore(H(VkDevice,device), P(const VkSemaphoreCreateInfo,ci), P(const VkAllocationCallbacks,allocator), P(VkSemaphore,out)))
VK4J_VOID(vkDestroySemaphore, (JNIEnv* env, jclass, jlong device, jlong sem, jlong allocator),
    (R(device) && R(sem)),
    vkDestroySemaphore(H(VkDevice,device), H(VkSemaphore,sem), P(const VkAllocationCallbacks,allocator)))

VK4J_VOID(vkCmdBindPipeline, (JNIEnv* env, jclass, jlong cb, jint point, jlong pipeline),
    (R(cb) && R(pipeline)),
    vkCmdBindPipeline(H(VkCommandBuffer,cb), static_cast<VkPipelineBindPoint>(point), H(VkPipeline,pipeline)))
VK4J_VOID(vkCmdDraw, (JNIEnv* env, jclass, jlong cb, jint vc, jint ic, jint fv, jint fi),
    (R(cb) && N(vc) && N(ic) && N(fv) && N(fi)),
    vkCmdDraw(H(VkCommandBuffer,cb), static_cast<uint32_t>(vc), static_cast<uint32_t>(ic), static_cast<uint32_t>(fv), static_cast<uint32_t>(fi)))
VK4J_VOID(vkCmdDrawIndexed, (JNIEnv* env, jclass, jlong cb, jint ic, jint inst, jint first, jint vo, jint fi),
    (R(cb) && N(ic) && N(inst) && N(first) && N(fi)),
    vkCmdDrawIndexed(H(VkCommandBuffer,cb), static_cast<uint32_t>(ic), static_cast<uint32_t>(inst), static_cast<uint32_t>(first), static_cast<int32_t>(vo), static_cast<uint32_t>(fi)))
VK4J_VOID(vkCmdDispatch, (JNIEnv* env, jclass, jlong cb, jint x, jint y, jint z),
    (R(cb) && N(x) && N(y) && N(z)),
    vkCmdDispatch(H(VkCommandBuffer,cb), static_cast<uint32_t>(x), static_cast<uint32_t>(y), static_cast<uint32_t>(z)))
VK4J_VOID(vkCmdCopyBuffer, (JNIEnv* env, jclass, jlong cb, jlong src, jlong dst, jint count, jlong regions),
    (R(cb) && R(src) && R(dst) && (N(count) && (count == 0 || R(regions)))),
    vkCmdCopyBuffer(H(VkCommandBuffer,cb), H(VkBuffer,src), H(VkBuffer,dst), static_cast<uint32_t>(count), P(const VkBufferCopy,regions)))
VK4J_VOID(vkCmdPipelineBarrier, (JNIEnv* env, jclass, jlong cb, jint src, jint dst, jint dep, jint mc, jlong mb, jint bc, jlong bb, jint ic, jlong ib),
    (R(cb) && (N(mc) && (mc == 0 || R(mb))) && (N(bc) && (bc == 0 || R(bb))) && (N(ic) && (ic == 0 || R(ib)))),
    vkCmdPipelineBarrier(H(VkCommandBuffer,cb), static_cast<VkPipelineStageFlags>(src), static_cast<VkPipelineStageFlags>(dst), static_cast<VkDependencyFlags>(dep), static_cast<uint32_t>(mc), P(const VkMemoryBarrier,mb), static_cast<uint32_t>(bc), P(const VkBufferMemoryBarrier,bb), static_cast<uint32_t>(ic), P(const VkImageMemoryBarrier,ib)))
VK4J_VOID(vkCmdCopyImage, (JNIEnv* env, jclass, jlong cb, jlong src, jint srcLayout, jlong dst, jint dstLayout, jint count, jlong regions),
    (R(cb) && R(src) && R(dst) && (N(count) && (count == 0 || R(regions)))),
    vkCmdCopyImage(H(VkCommandBuffer,cb), H(VkImage,src), static_cast<VkImageLayout>(srcLayout), H(VkImage,dst), static_cast<VkImageLayout>(dstLayout), static_cast<uint32_t>(count), P(const VkImageCopy,regions)))
VK4J_VOID(vkCmdCopyBufferToImage, (JNIEnv* env, jclass, jlong cb, jlong src, jlong dst, jint layout, jint count, jlong regions),
    (R(cb) && R(src) && R(dst) && (N(count) && (count == 0 || R(regions)))),
    vkCmdCopyBufferToImage(H(VkCommandBuffer,cb), H(VkBuffer,src), H(VkImage,dst), static_cast<VkImageLayout>(layout), static_cast<uint32_t>(count), P(const VkBufferImageCopy,regions)))
VK4J_VOID(vkCmdCopyImageToBuffer, (JNIEnv* env, jclass, jlong cb, jlong src, jint layout, jlong dst, jint count, jlong regions),
    (R(cb) && R(src) && R(dst) && (N(count) && (count == 0 || R(regions)))),
    vkCmdCopyImageToBuffer(H(VkCommandBuffer,cb), H(VkImage,src), static_cast<VkImageLayout>(layout), H(VkBuffer,dst), static_cast<uint32_t>(count), P(const VkBufferImageCopy,regions)))

VK4J_RESULT(vkCreateSampler, (JNIEnv* env, jclass, jlong device, jlong ci, jlong allocator, jlong out),
    (R(device) && R(ci) && R(out)),
    vkCreateSampler(H(VkDevice,device), P(const VkSamplerCreateInfo,ci), P(const VkAllocationCallbacks,allocator), P(VkSampler,out)))
VK4J_VOID(vkDestroySampler, (JNIEnv* env, jclass, jlong device, jlong sampler, jlong allocator),
    (R(device) && R(sampler)),
    vkDestroySampler(H(VkDevice,device), H(VkSampler,sampler), P(const VkAllocationCallbacks,allocator)))
VK4J_VOID(vkGetPhysicalDeviceMemoryProperties, (JNIEnv* env, jclass, jlong physical, jlong props),
    (R(physical) && R(props)),
    vkGetPhysicalDeviceMemoryProperties(H(VkPhysicalDevice,physical), P(VkPhysicalDeviceMemoryProperties,props)))
VK4J_VOID(vkGetPhysicalDeviceQueueFamilyProperties, (JNIEnv* env, jclass, jlong physical, jlong count, jlong props),
    (R(physical) && R(count)),
    vkGetPhysicalDeviceQueueFamilyProperties(H(VkPhysicalDevice,physical), P(uint32_t,count), P(VkQueueFamilyProperties,props)))
VK4J_RESULT(vkFlushMappedMemoryRanges, (JNIEnv* env, jclass, jlong device, jint count, jlong ranges),
    (R(device) && (N(count) && (count == 0 || R(ranges)))),
    vkFlushMappedMemoryRanges(H(VkDevice,device), static_cast<uint32_t>(count), P(const VkMappedMemoryRange,ranges)))
VK4J_RESULT(vkInvalidateMappedMemoryRanges, (JNIEnv* env, jclass, jlong device, jint count, jlong ranges),
    (R(device) && (N(count) && (count == 0 || R(ranges)))),
    vkInvalidateMappedMemoryRanges(H(VkDevice,device), static_cast<uint32_t>(count), P(const VkMappedMemoryRange,ranges)))


VK4J_RESULT(vkCreateDescriptorSetLayout, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreateDescriptorSetLayout(H(VkDevice,device), P(const VkDescriptorSetLayoutCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkDescriptorSetLayout,out)))
VK4J_VOID(vkDestroyDescriptorSetLayout, (JNIEnv* env, jclass, jlong device, jlong layout, jlong allocator),
    (R(device) && R(layout)),
    vkDestroyDescriptorSetLayout(H(VkDevice,device), H(VkDescriptorSetLayout,layout), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkCreateDescriptorPool, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreateDescriptorPool(H(VkDevice,device), P(const VkDescriptorPoolCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkDescriptorPool,out)))
VK4J_VOID(vkDestroyDescriptorPool, (JNIEnv* env, jclass, jlong device, jlong pool, jlong allocator),
    (R(device) && R(pool)),
    vkDestroyDescriptorPool(H(VkDevice,device), H(VkDescriptorPool,pool), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkResetDescriptorPool, (JNIEnv* env, jclass, jlong device, jlong pool, jint flags),
    (R(device) && R(pool)),
    vkResetDescriptorPool(H(VkDevice,device), H(VkDescriptorPool,pool), static_cast<VkDescriptorPoolResetFlags>(flags)))
VK4J_RESULT(vkAllocateDescriptorSets, (JNIEnv* env, jclass, jlong device, jlong info, jlong out),
    (R(device) && R(info) && R(out)),
    vkAllocateDescriptorSets(H(VkDevice,device), P(const VkDescriptorSetAllocateInfo,info), P(VkDescriptorSet,out)))
VK4J_RESULT(vkFreeDescriptorSets, (JNIEnv* env, jclass, jlong device, jlong pool, jint count, jlong sets),
    (R(device) && R(pool) && N(count) && (count == 0 || R(sets))),
    vkFreeDescriptorSets(H(VkDevice,device), H(VkDescriptorPool,pool), static_cast<uint32_t>(count), P(const VkDescriptorSet,sets)))
VK4J_VOID(vkUpdateDescriptorSets, (JNIEnv* env, jclass, jlong device, jint writeCount, jlong writes, jint copyCount, jlong copies),
    (R(device) && N(writeCount) && (writeCount == 0 || R(writes)) && N(copyCount) && (copyCount == 0 || R(copies))),
    vkUpdateDescriptorSets(H(VkDevice,device), static_cast<uint32_t>(writeCount), P(const VkWriteDescriptorSet,writes), static_cast<uint32_t>(copyCount), P(const VkCopyDescriptorSet,copies)))

VK4J_RESULT(vkCreatePipelineLayout, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreatePipelineLayout(H(VkDevice,device), P(const VkPipelineLayoutCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkPipelineLayout,out)))
VK4J_VOID(vkDestroyPipelineLayout, (JNIEnv* env, jclass, jlong device, jlong layout, jlong allocator),
    (R(device) && R(layout)),
    vkDestroyPipelineLayout(H(VkDevice,device), H(VkPipelineLayout,layout), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkCreateShaderModule, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreateShaderModule(H(VkDevice,device), P(const VkShaderModuleCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkShaderModule,out)))
VK4J_VOID(vkDestroyShaderModule, (JNIEnv* env, jclass, jlong device, jlong module, jlong allocator),
    (R(device) && R(module)),
    vkDestroyShaderModule(H(VkDevice,device), H(VkShaderModule,module), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkCreatePipelineCache, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreatePipelineCache(H(VkDevice,device), P(const VkPipelineCacheCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkPipelineCache,out)))
VK4J_VOID(vkDestroyPipelineCache, (JNIEnv* env, jclass, jlong device, jlong cache, jlong allocator),
    (R(device) && R(cache)),
    vkDestroyPipelineCache(H(VkDevice,device), H(VkPipelineCache,cache), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkGetPipelineCacheData, (JNIEnv* env, jclass, jlong device, jlong cache, jlong dataSize, jlong data),
    (R(device) && R(cache) && R(dataSize)),
    vkGetPipelineCacheData(H(VkDevice,device), H(VkPipelineCache,cache), P(size_t,dataSize), P(void,data)))
VK4J_RESULT(vkMergePipelineCaches, (JNIEnv* env, jclass, jlong device, jlong dstCache, jint count, jlong srcCaches),
    (R(device) && R(dstCache) && N(count) && (count == 0 || R(srcCaches))),
    vkMergePipelineCaches(H(VkDevice,device), H(VkPipelineCache,dstCache), static_cast<uint32_t>(count), P(const VkPipelineCache,srcCaches)))
VK4J_RESULT(vkCreateGraphicsPipelines, (JNIEnv* env, jclass, jlong device, jlong cache, jint count, jlong infos, jlong allocator, jlong out),
    (R(device) && N(count) && (count == 0 || (R(infos) && R(out)))),
    vkCreateGraphicsPipelines(H(VkDevice,device), H(VkPipelineCache,cache), static_cast<uint32_t>(count), P(const VkGraphicsPipelineCreateInfo,infos), P(const VkAllocationCallbacks,allocator), P(VkPipeline,out)))
VK4J_RESULT(vkCreateComputePipelines, (JNIEnv* env, jclass, jlong device, jlong cache, jint count, jlong infos, jlong allocator, jlong out),
    (R(device) && N(count) && (count == 0 || (R(infos) && R(out)))),
    vkCreateComputePipelines(H(VkDevice,device), H(VkPipelineCache,cache), static_cast<uint32_t>(count), P(const VkComputePipelineCreateInfo,infos), P(const VkAllocationCallbacks,allocator), P(VkPipeline,out)))
VK4J_VOID(vkDestroyPipeline, (JNIEnv* env, jclass, jlong device, jlong pipeline, jlong allocator),
    (R(device) && R(pipeline)),
    vkDestroyPipeline(H(VkDevice,device), H(VkPipeline,pipeline), P(const VkAllocationCallbacks,allocator)))

VK4J_RESULT(vkCreateRenderPass, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreateRenderPass(H(VkDevice,device), P(const VkRenderPassCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkRenderPass,out)))
VK4J_VOID(vkDestroyRenderPass, (JNIEnv* env, jclass, jlong device, jlong renderPass, jlong allocator),
    (R(device) && R(renderPass)),
    vkDestroyRenderPass(H(VkDevice,device), H(VkRenderPass,renderPass), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkCreateFramebuffer, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreateFramebuffer(H(VkDevice,device), P(const VkFramebufferCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkFramebuffer,out)))
VK4J_VOID(vkDestroyFramebuffer, (JNIEnv* env, jclass, jlong device, jlong framebuffer, jlong allocator),
    (R(device) && R(framebuffer)),
    vkDestroyFramebuffer(H(VkDevice,device), H(VkFramebuffer,framebuffer), P(const VkAllocationCallbacks,allocator)))

VK4J_VOID(vkCmdBindDescriptorSets, (JNIEnv* env, jclass, jlong commandBuffer, jint bindPoint, jlong layout, jint firstSet, jint setCount, jlong sets, jint dynamicOffsetCount, jlong dynamicOffsets),
    (R(commandBuffer) && R(layout) && N(firstSet) && N(setCount) && (setCount == 0 || R(sets)) && N(dynamicOffsetCount) && (dynamicOffsetCount == 0 || R(dynamicOffsets))),
    vkCmdBindDescriptorSets(H(VkCommandBuffer,commandBuffer), static_cast<VkPipelineBindPoint>(bindPoint), H(VkPipelineLayout,layout), static_cast<uint32_t>(firstSet), static_cast<uint32_t>(setCount), P(const VkDescriptorSet,sets), static_cast<uint32_t>(dynamicOffsetCount), P(const uint32_t,dynamicOffsets)))
VK4J_VOID(vkCmdSetViewport, (JNIEnv* env, jclass, jlong commandBuffer, jint firstViewport, jint count, jlong viewports),
    (R(commandBuffer) && N(firstViewport) && N(count) && (count == 0 || R(viewports))),
    vkCmdSetViewport(H(VkCommandBuffer,commandBuffer), static_cast<uint32_t>(firstViewport), static_cast<uint32_t>(count), P(const VkViewport,viewports)))
VK4J_VOID(vkCmdSetScissor, (JNIEnv* env, jclass, jlong commandBuffer, jint firstScissor, jint count, jlong scissors),
    (R(commandBuffer) && N(firstScissor) && N(count) && (count == 0 || R(scissors))),
    vkCmdSetScissor(H(VkCommandBuffer,commandBuffer), static_cast<uint32_t>(firstScissor), static_cast<uint32_t>(count), P(const VkRect2D,scissors)))
VK4J_VOID(vkCmdBindVertexBuffers, (JNIEnv* env, jclass, jlong commandBuffer, jint firstBinding, jint count, jlong buffers, jlong offsets),
    (R(commandBuffer) && N(firstBinding) && N(count) && (count == 0 || (R(buffers) && R(offsets)))),
    vkCmdBindVertexBuffers(H(VkCommandBuffer,commandBuffer), static_cast<uint32_t>(firstBinding), static_cast<uint32_t>(count), P(const VkBuffer,buffers), P(const VkDeviceSize,offsets)))
VK4J_VOID(vkCmdBindIndexBuffer, (JNIEnv* env, jclass, jlong commandBuffer, jlong buffer, jlong offset, jint indexType),
    (R(commandBuffer) && R(buffer) && Q(offset)),
    vkCmdBindIndexBuffer(H(VkCommandBuffer,commandBuffer), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset), static_cast<VkIndexType>(indexType)))
VK4J_VOID(vkCmdPushConstants, (JNIEnv* env, jclass, jlong commandBuffer, jlong layout, jint stages, jint offset, jint size, jlong values),
    (R(commandBuffer) && R(layout) && N(offset) && N(size) && R(values)),
    vkCmdPushConstants(H(VkCommandBuffer,commandBuffer), H(VkPipelineLayout,layout), static_cast<VkShaderStageFlags>(stages), static_cast<uint32_t>(offset), static_cast<uint32_t>(size), P(const void,values)))
VK4J_VOID(vkCmdBeginRenderPass, (JNIEnv* env, jclass, jlong commandBuffer, jlong beginInfo, jint contents),
    (R(commandBuffer) && R(beginInfo)),
    vkCmdBeginRenderPass(H(VkCommandBuffer,commandBuffer), P(const VkRenderPassBeginInfo,beginInfo), static_cast<VkSubpassContents>(contents)))
VK4J_VOID(vkCmdNextSubpass, (JNIEnv* env, jclass, jlong commandBuffer, jint contents),
    (R(commandBuffer)),
    vkCmdNextSubpass(H(VkCommandBuffer,commandBuffer), static_cast<VkSubpassContents>(contents)))
VK4J_VOID(vkCmdEndRenderPass, (JNIEnv* env, jclass, jlong commandBuffer),
    (R(commandBuffer)),
    vkCmdEndRenderPass(H(VkCommandBuffer,commandBuffer)))


VK4J_RESULT(vkCreateQueryPool, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out),
    (R(device) && R(info) && R(out)),
    vkCreateQueryPool(H(VkDevice,device), P(const VkQueryPoolCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkQueryPool,out)))
VK4J_VOID(vkDestroyQueryPool, (JNIEnv* env, jclass, jlong device, jlong pool, jlong allocator),
    (R(device) && R(pool)),
    vkDestroyQueryPool(H(VkDevice,device), H(VkQueryPool,pool), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkGetQueryPoolResults, (JNIEnv* env, jclass, jlong device, jlong pool, jint first, jint count, jlong dataSize, jlong data, jlong stride, jint flags),
    (R(device) && R(pool) && N(first) && N(count) && Q(dataSize) && Q(stride) && (dataSize == 0 || R(data))),
    vkGetQueryPoolResults(H(VkDevice,device), H(VkQueryPool,pool), static_cast<uint32_t>(first), static_cast<uint32_t>(count), static_cast<size_t>(dataSize), P(void,data), static_cast<VkDeviceSize>(stride), static_cast<VkQueryResultFlags>(flags)))
VK4J_VOID(vkCmdResetQueryPool, (JNIEnv* env, jclass, jlong cb, jlong pool, jint first, jint count),
    (R(cb) && R(pool) && N(first) && N(count)),
    vkCmdResetQueryPool(H(VkCommandBuffer,cb), H(VkQueryPool,pool), static_cast<uint32_t>(first), static_cast<uint32_t>(count)))
VK4J_VOID(vkCmdBeginQuery, (JNIEnv* env, jclass, jlong cb, jlong pool, jint query, jint flags),
    (R(cb) && R(pool) && N(query)),
    vkCmdBeginQuery(H(VkCommandBuffer,cb), H(VkQueryPool,pool), static_cast<uint32_t>(query), static_cast<VkQueryControlFlags>(flags)))
VK4J_VOID(vkCmdEndQuery, (JNIEnv* env, jclass, jlong cb, jlong pool, jint query),
    (R(cb) && R(pool) && N(query)),
    vkCmdEndQuery(H(VkCommandBuffer,cb), H(VkQueryPool,pool), static_cast<uint32_t>(query)))
VK4J_VOID(vkCmdWriteTimestamp, (JNIEnv* env, jclass, jlong cb, jint stage, jlong pool, jint query),
    (R(cb) && R(pool) && N(query)),
    vkCmdWriteTimestamp(H(VkCommandBuffer,cb), static_cast<VkPipelineStageFlagBits>(stage), H(VkQueryPool,pool), static_cast<uint32_t>(query)))
VK4J_VOID(vkCmdCopyQueryPoolResults, (JNIEnv* env, jclass, jlong cb, jlong pool, jint first, jint count, jlong buffer, jlong offset, jlong stride, jint flags),
    (R(cb) && R(pool) && N(first) && N(count) && R(buffer) && Q(offset) && Q(stride)),
    vkCmdCopyQueryPoolResults(H(VkCommandBuffer,cb), H(VkQueryPool,pool), static_cast<uint32_t>(first), static_cast<uint32_t>(count), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset), static_cast<VkDeviceSize>(stride), static_cast<VkQueryResultFlags>(flags)))


// Vulkan command batch 1.
VK4J_VOID(vkGetPhysicalDeviceFeatures, (JNIEnv* env, jclass, jlong physical, jlong features), (R(physical) && R(features)), vkGetPhysicalDeviceFeatures(H(VkPhysicalDevice,physical), P(VkPhysicalDeviceFeatures,features)))
VK4J_VOID(vkGetPhysicalDeviceFormatProperties, (JNIEnv* env, jclass, jlong physical, jint format, jlong properties), (R(physical) && R(properties)), vkGetPhysicalDeviceFormatProperties(H(VkPhysicalDevice,physical), static_cast<VkFormat>(format), P(VkFormatProperties,properties)))
VK4J_RESULT(vkGetPhysicalDeviceImageFormatProperties, (JNIEnv* env, jclass, jlong physical, jint format, jint type, jint tiling, jint usage, jint flags, jlong properties), (R(physical) && R(properties)), vkGetPhysicalDeviceImageFormatProperties(H(VkPhysicalDevice,physical), static_cast<VkFormat>(format), static_cast<VkImageType>(type), static_cast<VkImageTiling>(tiling), static_cast<VkImageUsageFlags>(usage), static_cast<VkImageCreateFlags>(flags), P(VkImageFormatProperties,properties)))
VK4J_VOID(vkGetPhysicalDeviceSparseImageFormatProperties, (JNIEnv* env, jclass, jlong physical, jint format, jint type, jint samples, jint usage, jint tiling, jlong count, jlong properties), (R(physical) && R(count)), vkGetPhysicalDeviceSparseImageFormatProperties(H(VkPhysicalDevice,physical), static_cast<VkFormat>(format), static_cast<VkImageType>(type), static_cast<VkSampleCountFlagBits>(samples), static_cast<VkImageUsageFlags>(usage), static_cast<VkImageTiling>(tiling), P(uint32_t,count), P(VkSparseImageFormatProperties,properties)))
VK4J_RESULT(vkGetFenceStatus, (JNIEnv* env, jclass, jlong device, jlong fence), (R(device) && R(fence)), vkGetFenceStatus(H(VkDevice,device), H(VkFence,fence)))


// Vulkan command batch 2.
VK4J_RESULT(vkCreateEvent, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out), (R(device) && R(info) && R(out)), vkCreateEvent(H(VkDevice,device), P(const VkEventCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkEvent,out)))
VK4J_VOID(vkDestroyEvent, (JNIEnv* env, jclass, jlong device, jlong event, jlong allocator), (R(device) && R(event)), vkDestroyEvent(H(VkDevice,device), H(VkEvent,event), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkGetEventStatus, (JNIEnv* env, jclass, jlong device, jlong event), (R(device) && R(event)), vkGetEventStatus(H(VkDevice,device), H(VkEvent,event)))
VK4J_RESULT(vkSetEvent, (JNIEnv* env, jclass, jlong device, jlong event), (R(device) && R(event)), vkSetEvent(H(VkDevice,device), H(VkEvent,event)))
VK4J_RESULT(vkResetEvent, (JNIEnv* env, jclass, jlong device, jlong event), (R(device) && R(event)), vkResetEvent(H(VkDevice,device), H(VkEvent,event)))


// Vulkan command batch 3.
VK4J_RESULT(vkCreateBufferView, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out), (R(device) && R(info) && R(out)), vkCreateBufferView(H(VkDevice,device), P(const VkBufferViewCreateInfo,info), P(const VkAllocationCallbacks,allocator), P(VkBufferView,out)))
VK4J_VOID(vkDestroyBufferView, (JNIEnv* env, jclass, jlong device, jlong view, jlong allocator), (R(device) && R(view)), vkDestroyBufferView(H(VkDevice,device), H(VkBufferView,view), P(const VkAllocationCallbacks,allocator)))
VK4J_VOID(vkGetDeviceMemoryCommitment, (JNIEnv* env, jclass, jlong device, jlong memory, jlong committed), (R(device) && R(memory) && R(committed)), vkGetDeviceMemoryCommitment(H(VkDevice,device), H(VkDeviceMemory,memory), P(VkDeviceSize,committed)))
VK4J_VOID(vkGetImageSparseMemoryRequirements, (JNIEnv* env, jclass, jlong device, jlong image, jlong count, jlong requirements), (R(device) && R(image) && R(count)), vkGetImageSparseMemoryRequirements(H(VkDevice,device), H(VkImage,image), P(uint32_t,count), P(VkSparseImageMemoryRequirements,requirements)))
VK4J_RESULT(vkQueueBindSparse, (JNIEnv* env, jclass, jlong queue, jint count, jlong infos, jlong fence), (R(queue) && N(count) && (count == 0 || R(infos))), vkQueueBindSparse(H(VkQueue,queue), static_cast<uint32_t>(count), P(const VkBindSparseInfo,infos), H(VkFence,fence)))


// Vulkan command batch 4: swapchain presentation.
VK4J_RESULT(vkCreateSwapchainKHR, (JNIEnv* env, jclass, jlong device, jlong info, jlong allocator, jlong out), (R(device) && R(info) && R(out)), vkCreateSwapchainKHR(H(VkDevice,device), P(const VkSwapchainCreateInfoKHR,info), P(const VkAllocationCallbacks,allocator), P(VkSwapchainKHR,out)))
VK4J_VOID(vkDestroySwapchainKHR, (JNIEnv* env, jclass, jlong device, jlong swapchain, jlong allocator), (R(device) && R(swapchain)), vkDestroySwapchainKHR(H(VkDevice,device), H(VkSwapchainKHR,swapchain), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkGetSwapchainImagesKHR, (JNIEnv* env, jclass, jlong device, jlong swapchain, jlong count, jlong images), (R(device) && R(swapchain) && R(count)), vkGetSwapchainImagesKHR(H(VkDevice,device), H(VkSwapchainKHR,swapchain), P(uint32_t,count), P(VkImage,images)))
VK4J_RESULT(vkAcquireNextImageKHR, (JNIEnv* env, jclass, jlong device, jlong swapchain, jlong timeout, jlong semaphore, jlong fence, jlong imageIndex), (R(device) && R(swapchain) && (timeout >= 0 || timeout == -1) && R(imageIndex)), vkAcquireNextImageKHR(H(VkDevice,device), H(VkSwapchainKHR,swapchain), static_cast<uint64_t>(timeout), H(VkSemaphore,semaphore), H(VkFence,fence), P(uint32_t,imageIndex)))
VK4J_RESULT(vkQueuePresentKHR, (JNIEnv* env, jclass, jlong queue, jlong info), (R(queue) && R(info)), vkQueuePresentKHR(H(VkQueue,queue), P(const VkPresentInfoKHR,info)))


// Vulkan command batch 5: surface capability queries.
VK4J_VOID(vkDestroySurfaceKHR, (JNIEnv* env, jclass, jlong instance, jlong surface, jlong allocator), (R(instance) && R(surface)), vkDestroySurfaceKHR(H(VkInstance,instance), H(VkSurfaceKHR,surface), P(const VkAllocationCallbacks,allocator)))
VK4J_RESULT(vkGetPhysicalDeviceSurfaceSupportKHR, (JNIEnv* env, jclass, jlong physical, jint family, jlong surface, jlong supported), (R(physical) && N(family) && R(surface) && R(supported)), vkGetPhysicalDeviceSurfaceSupportKHR(H(VkPhysicalDevice,physical), static_cast<uint32_t>(family), H(VkSurfaceKHR,surface), P(VkBool32,supported)))
VK4J_RESULT(vkGetPhysicalDeviceSurfaceCapabilitiesKHR, (JNIEnv* env, jclass, jlong physical, jlong surface, jlong capabilities), (R(physical) && R(surface) && R(capabilities)), vkGetPhysicalDeviceSurfaceCapabilitiesKHR(H(VkPhysicalDevice,physical), H(VkSurfaceKHR,surface), P(VkSurfaceCapabilitiesKHR,capabilities)))
VK4J_RESULT(vkGetPhysicalDeviceSurfaceFormatsKHR, (JNIEnv* env, jclass, jlong physical, jlong surface, jlong count, jlong formats), (R(physical) && R(surface) && R(count)), vkGetPhysicalDeviceSurfaceFormatsKHR(H(VkPhysicalDevice,physical), H(VkSurfaceKHR,surface), P(uint32_t,count), P(VkSurfaceFormatKHR,formats)))
VK4J_RESULT(vkGetPhysicalDeviceSurfacePresentModesKHR, (JNIEnv* env, jclass, jlong physical, jlong surface, jlong count, jlong modes), (R(physical) && R(surface) && R(count)), vkGetPhysicalDeviceSurfacePresentModesKHR(H(VkPhysicalDevice,physical), H(VkSurfaceKHR,surface), P(uint32_t,count), P(VkPresentModeKHR,modes)))


// Vulkan command batch 6: image clear and transfer operations.
VK4J_VOID(vkCmdClearColorImage, (JNIEnv* env, jclass, jlong cb, jlong image, jint layout, jlong color, jint count, jlong ranges), (R(cb) && R(image) && R(color) && N(count) && (count == 0 || R(ranges))), vkCmdClearColorImage(H(VkCommandBuffer,cb), H(VkImage,image), static_cast<VkImageLayout>(layout), P(const VkClearColorValue,color), static_cast<uint32_t>(count), P(const VkImageSubresourceRange,ranges)))
VK4J_VOID(vkCmdClearDepthStencilImage, (JNIEnv* env, jclass, jlong cb, jlong image, jint layout, jlong value, jint count, jlong ranges), (R(cb) && R(image) && R(value) && N(count) && (count == 0 || R(ranges))), vkCmdClearDepthStencilImage(H(VkCommandBuffer,cb), H(VkImage,image), static_cast<VkImageLayout>(layout), P(const VkClearDepthStencilValue,value), static_cast<uint32_t>(count), P(const VkImageSubresourceRange,ranges)))
VK4J_VOID(vkCmdBlitImage, (JNIEnv* env, jclass, jlong cb, jlong src, jint srcLayout, jlong dst, jint dstLayout, jint count, jlong regions, jint filter), (R(cb) && R(src) && R(dst) && N(count) && (count == 0 || R(regions))), vkCmdBlitImage(H(VkCommandBuffer,cb), H(VkImage,src), static_cast<VkImageLayout>(srcLayout), H(VkImage,dst), static_cast<VkImageLayout>(dstLayout), static_cast<uint32_t>(count), P(const VkImageBlit,regions), static_cast<VkFilter>(filter)))
VK4J_VOID(vkCmdResolveImage, (JNIEnv* env, jclass, jlong cb, jlong src, jint srcLayout, jlong dst, jint dstLayout, jint count, jlong regions), (R(cb) && R(src) && R(dst) && N(count) && (count == 0 || R(regions))), vkCmdResolveImage(H(VkCommandBuffer,cb), H(VkImage,src), static_cast<VkImageLayout>(srcLayout), H(VkImage,dst), static_cast<VkImageLayout>(dstLayout), static_cast<uint32_t>(count), P(const VkImageResolve,regions)))
VK4J_VOID(vkCmdFillBuffer, (JNIEnv* env, jclass, jlong cb, jlong buffer, jlong offset, jlong size, jint data), (R(cb) && R(buffer) && Q(offset) && (size == -1 || (size > 0 && size % 4 == 0)) && offset % 4 == 0), vkCmdFillBuffer(H(VkCommandBuffer,cb), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset), static_cast<VkDeviceSize>(size), static_cast<uint32_t>(data)))


// Vulkan command batch 7: dynamic state and attachment updates.
VK4J_VOID(vkCmdUpdateBuffer, (JNIEnv* env, jclass, jlong cb, jlong buffer, jlong offset, jlong size, jlong data), (R(cb) && R(buffer) && Q(offset) && Q(size) && R(data) && offset % 4 == 0 && size > 0 && size <= 65536 && size % 4 == 0), vkCmdUpdateBuffer(H(VkCommandBuffer,cb), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset), static_cast<VkDeviceSize>(size), P(const void,data)))
VK4J_VOID(vkCmdClearAttachments, (JNIEnv* env, jclass, jlong cb, jint ac, jlong attachments, jint rc, jlong rects), (R(cb) && N(ac) && (ac == 0 || R(attachments)) && N(rc) && (rc == 0 || R(rects))), vkCmdClearAttachments(H(VkCommandBuffer,cb), static_cast<uint32_t>(ac), P(const VkClearAttachment,attachments), static_cast<uint32_t>(rc), P(const VkClearRect,rects)))
VK4J_VOID(vkCmdSetBlendConstants, (JNIEnv* env, jclass, jlong cb, jlong constants), (R(cb) && R(constants)), vkCmdSetBlendConstants(H(VkCommandBuffer,cb), P(const float,constants)))
VK4J_VOID(vkCmdSetDepthBias, (JNIEnv* env, jclass, jlong cb, jfloat constantFactor, jfloat clamp, jfloat slopeFactor), (R(cb) && std::isfinite(constantFactor) && std::isfinite(clamp) && std::isfinite(slopeFactor)), vkCmdSetDepthBias(H(VkCommandBuffer,cb), constantFactor, clamp, slopeFactor))
VK4J_VOID(vkCmdSetLineWidth, (JNIEnv* env, jclass, jlong cb, jfloat width), (R(cb) && std::isfinite(width) && width > 0.0f), vkCmdSetLineWidth(H(VkCommandBuffer,cb), width))


// Vulkan command batch 8: stencil, depth and indirect draw state.
VK4J_VOID(vkCmdSetDepthBounds, (JNIEnv* env, jclass, jlong cb, jfloat minDepth, jfloat maxDepth), (R(cb) && std::isfinite(minDepth) && std::isfinite(maxDepth) && minDepth >= 0.0f && maxDepth <= 1.0f && minDepth <= maxDepth), vkCmdSetDepthBounds(H(VkCommandBuffer,cb), minDepth, maxDepth))
VK4J_VOID(vkCmdSetStencilCompareMask, (JNIEnv* env, jclass, jlong cb, jint face, jint mask), (R(cb)), vkCmdSetStencilCompareMask(H(VkCommandBuffer,cb), static_cast<VkStencilFaceFlags>(face), mask))
VK4J_VOID(vkCmdSetStencilWriteMask, (JNIEnv* env, jclass, jlong cb, jint face, jint mask), (R(cb)), vkCmdSetStencilWriteMask(H(VkCommandBuffer,cb), static_cast<VkStencilFaceFlags>(face), mask))
VK4J_VOID(vkCmdSetStencilReference, (JNIEnv* env, jclass, jlong cb, jint face, jint reference), (R(cb)), vkCmdSetStencilReference(H(VkCommandBuffer,cb), static_cast<VkStencilFaceFlags>(face), reference))
VK4J_VOID(vkCmdDrawIndirect, (JNIEnv* env, jclass, jlong cb, jlong buffer, jlong offset, jint count, jint stride), (R(cb) && R(buffer) && Q(offset) && N(count) && N(stride) && offset % 4 == 0 && stride % 4 == 0 && (count <= 1 || stride >= static_cast<jint>(sizeof(VkDrawIndirectCommand)))), vkCmdDrawIndirect(H(VkCommandBuffer,cb), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset), static_cast<uint32_t>(count), static_cast<uint32_t>(stride)))


 // Vulkan command batch 9: indirect dispatch and event synchronization.
VK4J_VOID(vkCmdDispatchIndirect, (JNIEnv* env, jclass, jlong cb, jlong buffer, jlong offset),
    (R(cb) && R(buffer) && Q(offset) && offset % 4 == 0),
    vkCmdDispatchIndirect(H(VkCommandBuffer,cb), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset)))
VK4J_VOID(vkCmdDrawIndexedIndirect, (JNIEnv* env, jclass, jlong cb, jlong buffer, jlong offset, jint count, jint stride),
    (R(cb) && R(buffer) && Q(offset) && N(count) && N(stride) && offset % 4 == 0 && stride % 4 == 0 && (count <= 1 || stride >= static_cast<jint>(sizeof(VkDrawIndexedIndirectCommand)))),
    vkCmdDrawIndexedIndirect(H(VkCommandBuffer,cb), H(VkBuffer,buffer), static_cast<VkDeviceSize>(offset), static_cast<uint32_t>(count), static_cast<uint32_t>(stride)))
VK4J_VOID(vkCmdSetEvent, (JNIEnv* env, jclass, jlong cb, jlong event, jint stage),
    (R(cb) && R(event)),
    vkCmdSetEvent(H(VkCommandBuffer,cb), H(VkEvent,event), static_cast<VkPipelineStageFlags>(stage)))
VK4J_VOID(vkCmdResetEvent, (JNIEnv* env, jclass, jlong cb, jlong event, jint stage),
    (R(cb) && R(event)),
    vkCmdResetEvent(H(VkCommandBuffer,cb), H(VkEvent,event), static_cast<VkPipelineStageFlags>(stage)))
VK4J_VOID(vkCmdWaitEvents, (JNIEnv* env, jclass, jlong cb, jint ec, jlong events, jint src, jint dst, jint mc, jlong mb, jint bc, jlong bb, jint ic, jlong ib),
    (R(cb) && N(ec) && (ec == 0 || R(events)) && N(mc) && (mc == 0 || R(mb)) && N(bc) && (bc == 0 || R(bb)) && N(ic) && (ic == 0 || R(ib))),
    vkCmdWaitEvents(H(VkCommandBuffer,cb), static_cast<uint32_t>(ec), P(const VkEvent,events), static_cast<VkPipelineStageFlags>(src), static_cast<VkPipelineStageFlags>(dst), static_cast<uint32_t>(mc), P(const VkMemoryBarrier,mb), static_cast<uint32_t>(bc), P(const VkBufferMemoryBarrier,bb), static_cast<uint32_t>(ic), P(const VkImageMemoryBarrier,ib)))



// Vulkan command batch 14: layer enumeration and secondary command buffers.
VK4J_RESULT(vkEnumerateInstanceLayerProperties, (JNIEnv* env, jclass, jlong count, jlong properties), (R(count)), vkEnumerateInstanceLayerProperties(P(uint32_t,count), P(VkLayerProperties,properties)))
VK4J_RESULT(vkEnumerateDeviceLayerProperties, (JNIEnv* env, jclass, jlong physical, jlong count, jlong properties), (R(physical) && R(count)), vkEnumerateDeviceLayerProperties(H(VkPhysicalDevice,physical), P(uint32_t,count), P(VkLayerProperties,properties)))
VK4J_RESULT(vkEnumerateDeviceExtensionProperties, (JNIEnv* env, jclass, jlong physical, jlong layerName, jlong count, jlong properties), (R(physical) && R(count)), vkEnumerateDeviceExtensionProperties(H(VkPhysicalDevice,physical), P(const char,layerName), P(uint32_t,count), P(VkExtensionProperties,properties)))
VK4J_VOID(vkGetRenderAreaGranularity, (JNIEnv* env, jclass, jlong device, jlong renderPass, jlong granularity), (R(device) && R(renderPass) && R(granularity)), vkGetRenderAreaGranularity(H(VkDevice,device), H(VkRenderPass,renderPass), P(VkExtent2D,granularity)))
VK4J_VOID(vkCmdExecuteCommands, (JNIEnv* env, jclass, jlong cb, jint count, jlong buffers), (R(cb) && N(count) && count > 0 && R(buffers)), vkCmdExecuteCommands(H(VkCommandBuffer,cb), static_cast<uint32_t>(count), P(const VkCommandBuffer,buffers)))


// Vulkan command batch 15: dispatch-address Vulkan 1.1 physical-device queries.
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetPhysicalDeviceProperties2(JNIEnv* env, jclass, jlong functionAddress, jlong physical, jlong properties) {
    if (!(R(functionAddress) && R(physical) && R(properties))) return;
    auto fn = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return; }
    fn(H(VkPhysicalDevice,physical), P(VkPhysicalDeviceProperties2,properties));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetPhysicalDeviceFeatures2(JNIEnv* env, jclass, jlong functionAddress, jlong physical, jlong features) {
    if (!(R(functionAddress) && R(physical) && R(features))) return;
    auto fn = reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return; }
    fn(H(VkPhysicalDevice,physical), P(VkPhysicalDeviceFeatures2,features));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetPhysicalDeviceMemoryProperties2(JNIEnv* env, jclass, jlong functionAddress, jlong physical, jlong properties) {
    if (!(R(functionAddress) && R(physical) && R(properties))) return;
    auto fn = reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return; }
    fn(H(VkPhysicalDevice,physical), P(VkPhysicalDeviceMemoryProperties2,properties));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetPhysicalDeviceQueueFamilyProperties2(JNIEnv* env, jclass, jlong functionAddress, jlong physical, jlong count, jlong properties) {
    if (!(R(functionAddress) && R(physical) && R(count))) return;
    auto fn = reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return; }
    fn(H(VkPhysicalDevice,physical), P(uint32_t,count), P(VkQueueFamilyProperties2,properties));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetPhysicalDeviceFormatProperties2(JNIEnv* env, jclass, jlong functionAddress, jlong physical, jint format, jlong properties) {
    if (!(R(functionAddress) && R(physical) && R(properties))) return;
    auto fn = reinterpret_cast<PFN_vkGetPhysicalDeviceFormatProperties2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return; }
    fn(H(VkPhysicalDevice,physical), static_cast<VkFormat>(format), P(VkFormatProperties2,properties));
}


// Vulkan command batch 16: dispatch-based Vulkan 1.1 device and memory operations.
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetDeviceQueue2(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info, jlong out) {
    if (!(R(functionAddress) && R(device) && R(info) && R(out))) return ;
    auto fn = reinterpret_cast<PFN_vkGetDeviceQueue2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkDevice,device), P(const VkDeviceQueueInfo2,info), P(VkQueue,out));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkBindBufferMemory2(JNIEnv* env, jclass, jlong functionAddress, jlong device, jint count, jlong infos) {
    if (!(R(functionAddress) && R(device) && N(count) && (count == 0 || R(infos)))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkBindBufferMemory2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), static_cast<uint32_t>(count), P(const VkBindBufferMemoryInfo,infos)));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkBindImageMemory2(JNIEnv* env, jclass, jlong functionAddress, jlong device, jint count, jlong infos) {
    if (!(R(functionAddress) && R(device) && N(count) && (count == 0 || R(infos)))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkBindImageMemory2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), static_cast<uint32_t>(count), P(const VkBindImageMemoryInfo,infos)));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetBufferMemoryRequirements2(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info, jlong requirements) {
    if (!(R(functionAddress) && R(device) && R(info) && R(requirements))) return ;
    auto fn = reinterpret_cast<PFN_vkGetBufferMemoryRequirements2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkDevice,device), P(const VkBufferMemoryRequirementsInfo2,info), P(VkMemoryRequirements2,requirements));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetImageMemoryRequirements2(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info, jlong requirements) {
    if (!(R(functionAddress) && R(device) && R(info) && R(requirements))) return ;
    auto fn = reinterpret_cast<PFN_vkGetImageMemoryRequirements2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkDevice,device), P(const VkImageMemoryRequirementsInfo2,info), P(VkMemoryRequirements2,requirements));
}


// Vulkan command batch 17: Vulkan 1.2 timeline semaphores and buffer device addresses.
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkGetSemaphoreCounterValue(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong semaphore, jlong value) {
    if (!(R(functionAddress) && R(device) && R(semaphore) && R(value))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkGetSemaphoreCounterValue>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), H(VkSemaphore,semaphore), P(uint64_t,value)));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkWaitSemaphores(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info, jlong timeout) {
    if (!(R(functionAddress) && R(device) && R(info) && (timeout >= 0 || timeout == -1))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkWaitSemaphores>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), P(const VkSemaphoreWaitInfo,info), static_cast<uint64_t>(timeout)));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkSignalSemaphore(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info) {
    if (!(R(functionAddress) && R(device) && R(info))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkSignalSemaphore>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), P(const VkSemaphoreSignalInfo,info)));
}
extern "C" JNIEXPORT jlong JNICALL Java_com_valoplay_flux_VulkanNative_vkGetBufferDeviceAddress(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info) {
    if (!(R(functionAddress) && R(device) && R(info))) return 0;
    auto fn = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return 0; }
    return static_cast<jlong>(fn(H(VkDevice,device), P(const VkBufferDeviceAddressInfo,info)));
}
extern "C" JNIEXPORT jlong JNICALL Java_com_valoplay_flux_VulkanNative_vkGetBufferOpaqueCaptureAddress(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info) {
    if (!(R(functionAddress) && R(device) && R(info))) return 0;
    auto fn = reinterpret_cast<PFN_vkGetBufferOpaqueCaptureAddress>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return 0; }
    return static_cast<jlong>(fn(H(VkDevice,device), P(const VkBufferDeviceAddressInfo,info)));
}


// Vulkan command batch 18: Vulkan 1.3 synchronization2 and dynamic rendering.
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkCmdPipelineBarrier2(JNIEnv* env, jclass, jlong functionAddress, jlong cb, jlong info) {
    if (!(R(functionAddress) && R(cb) && R(info))) return ;
    auto fn = reinterpret_cast<PFN_vkCmdPipelineBarrier2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkCommandBuffer,cb), P(const VkDependencyInfo,info));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkQueueSubmit2(JNIEnv* env, jclass, jlong functionAddress, jlong queue, jint count, jlong submits, jlong fence) {
    if (!(R(functionAddress) && R(queue) && N(count) && (count == 0 || R(submits)))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkQueueSubmit2>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkQueue,queue), static_cast<uint32_t>(count), P(const VkSubmitInfo2,submits), H(VkFence,fence)));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkCmdBeginRendering(JNIEnv* env, jclass, jlong functionAddress, jlong cb, jlong info) {
    if (!(R(functionAddress) && R(cb) && R(info))) return ;
    auto fn = reinterpret_cast<PFN_vkCmdBeginRendering>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkCommandBuffer,cb), P(const VkRenderingInfo,info));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkCmdEndRendering(JNIEnv* env, jclass, jlong functionAddress, jlong cb) {
    if (!(R(functionAddress) && R(cb))) return ;
    auto fn = reinterpret_cast<PFN_vkCmdEndRendering>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkCommandBuffer,cb));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetDeviceBufferMemoryRequirements(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info, jlong requirements) {
    if (!(R(functionAddress) && R(device) && R(info) && R(requirements))) return ;
    auto fn = reinterpret_cast<PFN_vkGetDeviceBufferMemoryRequirements>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkDevice,device), P(const VkDeviceBufferMemoryRequirements,info), P(VkMemoryRequirements2,requirements));
}


// Vulkan command batch 19: KHR ray-tracing acceleration structures.
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkCreateAccelerationStructureKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info, jlong allocator, jlong out) {
    if (!(R(functionAddress) && R(device) && R(info) && R(out))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), P(const VkAccelerationStructureCreateInfoKHR,info), P(const VkAllocationCallbacks,allocator), P(VkAccelerationStructureKHR,out)));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkDestroyAccelerationStructureKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong structure, jlong allocator) {
    if (!(R(functionAddress) && R(device) && R(structure))) return  ;
    auto fn = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return  ; }
    fn(H(VkDevice,device), H(VkAccelerationStructureKHR,structure), P(const VkAllocationCallbacks,allocator));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkGetAccelerationStructureBuildSizesKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jint buildType, jlong info, jlong counts, jlong sizes) {
    if (!(R(functionAddress) && R(device) && R(info) && R(counts) && R(sizes))) return  ;
    auto fn = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return  ; }
    fn(H(VkDevice,device), static_cast<VkAccelerationStructureBuildTypeKHR>(buildType), P(const VkAccelerationStructureBuildGeometryInfoKHR,info), P(const uint32_t,counts), P(VkAccelerationStructureBuildSizesInfoKHR,sizes));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkCmdBuildAccelerationStructuresKHR(JNIEnv* env, jclass, jlong functionAddress, jlong cb, jint count, jlong infos, jlong ranges) {
    if (!(R(functionAddress) && R(cb) && N(count) && (count == 0 || (R(infos) && R(ranges))))) return  ;
    auto fn = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return  ; }
    fn(H(VkCommandBuffer,cb), static_cast<uint32_t>(count), P(const VkAccelerationStructureBuildGeometryInfoKHR,infos), P(const VkAccelerationStructureBuildRangeInfoKHR* const,ranges));
}
extern "C" JNIEXPORT jlong JNICALL Java_com_valoplay_flux_VulkanNative_vkGetAccelerationStructureDeviceAddressKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong info) {
    if (!(R(functionAddress) && R(device) && R(info))) return 0;
    auto fn = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return 0; }
    return static_cast<jlong>(fn(H(VkDevice,device), P(const VkAccelerationStructureDeviceAddressInfoKHR,info)));
}


// Vulkan command batch 20: KHR ray-tracing pipeline and dispatch commands.
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkCreateRayTracingPipelinesKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong deferred, jlong cache, jint count, jlong infos, jlong allocator, jlong out) {
    if (!(R(functionAddress) && R(device) && N(count) && (count == 0 || (R(infos) && R(out))))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), H(VkDeferredOperationKHR,deferred), H(VkPipelineCache,cache), static_cast<uint32_t>(count), P(const VkRayTracingPipelineCreateInfoKHR,infos), P(const VkAllocationCallbacks,allocator), P(VkPipeline,out)));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkGetRayTracingShaderGroupHandlesKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong pipeline, jint first, jint count, jlong dataSize, jlong data) {
    if (!(R(functionAddress) && R(device) && R(pipeline) && N(first) && N(count) && Q(dataSize) && (dataSize == 0 || R(data)))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), H(VkPipeline,pipeline), static_cast<uint32_t>(first), static_cast<uint32_t>(count), static_cast<size_t>(dataSize), P(void,data)));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkCmdTraceRaysKHR(JNIEnv* env, jclass, jlong functionAddress, jlong cb, jlong raygen, jlong miss, jlong hit, jlong callable, jint width, jint height, jint depth) {
    if (!(R(functionAddress) && R(cb) && R(raygen) && R(miss) && R(hit) && R(callable) && N(width) && N(height) && N(depth) && width > 0 && height > 0 && depth > 0)) return ;
    auto fn = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkCommandBuffer,cb), P(const VkStridedDeviceAddressRegionKHR,raygen), P(const VkStridedDeviceAddressRegionKHR,miss), P(const VkStridedDeviceAddressRegionKHR,hit), P(const VkStridedDeviceAddressRegionKHR,callable), static_cast<uint32_t>(width), static_cast<uint32_t>(height), static_cast<uint32_t>(depth));
}
extern "C" JNIEXPORT void JNICALL Java_com_valoplay_flux_VulkanNative_vkCmdTraceRaysIndirectKHR(JNIEnv* env, jclass, jlong functionAddress, jlong cb, jlong raygen, jlong miss, jlong hit, jlong callable, jlong address) {
    if (!(R(functionAddress) && R(cb) && R(raygen) && R(miss) && R(hit) && R(callable) && Q(address))) return ;
    auto fn = reinterpret_cast<PFN_vkCmdTraceRaysIndirectKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return ; }
    fn(H(VkCommandBuffer,cb), P(const VkStridedDeviceAddressRegionKHR,raygen), P(const VkStridedDeviceAddressRegionKHR,miss), P(const VkStridedDeviceAddressRegionKHR,hit), P(const VkStridedDeviceAddressRegionKHR,callable), static_cast<VkDeviceAddress>(address));
}
extern "C" JNIEXPORT jint JNICALL Java_com_valoplay_flux_VulkanNative_vkGetRayTracingCaptureReplayShaderGroupHandlesKHR(JNIEnv* env, jclass, jlong functionAddress, jlong device, jlong pipeline, jint first, jint count, jlong dataSize, jlong data) {
    if (!(R(functionAddress) && R(device) && R(pipeline) && N(first) && N(count) && Q(dataSize) && (dataSize == 0 || R(data)))) return VK_ERROR_INITIALIZATION_FAILED;
    auto fn = reinterpret_cast<PFN_vkGetRayTracingCaptureReplayShaderGroupHandlesKHR>(static_cast<uintptr_t>(functionAddress));
    if (fn == nullptr) { jclass errorClass = env->FindClass("java/lang/IllegalStateException"); if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null"); return VK_ERROR_INITIALIZATION_FAILED; }
    return static_cast<jint>(fn(H(VkDevice,device), H(VkPipeline,pipeline), static_cast<uint32_t>(first), static_cast<uint32_t>(count), static_cast<size_t>(dataSize), P(void,data)));
}

#undef VK4J_RESULT
#undef VK4J_VOID
#undef H
#undef P
#undef Q
#undef N
#undef R
