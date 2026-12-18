# Vulkan4java

**Vulkan4java** is a Java-first, low-level Vulkan binding for Android. It exposes Vulkan's native API through Java declarations and JNI while preserving Vulkan's explicit programming model. It is a bridge to the system Vulkan loader, **not a renderer, game engine, or device-feature validation layer**.

## Identity and target

| Item | Value |
|---|---|
| Java package | `com.valoplay.flux` |
| Native library | `Vulkan4java` (`libVulkan4java.so`) |
| Initial Android ABI | `arm64-v8a` (AArch64 only) |
| Minimum Android API used by CI | 26 |
| Native language | C++17, internal JNI implementation only |
| Vulkan loader | Android system Vulkan loader |
| Registry source | Official Khronos `vk.xml` |

Do not rename the Java package or native library without updating Java loading, JNI symbols, CMake, generated sources, CI, and consuming applications together.

## Architecture

```text
Flux Studio / Java application
          |
          v
  com.valoplay.flux Java API
  - VkCommands / VkDispatch
  - typed Vk* struct and union wrappers
  - VkStructView / VkStructLayout
  - NativeMemory / NativeMemoryBlock
  - VkStructChain
          |
          v
       JNI layer
          |
          v
 Android system Vulkan loader (libvulkan.so)
          |
          v
      Vulkan driver
```

The Java API is the application-facing layer. C++ exists only behind JNI to call Vulkan function pointers, manage native CPU memory, and query compiler-derived ABI facts. The consuming Flux Studio / Rhizo engine remains responsible for rendering, resource policy, device selection, synchronization strategy, and application behavior.

## Current implementation

### Command bindings

- Registry-driven Java native declarations and matching JNI wrappers are generated from Khronos `vk.xml`.
- Every generated command has a raw overload accepting an explicit native function address and a dispatch-aware overload accepting `VkDispatch`.
- Dispatch resolution distinguishes global, instance, and device command domains.
- Android platform-protected declarations are included only when their required platform macros are enabled.
- Latest verified baseline: 851 registry commands, 787 Android command bindings, and 64 declarations excluded by platform/beta protection. The exact counts can change as Khronos updates the registry.

The binding does not claim that every Vulkan extension is enabled on a device. Applications must query runtime capabilities and enable the required extensions/features through Vulkan itself.

### Native CPU memory

`NativeMemory` and `NativeMemoryBlock` allocate aligned **host CPU memory** for Vulkan structures, arrays, and data buffers. They do not allocate GPU memory; GPU allocations still use `vkAllocateMemory` / `vkFreeMemory`.

- Allocations are zero-initialized by default.
- `NativeMemoryBlock` is `AutoCloseable`; keep it open while native calls use its address.
- Direct `ByteBuffer` views cannot be revoked after being handed to Java. Never access a view after its owner is closed.
- The initial target is 64-bit Android, so native pointer slots are 8 bytes.

### Typed Vulkan structures and unions

The struct generator emits a Java wrapper for each Vulkan struct/union in the selected Vulkan registry surface, plus registry metadata and a native ABI query source.

- `VkStructLayout.query(typeIndex)` reads `sizeof`, `alignof`, member `offsetof`, and member byte sizes compiled against the actual Vulkan headers and target ABI.
- `VkStructView` provides bounds-checked scalar, pointer, and fixed-array access.
- Generated classes such as `VkApplicationInfo` and `VkPhysicalDeviceFeatures2` provide named Java types and stable member-index constants.
- Union members share the native union storage; use the corresponding member index and accessor for the active member.
- C bitfields report offset and size as `-1`. Their bit positions are implementation-defined and are not exposed as portable field offsets.
- Platform-protected types are available only when the matching platform macro is enabled in the native build.

**Never calculate Vulkan structure sizes or offsets manually, and never reuse ABI data across ABIs or incompatible header revisions.** The metadata in `vk.xml` describes declarations; the C compiler supplies the actual layout.

### Runtime extension discovery

`VulkanCapabilities.getInstanceLayers()` returns the instance layer names exposed by the active loader. `getInstanceExtensions()` and `getDeviceExtensions(physicalDevice)` return globally exposed extensions. The overloads accepting `layerName` query extensions exposed by that named layer.

The native bridge performs the Vulkan count/data enumeration sequence and retries if a list changes during enumeration. The Java helpers return names only; they do not enable layers or extensions, enable feature bits, select a device, or guarantee that a requested workflow is supported. The application remains responsible for passing enabled layer/extension names and feature structures through the normal Vulkan instance/device creation calls.

### Android Surface ownership

On Android, `AndroidNativeWindow.fromSurface(surface)` retains an `ANativeWindow` reference from a live `android.view.Surface`. Its native address can be written to the `window` member of `VkAndroidSurfaceCreateInfoKHR` before calling the generated `vkCreateAndroidSurfaceKHR` binding. Keep the owner open while the Vulkan surface uses the window, and close it when that ownership is no longer needed. This wrapper releases only its retained native-window reference; it does not destroy the Java `Surface` or the Vulkan surface.

### Android HardwareBuffer ownership

On Android API 26+, `AndroidHardwareBuffer.fromHardwareBuffer(hardwareBuffer)` obtains an independent native reference to a Java `android.hardware.HardwareBuffer`. Use `getAddress()` for the `buffer` member of `VkImportAndroidHardwareBufferInfoANDROID` or another Vulkan structure that accepts an `AHardwareBuffer*`. Keep the wrapper open while host Vulkan calls may reference the buffer, then close it to release this wrapper's reference. It does not close the Java object, allocate a buffer, or import Vulkan device memory by itself; memory import/export still uses the corresponding Vulkan extension commands and structures.

### pNext chains

