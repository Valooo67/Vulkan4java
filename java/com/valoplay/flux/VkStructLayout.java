package com.valoplay.flux;

import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ConcurrentMap;

/**
 * Target-ABI layout information for one Vulkan structure or union.
 *
 * <p>Values are compiled from the Vulkan headers used to build this native
 * library. They are not portable across ABIs or header revisions.</p>
 */
public final class VkStructLayout {
    private static final ConcurrentMap<Integer, VkStructLayout> CACHE = new ConcurrentHashMap<>();
    static {
        System.loadLibrary("Vulkan4java");
    }

    private final String typeName;
    private final long size;
    private final long alignment;
    private final String[] memberNames;
    private final long[] memberOffsets;
    private final long[] memberSizes;

    private VkStructLayout(String typeName, long[] values, String[] memberNames) {
        if (values == null || values.length != memberNames.length * 2 + 2) {
            throw new IllegalArgumentException("Invalid native ABI layout for " + typeName);
        }
        this.typeName = typeName;
        this.size = values[0];
        this.alignment = values[1];
        this.memberNames = memberNames.clone();
        this.memberOffsets = new long[memberNames.length];
        this.memberSizes = new long[memberNames.length];
        for (int i = 0; i < memberNames.length; i++) {
            this.memberOffsets[i] = values[2 + i * 2];
            this.memberSizes[i] = values[3 + i * 2];
        }
        if (size <= 0 || alignment <= 0) {
            throw new IllegalStateException("Native ABI returned an invalid layout for " + typeName);
        }
    }

    /** Queries the ABI layout for a generated registry type index. */
    public static VkStructLayout query(int typeIndex) {
        Integer key = Integer.valueOf(typeIndex);
        VkStructLayout cached = CACHE.get(key);
        if (cached != null) {
            return cached;
        }

        String name = VkStructRegistry.typeName(typeIndex);
        String[] members = VkStructRegistry.memberNames(typeIndex);
        long[] values = nativeGetLayout(name);
        if (values == null) {
            throw new UnsupportedOperationException(
                    "Vulkan type is not available in this native build: " + name);
        }
        VkStructLayout created = new VkStructLayout(name, values, members);
        VkStructLayout previous = CACHE.putIfAbsent(key, created);
        return previous == null ? created : previous;
    }

    public String typeName() { return typeName; }
    public long size() { return size; }
    public long alignment() { return alignment; }

    /** Returns the byte offset for a member, or -1 for a C bitfield. */
    public long memberOffset(int memberIndex) {
        if (memberIndex < 0 || memberIndex >= memberOffsets.length) {
            throw new IndexOutOfBoundsException("member index: " + memberIndex);
        }
        return memberOffsets[memberIndex];
    }

    /** Returns the native byte size of a member, or -1 for a C bitfield. */
    public long memberSize(int memberIndex) {
        if (memberIndex < 0 || memberIndex >= memberSizes.length) {
            throw new IndexOutOfBoundsException("member index: " + memberIndex);
        }
        return memberSizes[memberIndex];
    }

    /** Returns the byte offset for a named member. */
    public long memberOffset(String memberName) {
        if (memberName == null) throw new NullPointerException("memberName");
        for (int i = 0; i < memberNames.length; i++) {
            if (memberNames[i].equals(memberName)) return memberOffsets[i];
        }
        throw new IllegalArgumentException(typeName + " has no member named " + memberName);
    }

    public long memberSize(String memberName) {
        if (memberName == null) throw new NullPointerException("memberName");
        for (int i = 0; i < memberNames.length; i++) {
            if (memberNames[i].equals(memberName)) return memberSizes[i];
        }
        throw new IllegalArgumentException(typeName + " has no member named " + memberName);
    }

    public int memberCount() { return memberNames.length; }

    private static native long[] nativeGetLayout(String typeName);
}
