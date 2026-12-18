package com.valoplay.flux;

import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ConcurrentMap;

/**
 * Function-address cache for Vulkan's three dispatch levels.
 *
 * <p>This class does not own or destroy VkInstance/VkDevice. Their lifetime
 * remains the caller's responsibility. The returned addresses are intended
 * for the raw generated methods in VkCommands.</p>
 */
public final class VkDispatch {
    private final long instance;
    private final long device;
    private final ConcurrentMap<String, Long> globalCommands = new ConcurrentHashMap<>();
    private final ConcurrentMap<String, Long> instanceCommands = new ConcurrentHashMap<>();
    private final ConcurrentMap<String, Long> deviceCommands = new ConcurrentHashMap<>();

    public VkDispatch(long instance, long device) {
        this.instance = instance;
        this.device = device;
    }

    /** Resolves global commands with vkGetInstanceProcAddr(VK_NULL_HANDLE, name). */
    public long global(String commandName) {
        return resolve(globalCommands, commandName, 0L, false);
    }

    /** Resolves instance and physical-device commands. */
    public long instance(String commandName) {
        if (instance == 0L) {
            throw new IllegalStateException("VkInstance is not set");
        }
        return resolve(instanceCommands, commandName, instance, false);
    }

    /** Resolves device, queue, and command-buffer commands. */
    public long device(String commandName) {
        if (device == 0L) {
            throw new IllegalStateException("VkDevice is not set");
        }
        return resolve(deviceCommands, commandName, device, true);
    }

    public long requireGlobal(String commandName) {
        return require(global(commandName), commandName);
    }

    public long requireInstance(String commandName) {
        return require(instance(commandName), commandName);
    }

    public long requireDevice(String commandName) {
        return require(device(commandName), commandName);
    }

    private long resolve(ConcurrentMap<String, Long> cache, String name, long dispatchHandle,
                         boolean deviceLevel) {
        if (name == null || name.length() == 0) {
            throw new IllegalArgumentException("Vulkan command name is empty");
        }
        Long cached = cache.get(name);
        if (cached != null) {
            return cached.longValue();
        }
        long address = deviceLevel
                ? VulkanNative.nativeGetDeviceProcAddr(dispatchHandle, name)
                : VulkanNative.nativeGetInstanceProcAddr(dispatchHandle, name);
        Long previous = cache.putIfAbsent(name, Long.valueOf(address));
        return previous == null ? address : previous.longValue();
    }

    private static long require(long address, String commandName) {
        if (address == 0L) {
            throw new UnsupportedOperationException(
                    "Vulkan command is unavailable: " + commandName);
        }
        return address;
    }
}