`VkStructChain` links extension structures to a root structure. It checks the extension's `structextends` relationship, rejects already-linked nodes, and respects the registry's duplicate policy. It borrows native memory blocks and clears links on close; it never owns or frees those blocks.

This is structural chain construction only. It does not imply that a device supports or has enabled the extension represented by a node.

## Repository layout

- `java/com/valoplay/flux/` — public Java API, memory helpers, struct views, and generated wrapper output.
- `native/src/` — JNI bridge and native memory implementation.
- `native/include/` — internal native headers.
- `native/generated/` — generated JNI command and struct-layout sources (created during generation/CI).
- `generator/generate.py` — command and registry generator.
- `generator/generate_struct_metadata.py` — struct/union metadata, typed Java wrapper, and ABI-query generator.
- `generator/tests/` — generator and memory-layer tests.
- `.github/workflows/registry-generator.yml` — host checks, Java compilation, Android NDK build, and artifact packaging.

## Generate from Khronos headers

Use the `vk.xml` and headers from the **same Vulkan-Headers checkout**:

```sh
python3 generator/generate.py --registry path/to/Vulkan-Headers/registry/vk.xml --out-dir .
python3 generator/generate_struct_metadata.py --registry path/to/Vulkan-Headers/registry/vk.xml --out-dir .
```

The struct generator writes:

- `vk-struct-metadata.json`
- `vk-struct-generated-files.json`
- `java/com/valoplay/flux/VkStructRegistry.java` and its chunk classes
- one typed `Vk*.java` wrapper for each supported struct/union
- `native/generated/vk_struct_layouts.cpp`

The command generator writes the command inventory, Java command declarations, JNI command source, and coverage report. Generated files are outputs: change the generator or source metadata, not generated output by hand.

## Build and verification

The CI workflow:

1. Downloads one Vulkan-Headers archive and uses its matching `vk.xml` and headers.
2. Runs Python unit tests and generates command and struct bindings.
3. Compiles JNI and generated ABI-query sources against host Vulkan/JNI headers.
4. Compiles the Java API and all generated typed wrapper classes.
5. Builds `libVulkan4java.so` with Android NDK r30 for `arm64-v8a`.
6. Runs a diagnostic host-JVM microbenchmark comparing per-access `ByteBuffer` duplication with a cached view. Its output is informational, has no timing threshold, and is not an Android-device performance claim.
7. Packages Java sources, generated native sources, metadata, coverage, and the Android shared library as the `Vulkan4java-Android-arm64-bindings` workflow artifact.

For an Android CMake build, configure `native/CMakeLists.txt` with the Android NDK toolchain, `ANDROID_ABI=arm64-v8a`, and `VULKAN_HEADERS_DIR` pointing to the matching Vulkan-Headers include directory. Generate `native/generated/vk_commands_jni.cpp` and `native/generated/vk_struct_layouts.cpp` before configuring.

## Rules for future contributors and coding agents

1. Preserve `com.valoplay.flux` and `Vulkan4java`; they are integration contracts.
2. Treat Khronos `vk.xml` and matching Vulkan C headers as the source of truth. Do not invent signatures, struct layouts, enum values, or offsets.
3. Keep the bridge low-level. Do not add a renderer, engine, device policy, or application-specific behavior here.
4. Keep Vulkan runtime capability discovery in Java-facing Vulkan calls. Do not confuse compile-time declaration availability with device support.
5. Preserve pointer depth, constness, array dimensions, aliases, union semantics, platform guards, dispatch domain, and native ownership/lifetime rules.
6. Never silently omit a command or structure. Report platform/beta exclusions and unsupported declarations explicitly.
7. Update tests and CI whenever generator behavior or Java/JNI ABI changes.
8. Validate both host compilation and the Android `arm64-v8a` shared-library build before calling a change complete.
9. Keep native CPU memory distinct from Vulkan GPU memory. Do not close a block while Vulkan or JNI is using it.
10. When changing a generated output, make the change in its generator and regenerate from the same registry/header revision.

## Development roadmap

The project is split into seven stages. A stage is complete only after its implementation and required CI checks pass.

1. **Command binding and generator — complete.** Registry-driven Java/JNI command generation, dispatch-aware overloads, and Android platform filtering.
2. **Native memory layer — complete.** Aligned host-memory allocation, ownership, direct-buffer views, and lifecycle handling.
3. **Typed Java API — complete.** Struct/union wrappers, compiler-derived ABI layouts, checked field views, and pNext chain construction.
4. **Extensions and Android integration — complete.** Instance-layer discovery, global and layer-scoped instance/device extension enumeration, Android surface command/structure coverage, retained `ANativeWindow` and `AHardwareBuffer` Java owners, and generated Android hardware-buffer import/export bindings. CI verifies the generated API and builds the Android `arm64-v8a` library.
5. **JNI optimization and performance — complete.** Cache compiler-derived ABI layouts and typed structure buffer/registry metadata views; make native-memory open-state reads lock-free; remove global monitor contention from dispatch-address cache hits; reduce redundant capability-array copies; use scoped JNI string access; and add a host-JVM diagnostic benchmark. CI host measurements are informational only and do not claim Android-device performance gains. Do not claim Android performance gains without device measurements.
6. **Testing and stabilization — not started.** Expand automated coverage and perform real Android-device/driver integration tests.
7. **Release 1.0 — not started.** Finalize compatibility policy, versioning, documentation, artifacts, and release packaging.

Host compilation and Android NDK builds are not substitutes for tests on physical Android devices. No specific device/driver compatibility is claimed until such runtime testing has been performed.

## License

License selection is pending. Do not assume the repository is licensed for redistribution until a `LICENSE` file is added.
