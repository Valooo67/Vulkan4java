package com.valoplay.flux;

/** Allocates CPU-side native memory for Vulkan structs, arrays and data buffers. */
public final class NativeMemory {
    public static final int DEFAULT_ALIGNMENT = 16;

    static {
        System.loadLibrary("Vulkan4java");
    }

    private NativeMemory() {
        throw new AssertionError("No instances");
    }

    /** Allocates storage for {@code pointerCount} native pointers (64-bit on arm64-v8a). */
    public static NativeMemoryBlock allocatePointerArray(int pointerCount) {
        if (pointerCount <= 0) {
            throw new IllegalArgumentException("pointerCount must be greater than zero");
        }
        final long bytes;
        try {
            bytes = Math.multiplyExact((long) pointerCount, (long) Long.BYTES);
        } catch (ArithmeticException overflow) {
            throw new IllegalArgumentException("pointer array size overflow", overflow);
        }
        return allocate(bytes, Long.BYTES, true);
    }

    public static NativeMemoryBlock allocate(long size) {
        return allocate(size, DEFAULT_ALIGNMENT, true);
    }

    public static NativeMemoryBlock allocate(long size, int alignment) {
        return allocate(size, alignment, true);
    }

    public static NativeMemoryBlock allocateUninitialized(long size, int alignment) {
        return allocate(size, alignment, false);
    }

    private static NativeMemoryBlock allocate(long size, int alignment, boolean zeroed) {
        if (size <= 0L) {
            throw new IllegalArgumentException("size must be greater than zero");
        }
        if (alignment < Long.BYTES || (alignment & (alignment - 1)) != 0) {
            throw new IllegalArgumentException("alignment must be a power of two and at least 8");
        }
        if (size > Integer.MAX_VALUE) {
            throw new IllegalArgumentException(
                    "ByteBuffer views are limited to " + Integer.MAX_VALUE + " bytes");
        }

        long address = nativeAllocate(size, alignment, zeroed);
        if (address == 0L) {
            throw new OutOfMemoryError("Unable to allocate " + size + " native bytes");
        }
        try {
            return new NativeMemoryBlock(address, size, nativeCreateByteBuffer(address, (int) size));
        } catch (RuntimeException | Error failure) {
            nativeFree(address);
            throw failure;
        }
    }

    static void free(long address) {
        if (address != 0L) {
            nativeFree(address);
        }
    }

    private static native long nativeAllocate(long size, int alignment, boolean zeroed);
    private static native void nativeFree(long address);
    private static native java.nio.ByteBuffer nativeCreateByteBuffer(long address, int capacity);
}
