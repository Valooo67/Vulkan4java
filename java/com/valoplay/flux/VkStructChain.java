package com.valoplay.flux;

import java.util.ArrayList;
import java.util.List;

/**
 * Builds a pNext chain rooted at a Vulkan base structure.
 *
 * <p>The chain borrows all NativeMemoryBlocks. Close the chain before closing
 * any block in it. It clears the links but never frees caller-owned memory.</p>
 */
public final class VkStructChain implements AutoCloseable {
    private final VkStructView root;
    private final List<VkStructView> nodes = new ArrayList<>();
    private VkStructView tail;
    private boolean closed;

    public VkStructChain(VkStructView root) {
        if (root == null) throw new NullPointerException("root");
        if (VkStructRegistry.pNextMemberIndex(root.typeIndex()) < 0) {
            throw new IllegalArgumentException(root.typeName() + " cannot be a pNext chain root");
        }
        if (root.getPointer(VkStructRegistry.pNextMemberIndex(root.typeIndex())) != 0L) {
            throw new IllegalArgumentException("Root pNext must be null before chain assembly");
        }
        this.root = root;
        this.tail = root;
    }

    /** Appends an extension structure compatible with the original chain root. */
    public VkStructChain append(VkStructView extension) {
        ensureOpen();
        if (extension == null) throw new NullPointerException("extension");
        if (extension == root || extension.address() == root.address()) {
            throw new IllegalArgumentException("Root memory cannot be appended to itself");
        }

        int nextIndex = VkStructRegistry.pNextMemberIndex(extension.typeIndex());
        if (nextIndex < 0) {
            throw new IllegalArgumentException(extension.typeName() + " has no pNext member");
        }
        if (extension.getPointer(nextIndex) != 0L) {
            throw new IllegalArgumentException(extension.typeName()
                    + " already has a pNext link; detach it before appending");
        }

        String supportedRoots = VkStructRegistry.structExtends(extension.typeIndex());
        String canonicalRoot = canonicalName(root);
        boolean compatible = false;
        for (String candidate : supportedRoots.split(",")) {
            if (candidate.trim().equals(canonicalRoot)) {
                compatible = true;
                break;
            }
        }
        if (!compatible) {
            throw new IllegalArgumentException(extension.typeName()
                    + " does not declare structextends for " + root.typeName());
        }

        String extensionCanonical = canonicalName(extension);
        for (VkStructView existing : nodes) {
            if (existing.address() == extension.address()) {
                throw new IllegalArgumentException("A native structure cannot appear twice in one chain");
            }
            if (canonicalName(existing).equals(extensionCanonical)
                    && !Boolean.parseBoolean(
                            VkStructRegistry.allowDuplicate(extension.typeIndex()))) {
                throw new IllegalArgumentException("Duplicate pNext structure: "
                        + extension.typeName());
            }
        }

        tail.setNext(extension);
        nodes.add(extension);
        tail = extension;
        return this;
    }

    public VkStructView root() { return root; }
    public int size() { return nodes.size(); }

    private static String canonicalName(VkStructView view) {
        String alias = VkStructRegistry.alias(view.typeIndex());
        return alias == null || alias.isEmpty() ? view.typeName() : alias;
    }

    private void ensureOpen() {
        if (closed) throw new IllegalStateException("pNext chain is closed");
    }

    /** Clears all pNext links. The caller still owns every native memory block. */
    @Override
    public void close() {
        if (closed) return;
        for (VkStructView node : nodes) {
            node.setNext(null);
        }
        root.setNext(null);
        closed = true;
    }
}
