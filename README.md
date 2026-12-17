# Vulkan4java

A Java-first, low-level Vulkan binding for Android. The project aims to expose Vulkan's native API semantics to Java with minimal abstraction, using JNI and the system Vulkan loader.

**Application Java package:** `com.valoplay.flux`  
**Native library:** `Vulkan4java`  
**Initial target:** Android ARM64 (AArch64)

## Project status

Early development. The JNI surface currently covers core setup, buffers, images, memory, command buffers, synchronization, samplers, and basic recording/transfer commands. It is **not yet a complete Vulkan binding**.

The long-term compatibility target is generated coverage of Vulkan core commands, types, constants, and extensions from the official Khronos Vulkan XML Registry. Unsupported commands must never be silently represented as implemented.

As checked against the Khronos registry on 2026-12-17, it contains **881 command entries**: 773 command prototypes and 108 alias entries. The generated registry inventory parses all 881 entries. The hand-written Android JNI surface currently exposes 54 Vulkan command methods; 39 of them were added in the image/command/synchronization batch. This is still partial coverage.

## Design goals

- Preserve Vulkan's explicit, low-level programming model.
- Generate Java declarations and JNI/native dispatch from the Khronos registry.
- Keep Vulkan handles, structures, flags, and result codes faithful to the native API.
- Load the Android system Vulkan loader at runtime; do not bundle a vendor driver.
- Discover device capabilities and extensions at runtime.
- Keep all application-facing Java code in the `com.valoplay.flux` package.
- Avoid requiring application-side C/C++ in projects that consume the Java API.
- JNI struct parameters are raw native addresses (`long`); the caller must provide ABI-correct storage. Typed Java structs and safer memory ownership remain in progress.

## Repository layout

- `java/` — Java-facing API.
- `native/` — JNI and Vulkan loader implementation.
- `generator/` — registry-driven binding generator.
- `tests/` — API and device compatibility tests.
- `examples/` — minimal usage examples.

## Build

Open the repository as an Android NDK/CMake native project or integrate `native/CMakeLists.txt` into an Android Gradle project. The Android NDK must provide Vulkan headers and the platform Vulkan loader library.

The native target is configured for `arm64-v8a`. Java sources are plain Java and can be added to an Android application using package `com.valoplay.flux`.

## License

License selection is pending. Do not assume this project is licensed for redistribution until a LICENSE file is added.
