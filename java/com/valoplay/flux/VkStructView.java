package com.valoplay.flux;

import java.nio.ByteBuffer;

/**
 * Bounds-checked view over one native Vulkan structure or union.
 *
 * <p>The view does not own its NativeMemoryBlock. The block must remain open
 * for the entire lifetime of this view and any Vulkan call using its address.</p>
 */
public class VkStructView {
    private final int typeIndex;
    private final NativeMemoryBlock memory;
    // One duplicate per typed view, rather than one allocation per field access.
    private final ByteBuffer view;
    private final VkStructLayout layout;
    private final String[] memberNames;
    private final String[] memberTypes;
    private final boolean[] memberConstFlags;
    private final boolean[] memberOptionalFlags;
    private final int[] pointerDepths;
    private final String[] arrayDimensions;

    protected VkStructView(int typeIndex, NativeMemoryBlock memory) {
        this(typeIndex, memory, VkStructLayout.query(typeIndex));
    }

    private VkStructView(int typeIndex, NativeMemoryBlock memory, VkStructLayout layout) {
        validateMemory(typeIndex, memory, layout);
        this.typeIndex = typeIndex;
        this.memory = memory;
        this.view = memory.buffer();
        this.layout = layout;
        this.memberNames = VkStructRegistry.memberNames(typeIndex);
        this.memberTypes = VkStructRegistry.memberTypes(typeIndex);
        this.memberConstFlags = VkStructRegistry.memberIsConst(typeIndex);
        this.memberOptionalFlags = VkStructRegistry.memberIsOptional(typeIndex);
        this.pointerDepths = VkStructRegistry.memberPointerDepths(typeIndex);
        this.arrayDimensions = VkStructRegistry.memberArrayDimensions(typeIndex);
    }

    private static void validateMemory(int typeIndex, NativeMemoryBlock memory,
                                       VkStructLayout layout) {
        if (memory == null) throw new NullPointerException("memory");
        if (!memory.isOpen()) {
            throw new IllegalStateException("Native memory block is closed");
        }
        if (memory.size() < layout.size()) {
            throw new IllegalArgumentException("Block is smaller than " + layout.typeName());
        }
        long address = memory.address();
        if (address == 0L || address % layout.alignment() != 0L) {
            throw new IllegalArgumentException("Block does not satisfy " + layout.typeName()
                    + " alignment of " + layout.alignment());
        }
        if (VkStructRegistry.typeKind(typeIndex) == null) {
            throw new IllegalArgumentException("Unknown Vulkan structure type: " + typeIndex);
        }
    }

    public static VkStructView wrap(int typeIndex, NativeMemoryBlock memory) {
        VkStructLayout layout = VkStructLayout.query(typeIndex);
        return new VkStructView(typeIndex, memory, layout);
    }

    /** Allocates correctly sized and aligned CPU memory for a registry type. */
    public static NativeMemoryBlock allocateMemory(int typeIndex) {
        VkStructLayout layout = VkStructLayout.query(typeIndex);
        return NativeMemory.allocate(layout.size(), Math.toIntExact(Math.max(Long.BYTES, layout.alignment())));
    }

    public int typeIndex() { return typeIndex; }
    public String typeName() { return layout.typeName(); }
    public long address() { return memory.address(); }
    public long size() { return layout.size(); }
    public long alignment() { return layout.alignment(); }
    public int memberCount() { return memberNames.length; }

    public int memberIndex(String name) {
        if (name == null) throw new NullPointerException("name");
        for (int i = 0; i < memberNames.length; i++) {
            if (memberNames[i].equals(name)) return i;
        }
        throw new IllegalArgumentException(typeName() + " has no member named " + name);
    }

    public long memberOffset(int memberIndex) { return layout.memberOffset(memberIndex); }
    public long memberOffset(String name) { return layout.memberOffset(name); }
    public long memberSize(int memberIndex) { return layout.memberSize(memberIndex); }
    public long memberSize(String name) { return layout.memberSize(name); }
    public String memberName(int memberIndex) {
        checkMemberIndex(memberIndex);
        return memberNames[memberIndex];
    }

    public boolean memberIsConst(int memberIndex) {
        checkMemberIndex(memberIndex);
        return memberConstFlags[memberIndex];
    }

    public boolean memberIsOptional(int memberIndex) {
        checkMemberIndex(memberIndex);
        return memberOptionalFlags[memberIndex];
    }

    /** Reads an 8-bit integer field. Use Byte.toUnsignedInt for uint8_t values. */
    public byte getByte(int memberIndex) {
        requireInteger(memberIndex, Byte.BYTES);
        return view.get(offset(memberIndex));
    }

    public void putByte(int memberIndex, byte value) {
        requireInteger(memberIndex, Byte.BYTES);
        view.put(offset(memberIndex), value);
    }

    /** Reads a 16-bit integer field. Use Short.toUnsignedInt for uint16_t values. */
    public short getShort(int memberIndex) {
        requireInteger(memberIndex, Short.BYTES);
        return view.getShort(offset(memberIndex));
    }

    public void putShort(int memberIndex, short value) {
        requireInteger(memberIndex, Short.BYTES);
        view.putShort(offset(memberIndex), value);
    }

    public byte getByte(String memberName) { return getByte(memberIndex(memberName)); }
    public void putByte(String memberName, byte value) { putByte(memberIndex(memberName), value); }
    public short getShort(String memberName) { return getShort(memberIndex(memberName)); }
    public void putShort(String memberName, short value) { putShort(memberIndex(memberName), value); }

