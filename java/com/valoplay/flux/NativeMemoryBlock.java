package com.valoplay.flux;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/**
 * Owns an aligned CPU-native allocation.
 *
 * <p>All ByteBuffer views become invalid after close(). Do not retain or use a
 * view after closing this block, and do not close while native Vulkan calls
 * are using its address.</p>
 */
public final class NativeMemoryBlock implements AutoCloseable {
    private long address;
    private final long size;
    private ByteBuffer view;

    NativeMemoryBlock(long address, long size, ByteBuffer view) {
        if (address == 0L || size <= 0L || view == null) {
            throw new IllegalArgumentException("Invalid native memory block");
        }
        this.address = address;
        this.size = size;
        this.view = view.order(ByteOrder.nativeOrder());
    }

    public synchronized long address() {
        ensureOpen();
        return address;
    }

    public long size() {
        return size;
    }

    public synchronized boolean isOpen() {
        return address != 0L;
    }

    /** Returns a duplicate view in native byte order. */
    public synchronized ByteBuffer buffer() {
        ensureOpen();
        return view.duplicate().order(ByteOrder.nativeOrder());
    }

    /** Returns a bounded slice in native byte order. */
    public synchronized ByteBuffer slice(int offset, int length) {
        ensureOpen();
        if (offset < 0 || length < 0 || (long) offset + length > size) {
            throw new IndexOutOfBoundsException("Native memory slice is out of bounds");
        }
        ByteBuffer duplicate = view.duplicate().order(ByteOrder.nativeOrder());
        duplicate.position(offset);
        duplicate.limit(offset + length);
        return duplicate.slice().order(ByteOrder.nativeOrder());
    }

    private void ensureOpen() {
        if (address == 0L) {
            throw new IllegalStateException("Native memory block is closed");
        }
    }

    /** Releases the allocation. Repeated calls are harmless. */
    @Override
    public synchronized void close() {
        long allocation = address;
        if (allocation == 0L) {
            return;
        }
        address = 0L;
        view = null;
        NativeMemory.free(allocation);
    }
}
