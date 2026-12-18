package com.valoplay.flux;

/**
 * Owns a retained Android ANativeWindow reference acquired from a Surface.
 *
 * <p>Pass {@link #getAddress()} as the VkAndroidSurfaceCreateInfoKHR.window
 * field, then keep this object open for as long as the Vulkan surface depends
 * on the native window. Closing releases only this retained reference.</p>
 */
public final class AndroidNativeWindow implements AutoCloseable {
    static {
        System.loadLibrary("Vulkan4java");
    }

    private long address;

    private AndroidNativeWindow(long address) {
        if (address == 0L) {
            throw new IllegalStateException("ANativeWindow acquisition returned null");
        }
        this.address = address;
    }

    /**
     * Acquires an ANativeWindow reference from an android.view.Surface.
     * The parameter is Object to keep the Java API compilable by a host JDK;
     * callers must pass a live android.view.Surface instance.
     */
    public static AndroidNativeWindow fromSurface(Object surface) {
        if (surface == null) {
            throw new NullPointerException("surface");
        }
        return new AndroidNativeWindow(nativeAcquire(surface));
    }

    /** Returns the native ANativeWindow pointer while this owner is open. */
    public synchronized long getAddress() {
        if (address == 0L) {
            throw new IllegalStateException("AndroidNativeWindow is closed");
        }
        return address;
    }

    @Override
    public synchronized void close() {
        long value = address;
        if (value == 0L) {
            return;
        }
        address = 0L;
        nativeRelease(value);
    }

    private static native long nativeAcquire(Object surface);
    private static native void nativeRelease(long window);
}