    public int getInt(int memberIndex) {
        requireInteger(memberIndex, Integer.BYTES);
        return view.getInt(offset(memberIndex));
    }

    public void putInt(int memberIndex, int value) {
        requireInteger(memberIndex, Integer.BYTES);
        view.putInt(offset(memberIndex), value);
    }

    public int getInt(String memberName) { return getInt(memberIndex(memberName)); }
    public void putInt(String memberName, int value) { putInt(memberIndex(memberName), value); }

    public long getLong(int memberIndex) {
        requireInteger(memberIndex, Long.BYTES);
        return view.getLong(offset(memberIndex));
    }

    public void putLong(int memberIndex, long value) {
        requireInteger(memberIndex, Long.BYTES);
        view.putLong(offset(memberIndex), value);
    }

    public long getLong(String memberName) { return getLong(memberIndex(memberName)); }
    public void putLong(String memberName, long value) { putLong(memberIndex(memberName), value); }

    public float getFloat(int memberIndex) {
        requireScalar(memberIndex, Float.BYTES);
        if (!"float".equals(memberTypes[memberIndex])) {
            throw new IllegalArgumentException("Member is not a float");
        }
        return view.getFloat(offset(memberIndex));
    }

    public void putFloat(int memberIndex, float value) {
        requireScalar(memberIndex, Float.BYTES);
        if (!"float".equals(VkStructRegistry.memberTypes(typeIndex)[memberIndex])) {
            throw new IllegalArgumentException("Member is not a float");
        }
        view.putFloat(offset(memberIndex), value);
    }

    public double getDouble(int memberIndex) {
        requireScalar(memberIndex, Double.BYTES);
        if (!"double".equals(VkStructRegistry.memberTypes(typeIndex)[memberIndex])) {
            throw new IllegalArgumentException("Member is not a double");
        }
        return view.getDouble(offset(memberIndex));
    }

    public void putDouble(int memberIndex, double value) {
        requireScalar(memberIndex, Double.BYTES);
        if (!"double".equals(VkStructRegistry.memberTypes(typeIndex)[memberIndex])) {
            throw new IllegalArgumentException("Member is not a double");
        }
        view.putDouble(offset(memberIndex), value);
    }

    public long getPointer(int memberIndex) {
        requirePointer(memberIndex);
        return view.getLong(offset(memberIndex));
    }

    public void putPointer(int memberIndex, long address) {
        requirePointer(memberIndex);
        view.putLong(offset(memberIndex), address);
    }

    public long getPointer(String memberName) { return getPointer(memberIndex(memberName)); }
    public void putPointer(String memberName, long address) {
        putPointer(memberIndex(memberName), address);
    }

    /** Returns a bounded view of an inline array member. */
    public ByteBuffer arrayBytes(int memberIndex) {
        checkMemberIndex(memberIndex);
        if (pointerDepths[memberIndex] != 0 || arrayDimensions[memberIndex].isEmpty()) {
            throw new IllegalArgumentException("Member is not an inline fixed array");
        }
        long bytes = layout.memberSize(memberIndex);
        if (bytes < 0 || bytes > Integer.MAX_VALUE) {
            throw new IllegalStateException("Invalid array member size");
        }
        return memory.slice(offset(memberIndex), (int) bytes);
    }

    /** Links another structure through this structure's pNext member. */
    public void setNext(VkStructView next) {
        int pNext = VkStructRegistry.pNextMemberIndex(typeIndex);
        if (pNext < 0) throw new IllegalStateException(typeName() + " has no pNext member");
        if (next == null) {
            putPointer(pNext, 0L);
            return;
        }
        putPointer(pNext, next.address());
    }

    public ByteBuffer arrayBytes(String memberName) {
        return arrayBytes(memberIndex(memberName));
    }

    private int offset(int memberIndex) {
        if (!memory.isOpen()) {
            throw new IllegalStateException("Native memory block is closed");
        }
        long offset = layout.memberOffset(memberIndex);
        if (offset < 0 || offset > Integer.MAX_VALUE) {
            throw new IllegalStateException("Member has no addressable byte offset");
        }
        return (int) offset;
    }

    private void requireInteger(int memberIndex, int expectedSize) {
        requireScalar(memberIndex, expectedSize);
        String type = VkStructRegistry.memberTypes(typeIndex)[memberIndex];
        if ("float".equals(type) || "double".equals(type)) {
            throw new IllegalArgumentException("Floating-point member requires a float accessor");
        }
    }

    private void requireScalar(int memberIndex, int expectedSize) {
        checkMemberIndex(memberIndex);
        if (pointerDepths[memberIndex] != 0 || !arrayDimensions[memberIndex].isEmpty()
                || layout.memberSize(memberIndex) != expectedSize) {
            throw new IllegalArgumentException("Member has an incompatible native representation");
        }
    }

    private void requirePointer(int memberIndex) {
        checkMemberIndex(memberIndex);
        if (pointerDepths[memberIndex] == 0 || layout.memberSize(memberIndex) != Long.BYTES) {
            throw new IllegalArgumentException("Member is not a native pointer");
        }
    }

    private void checkMemberIndex(int memberIndex) {
        if (memberIndex < 0 || memberIndex >= memberNames.length) {
            throw new IndexOutOfBoundsException("member index: " + memberIndex);
        }
    }
}
