package com.valoplay.flux;

/**
 * Owns an independent native reference to an Android HardwareBuffer.
 *
 * <p>Use {@link #getAddress()} as the AHardwareBuffer pointer in
 * VkImportAndroidHardwareBufferInfoANDROID or related Vulkan structures.
 * Keep this owner open while Vulkan commands may access the buffer.</p>
 */
public final class AndroidHardwareBuffer implements AutoCloseable {
    static {
        System.loadLibrary("Vulkan4java");
    }

    private long address;

    private AndroidHardwareBuffer(long address) {
        if (address == 0L) {
            throw new IllegalStateException("AHardwareBuffer acquisition returned null");
        }
        this.address = address;
    }

    /**
     * Retains an independent native reference from a live
     * android.hardware.HardwareBuffer object.
     */
    public static AndroidHardwareBuffer fromHardwareBuffer(Object hardwareBuffer) {
        if (hardwareBuffer == null) {
            throw new NullPointerException("hardwareBuffer");
        }
        return new AndroidHardwareBuffer(nativeAcquire(hardwareBuffer));
    }

    /** Returns the native AHardwareBuffer pointer while this owner is open. */
    public synchronized long getAddress() {
        if (address == 0L) {
            throw new IllegalStateException("AndroidHardwareBuffer is closed");
        }
        return address;
    }

    /** Releases this wrapper's reference; it does not close the Java object. */
    @Override
    public synchronized void close() {
        long value = address;
        if (value == 0L) return;
        address = 0L;
        nativeRelease(value);
    }

    private static native long nativeAcquire(Object hardwareBuffer);
    private static native void nativeRelease(long hardwareBuffer);
}
