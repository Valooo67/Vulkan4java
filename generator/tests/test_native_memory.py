import pathlib
import unittest


ROOT = pathlib.Path(__file__).parents[2]


class NativeMemoryLayerTest(unittest.TestCase):
    def test_java_memory_api_exposes_aligned_owned_blocks(self):
        source = (ROOT / "java/com/valoplay/flux/NativeMemory.java").read_text(encoding="utf-8")
        for token in (
            "allocate(long size)",
            "allocate(long size, int alignment)",
            "allocateUninitialized(long size, int alignment)",
            "allocatePointerArray(int pointerCount)",
            "nativeAllocate(long size, int alignment, boolean zeroed)",
            "nativeCreateByteBuffer(long address, int capacity)",
            "alignment must be a power of two",
        ):
            self.assertIn(token, source)

    def test_memory_block_has_explicit_lifetime_and_bounded_views(self):
        source = (ROOT / "java/com/valoplay/flux/NativeMemoryBlock.java").read_text(encoding="utf-8")
        for token in (
            "implements AutoCloseable",
            "private volatile long address",
            "public long address()",
            "public boolean isOpen()",
            "public synchronized ByteBuffer buffer()",
            "public synchronized ByteBuffer slice(int offset, int length)",
            "public synchronized long getPointer(int index)",
            "public synchronized void putPointer(int index, long pointer)",
            "Pointer slot is outside this allocation",
            "public synchronized void close()",
            "NativeMemory.free(allocation)",
            "Native memory block is closed",
        ):
            self.assertIn(token, source)

    def test_native_allocator_checks_alignment_and_uses_direct_buffers(self):
        source = (ROOT / "native/src/native_memory.cpp").read_text(encoding="utf-8")
        for token in (
            "posix_memalign(",
            "std::free(",
            "env->NewDirectByteBuffer(",
            "alignment & (alignment - 1)",
            "std::memset(",
        ):
            self.assertIn(token, source)


if __name__ == "__main__":
    unittest.main()
