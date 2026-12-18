package com.valoplay.flux;

/** Host-JVM smoke test for the generated JNI ABI and typed structure views. */
public final class StructRuntimeSmoke {
    private StructRuntimeSmoke() {}

    public static void main(String[] args) {
        VkStructLayout applicationLayout = VkStructLayout.query(VkApplicationInfo.TYPE_INDEX);
        require(applicationLayout == VkStructLayout.query(VkApplicationInfo.TYPE_INDEX),
                "compiled ABI layout cache reuse");
        require(applicationLayout.size() > 0L, "VkApplicationInfo size");
        require(applicationLayout.alignment() >= Long.BYTES, "VkApplicationInfo alignment");
        require(applicationLayout.memberOffset(VkApplicationInfo.MEMBER_S_TYPE) == 0L,
                "VkApplicationInfo.sType offset");

        try (NativeMemoryBlock memory = VkApplicationInfo.allocateMemory()) {
            VkApplicationInfo application = VkApplicationInfo.wrap(memory);
            application.putInt(VkApplicationInfo.MEMBER_API_VERSION, 42);
            require(application.getInt(VkApplicationInfo.MEMBER_API_VERSION) == 42,
                    "typed integer field round-trip");
            require(application.getPointer(VkApplicationInfo.MEMBER_P_NEXT) == 0L,
                    "zero-initialized pNext");
        }

        final VkApplicationInfo[] closedView = new VkApplicationInfo[1];
        NativeMemoryBlock closedMemory = VkApplicationInfo.allocateMemory();
        closedView[0] = VkApplicationInfo.wrap(closedMemory);
        closedMemory.close();
        expect(IllegalStateException.class,
                () -> closedView[0].getInt(VkApplicationInfo.MEMBER_API_VERSION),
                "typed view rejects access after owner close");

        try (NativeMemoryBlock tooSmall = NativeMemory.allocate(8L, 8)) {
            expect(IllegalArgumentException.class,
                    () -> VkApplicationInfo.wrap(tooSmall), "undersized typed view");
        }

        try (NativeMemoryBlock colorMemory = VkClearColorValue.allocateMemory()) {
            VkClearColorValue color = VkClearColorValue.wrap(colorMemory);
            require(color.arrayBytes(VkClearColorValue.MEMBER_FLOAT32).remaining() == 16,
                    "VkClearColorValue float32[4] union member");
        }

        try (NativeMemoryBlock rootMemory = VkPhysicalDeviceFeatures2.allocateMemory();
             NativeMemoryBlock extensionMemory = VkPhysicalDeviceVulkan11Features.allocateMemory()) {
            VkPhysicalDeviceFeatures2 root = VkPhysicalDeviceFeatures2.wrap(rootMemory);
            VkPhysicalDeviceVulkan11Features extension =
                    VkPhysicalDeviceVulkan11Features.wrap(extensionMemory);
            try (VkStructChain chain = new VkStructChain(root)) {
                chain.append(extension);
                require(chain.size() == 1, "pNext chain size");
                require(root.getPointer(VkPhysicalDeviceFeatures2.MEMBER_P_NEXT)
                        == extension.address(), "pNext link");
            }
            require(root.getPointer(VkPhysicalDeviceFeatures2.MEMBER_P_NEXT) == 0L,
                    "pNext cleanup");
        }

        System.out.println("Vulkan4java typed struct runtime smoke test passed");
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static void expect(Class<? extends Throwable> type, Runnable action, String message) {
        try {
            action.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure)) return;
            throw new AssertionError(message + ": unexpected " + failure, failure);
        }
        throw new AssertionError(message + ": expected " + type.getSimpleName());
    }
}
