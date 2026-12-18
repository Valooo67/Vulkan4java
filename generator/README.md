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

CI compiles the generator, runs unit tests, generates bindings from Khronos `vk.xml`, compiles Java and JNI against matching Vulkan headers, and builds the Android `arm64-v8a` shared library. Successful compilation verifies declaration compatibility; it does not replace runtime testing on Android devices.
