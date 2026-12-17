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


## Current implementation

`generate.py` is the first executable stage. It reads a local Khronos `vk.xml`
and emits:

- `vk-registry.json`: deterministic inventory of types, commands, enum values,
  core feature blocks, extensions, platforms, tags, and command parameter metadata;
- `java/com/valoplay/flux/VkRegistry.java`: a Java-side registry inventory.

Run it with Python 3.10 or newer:

```sh
python3 generator/generate.py --registry generator/registry/vk.xml --out-dir build/generated
```

The generated `VkRegistry` is intentionally metadata only. It is not presented as
a complete callable binding. JNI signatures, ABI-safe struct marshalling, dispatch
tables, and extension enablement are subsequent generator stages. The parser
fails on unknown structural elements and unresolved references rather than
silently claiming complete coverage.
