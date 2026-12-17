#include <jni.h>
#include <vulkan/vulkan.h>
#include "vulkan4java/jni_handles.hpp"
#include <cstdint>

#define H(T, v) vk4j::handle<T>(v)
#define P(T, v) vk4j::address<T>(v)
#define R(v) vk4j::require(env, v, #v)
#define N(v) vk4j::require_non_negative(env, v, #v)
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
    (R(device) && R(image) && R(memory)),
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
    (R(device) && (N(count) && (count == 0 || R(fences)))),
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

#undef VK4J_RESULT
#undef VK4J_VOID
#undef H
#undef P
#undef N
#undef R
