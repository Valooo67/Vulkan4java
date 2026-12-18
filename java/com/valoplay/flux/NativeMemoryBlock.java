package com.valoplay.flux;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/**
 * Owns an aligned CPU-native allocation.
 *
 * <p>Closing this block releases its native allocation. Previously returned
 * ByteBuffer views cannot be revoked by Java and must never be accessed after
 * close(). Do not close while native Vulkan calls are using its address.</p>
 */
public final class NativeMemoryBlock implements AutoCloseable {
    private volatile long address;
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

    public long address() {
        long current = address;
        if (current == 0L) {
            throw new IllegalStateException("Native memory block is closed");
        }
        return current;
    }

    public long size() {
        return size;
    }

    public boolean isOpen() {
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

    /** Reads one native pointer from an aligned pointer-array slot. */
    public synchronized long getPointer(int index) {
        ensureOpen();
        int offset = pointerOffset(index);
        return view.getLong(offset);
    }

    /** Writes one native pointer to an aligned pointer-array slot. Zero represents NULL. */
    public synchronized void putPointer(int index, long pointer) {
        ensureOpen();
        int offset = pointerOffset(index);
        view.putLong(offset, pointer);
    }

    private int pointerOffset(int index) {
        if (index < 0) {
            throw new IndexOutOfBoundsException("Pointer index must be non-negative");
        }
        long offset = (long) index * Long.BYTES;
        if (offset + Long.BYTES > size) {
            throw new IndexOutOfBoundsException("Pointer slot is outside this allocation");
        }
        return (int) offset;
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
