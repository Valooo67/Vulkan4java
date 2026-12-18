# Registry-driven Vulkan binding generator

The generator consumes the official Khronos `vk.xml` registry and emits raw Java native declarations plus matching JNI dispatch wrappers for Android.

## Outputs

- `vk-registry.json` — parsed registry inventory, aliases, metadata, core features and extensions.
- `java/com/valoplay/flux/VkRegistry.java` — Java registry inventory.
- `java/com/valoplay/flux/VkCommands.java` — generated low-level Java native methods.
- `native/generated/vk_commands_jni.cpp` — matching JNI implementations using Vulkan PFN function types.
- `vk-binding-coverage.json` — registry, Android-included, platform-excluded, Java and JNI counts.

## Generate

```sh
python3 generator/generate.py --registry path/to/vk.xml --out-dir .
```

`VkCommands` exposes two overloads for every generated command: a raw native overload that accepts an explicit function address, and a dispatch-aware Java overload that accepts `VkDispatch` and resolves the correct global, instance, or device address automatically. Vulkan parameters remain Java primitives or native addresses. Structs, arrays and output buffers must be allocated with correct native size, alignment and lifetime by the caller. This is a binding layer, not a renderer or a device-feature validation layer.

The generator resolves command aliases before emission, filters Vulkan SC-only declarations, applies Android platform guards, checks identifiers and pointer-depth metadata, and fails if generated Java and JNI command counts differ. The coverage report lists commands excluded from the Android build instead of silently counting them as generated.

## Native CPU memory

`NativeMemory` allocates aligned CPU-side memory for Vulkan structures and data arrays. Allocations are owned by `NativeMemoryBlock` and should be closed with try-with-resources:

```java
try (NativeMemoryBlock block = NativeMemory.allocate(256, 16)) {
    long address = block.address();
    java.nio.ByteBuffer data = block.buffer();
    data.putInt(0, 0x12345678);
    // Pass address to a Vulkan command while the block remains open.
}
```

Allocations are zero-initialized by default. Use `allocateUninitialized` only when every byte will be written before it is read. Alignment must be a power of two and at least pointer-sized. `allocatePointerArray(count)` creates a zeroed array of 64-bit native pointer slots for the Android `arm64-v8a` target; `putPointer(index, address)` and `getPointer(index)` provide bounds-checked access, with zero representing a null pointer. Direct ByteBuffer views are limited to Java's signed-int capacity; larger native allocations are rejected rather than truncated. Never use a ByteBuffer view or native address after its block is closed. Java cannot revoke duplicate or sliced direct buffers already handed to callers, so lifetime discipline remains the caller's responsibility. Do not close a block while Vulkan or another native call is accessing it.

This allocator manages host CPU memory only. Vulkan device memory remains managed by `vkAllocateMemory` / `vkFreeMemory`.

CI compiles the generator, runs unit tests, generates bindings from Khronos `vk.xml`, compiles Java and JNI against matching Vulkan headers, and builds the Android `arm64-v8a` shared library. Successful compilation verifies declaration compatibility; it does not replace runtime testing on Android devices.


## Stage 3 foundation: struct and union schema metadata

Run the registry schema generator after the command generator:

```sh
python3 generator/generate_struct_metadata.py --registry path/to/vk.xml --out-dir .
```

It emits `vk-struct-metadata.json` and `java/com/valoplay/flux/VkStructRegistry.java`. The metadata records Vulkan struct/union names, member names and C declarations, aliases, struct extension relationships, and the registry positions of `sType` and `pNext`. This is a schema inventory for the typed API generator to consume.

**Important ABI boundary:** this output deliberately does not invent `sizeof`, alignment, or member offsets. Those are compiler/target-header facts and must be generated or queried from the actual Android NDK/Vulkan headers for the selected ABI before typed field access is exposed. A Java schema entry is not itself proof that a platform-guarded type is available on every Android build. Union members are represented as alternative declarations, not as sequential storage.


### Typed registry metadata output

The struct metadata generator emits a compact public facade, `VkStructRegistry`, plus package-private `VkStructRegistryPartN` data holders. The registry is split into small chunks to stay below the JVM per-class static-initializer bytecode limit when processing the complete Khronos registry. Query metadata by type index using `typeName`, `typeKind`, `memberNames`, `memberDeclarations`, `memberTypes`, `memberPointerDepths`, `memberArrayDimensions`, `sTypeMemberIndex`, and `pNextMemberIndex`. Do not assume registry metadata supplies native ABI offsets, sizes, or alignments.


### Target ABI layout queries

The struct metadata generator also emits `native/generated/vk_struct_layouts.cpp`. This source uses `sizeof`, `alignof`, and `offsetof` against the exact Vulkan headers used by the native build; no layout values are guessed from XML. `VkStructLayout.query(typeIndex)` returns the compiled size, alignment, and member offsets for a type available in that build. Platform-protected types return an unsupported-type error when their protection macro is not enabled. Bitfield offsets are reported as `-1` because C++ does not permit `offsetof` on bitfields. Layout data is specific to the native ABI and Vulkan header revision; do not reuse arm64 values for another ABI.

The generated native query also reports the exact byte size of each member. `VkStructView.wrap(typeIndex, block)` exposes bounds-checked scalar and pointer reads/writes, fixed-array byte views, and `pNext` linking. `VkStructView.allocateMemory(typeIndex)` allocates a block using the queried size and alignment. The view does not own the block: keep it open until all native calls using the structure have finished. Scalar accessors require the exact native field width; pointer accessors require an actual pointer field. C bitfields deliberately report offset and size as `-1`, because portable C++ reflection cannot expose their bit offsets or widths safely.

The generator emits one named Java wrapper per Vulkan struct and union (for example `VkApplicationInfo` and `VkPhysicalDeviceFeatures2`). Each wrapper exposes stable member-index constants, `wrap(NativeMemoryBlock)`, and `allocateMemory()`, while inheriting the checked scalar/pointer/array accessors from `VkStructView`. The block remains caller-owned; close it only after the wrapper and all native users are finished.

`VkStructChain` assembles compatible `pNext` nodes by checking each extension type's `structextends` metadata against the original root type, rejecting pre-linked nodes and disallowed duplicates. It borrows all blocks and clears the links on close; it never frees caller-owned native memory. This is structural chain construction, not a substitute for checking whether a device/instance enabled a given extension.
