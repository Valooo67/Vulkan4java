# Registry-driven generator

The binding generator will consume the official Khronos `vk.xml` registry and emit Java API declarations plus native JNI dispatch code.

## Required generator behavior

1. Parse core Vulkan types, aliases, bitmasks, enums, handles, structs, unions, function pointers, and commands.
2. Respect `feature` and `extension` require/remove blocks.
3. Preserve command parameter order, pointer depth, constness, array-length metadata, optionality, and return types.
4. Generate ABI-correct native layouts; never assume Java object layout matches C.
5. Generate dispatch through `vkGetInstanceProcAddr` / `vkGetDeviceProcAddr` where required.
6. Emit a machine-readable coverage report distinguishing generated, intentionally unsupported, and platform-conditional declarations.
7. Make generation deterministic and fail on unknown registry constructs rather than silently dropping them.

The registry should be obtained from the KhronosGroup/Vulkan-Docs repository and pinned to a recorded commit or tag for reproducible builds.

No generated output is checked in until the generator can validate its output against the selected registry revision.
