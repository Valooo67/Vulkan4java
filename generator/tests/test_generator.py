import importlib.util
import pathlib
import re
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).parents[1] / "generate.py"
SPEC = importlib.util.spec_from_file_location("vk_generator", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)


FIXTURE = """<?xml version="1.0"?>
<registry>
  <types>
    <type category="handle"><type>VK_DEFINE_HANDLE</type>(<name>VkInstance</name>)</type>
  </types>
  <enums name="VkResult" type="enum">
    <enum name="VK_SUCCESS" value="0"/>
  </enums>
  <commands>
    <command>
      <proto><type>VkResult</type> <name>vkCreateInstance</name></proto>
      <param><type>VkInstance</type>* <name>pInstance</name></param>
    </command>
  </commands>
  <feature api="vulkan" name="VK_VERSION_1_0" number="1.0">
    <require>
      <type name="VkInstance"/>
      <command name="vkCreateInstance"/>
      <enum name="VK_SUCCESS"/>
    </require>
  </feature>
  <extensions/>
</registry>
"""


class RegistryGeneratorSmokeTest(unittest.TestCase):
    def test_inventory(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(FIXTURE, encoding="utf-8")
            result = MODULE.parse_registry(path)
        self.assertEqual(result["counts"]["types"], 1)
        self.assertEqual(result["counts"]["commands"], 1)
        self.assertEqual(result["commands"][0]["name"], "vkCreateInstance")
        self.assertEqual(result["commands"][0]["params"][0]["name"], "pInstance")

    def test_function_pointer_type_name_from_proto(self):
        xml = FIXTURE.replace(
            '</types>',
            '<type category="funcpointer"><proto><type>void</type> <name>PFN_vkTestCallback</name></proto><param><type>void</type>* <name>pUserData</name></param></type></types>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            result = MODULE.parse_registry(path)
        self.assertEqual(result["types"][1]["name"], "PFN_vkTestCallback")
        self.assertEqual(result["types"][1]["category"], "funcpointer")

    def test_feature_deprecate_block_is_preserved(self):
        xml = FIXTURE.replace(
            '</require>',
            '</require><deprecate><command name="vkCreateInstance"/></deprecate>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            result = MODULE.parse_registry(path)
        self.assertEqual(result["features"][0]["blocks"][-1]["kind"], "deprecate")
        self.assertEqual(result["features"][0]["blocks"][-1]["entries"][0]["name"], "vkCreateInstance")

    def test_nested_feature_require_entry_is_preserved(self):
        xml = FIXTURE.replace(
            '</require>',
            '</require><require><feature name="VK_VERSION_1_1"/></require>'
        ).replace(
            '</registry>',
            '<feature api="vulkan" name="VK_VERSION_1_1" number="1.1"/>'
            '</registry>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            result = MODULE.parse_registry(path)
        entry = result["features"][0]["blocks"][-1]["entries"][0]
        self.assertEqual(entry["kind"], "feature")
        self.assertEqual(entry["name"], "VK_VERSION_1_1")

    def test_comments_inside_require_blocks_are_ignored(self):
        xml = FIXTURE.replace(
            '</require>',
            '<comment>Registry note</comment></require>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            result = MODULE.parse_registry(path)
        self.assertEqual(len(result["features"][0]["blocks"][0]["entries"]), 3)

    def test_android_handle_output_pointer_and_function_pointer_return(self):
        xml = FIXTURE.replace(
            '</commands>',
            '<command><proto><type>PFN_vkVoidFunction</type> <name>vkGetTestFunction</name></proto>'
            '<param><type>VkInstance</type> <name>instance</name></param></command>'
            '<command><proto><type>VkResult</type> <name>vkGetTestBuffer</name></proto>'
            '<param><type>VkBuffer</type>* <name>pBuffer</name></param></command></commands>'
        ).replace(
            '</types>',
            '<type category="handle"><type>VK_DEFINE_NON_DISPATCHABLE_HANDLE</type>(<name>VkBuffer</name>)</type>'
            '<type category="funcpointer"><proto><type>void</type> <name>PFN_vkVoidFunction</name></proto></type></types>'
        ).replace(
            '</require>',
            '<command name="vkGetTestFunction"/><command name="vkGetTestBuffer"/></require>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            data = MODULE.parse_registry(path)
            MODULE.emit_command_bindings(data, pathlib.Path(directory))
            generated = (pathlib.Path(directory) / "native/generated/vk_commands_jni.cpp").read_text()
        self.assertIn("vk4j_pointer<VkBuffer*>(arg0)", generated)
        self.assertIn("reinterpret_cast<uintptr_t>(result)", generated)

    def test_vulkansc_duplicate_prototype_is_excluded(self):
        xml = FIXTURE.replace(
            '</commands>',
            '<command api="vulkansc"><proto><type>VkResult</type> <name>vkCreateInstance</name></proto>'
            '<param><type>VkInstance</type>* <name>pOther</name></param></command></commands>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            data = MODULE.parse_registry(path)
        self.assertEqual(len([c for c in data["commands"] if c["name"] == "vkCreateInstance"]), 1)

    def test_command_alias_chains_resolve_to_terminal_signature(self):
        commands = [
            {"name":"vkTerminal","alias":"","return_type":"VkResult","params":[{"name":"pOut","type":"VkInstance","declaration":"VkInstance*","pointer_depth":1} ]},
            {"name":"vkMiddle","alias":"vkTerminal","return_type":"","params":[]},
            {"name":"vkTop","alias":"vkMiddle","return_type":"","params":[]},
        ]
        MODULE.resolve_command_aliases(commands)
        self.assertEqual(commands[2]["return_type"], "VkResult")
        self.assertEqual(commands[2]["params"][0]["name"], "pOut")

    def test_vulkansc_only_extension_command_is_excluded(self):
        xml = FIXTURE.replace(
            '</commands>',
            '<command><proto><type>VkResult</type> <name>vkOnlyScCommand</name></proto>'
            '<param><type>VkInstance</type> <name>instance</name></param></command></commands>'
        ).replace(
            '<extensions/>',
            '<extensions><extension name="VK_SC_only" supported="vulkansc"><require>'
            '<command name="vkOnlyScCommand"/></require></extension></extensions>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            data = MODULE.parse_registry(path)
        self.assertNotIn("vkOnlyScCommand", {c["name"] for c in data["commands"]})

    def test_declaration_parser_preserves_pointer_qualifiers_and_array_extents(self):
        pointer = MODULE.ET.fromstring(
            '<param>const <type>VkBuffer</type>* const* <name>pBuffers</name></param>'
        )
        array = MODULE.ET.fromstring(
            '<param><type>char</type> <name>name</name>[64]</param>'
        )
        self.assertEqual(MODULE.declaration_of(pointer), "const VkBuffer* const*")
        self.assertEqual(MODULE.declaration_of(array), "char [64]")

    def test_sc_only_parameter_variant_is_removed(self):
        xml = FIXTURE.replace(
            '</param></command>',
            '</param><param api="vulkansc"><type>VkInstance</type>* <name>pScOnly</name></param></command>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            data = MODULE.parse_registry(path)
        self.assertEqual(len(data["commands"][0]["params"]), 1)

    def test_android_platform_guard_is_inherited_from_extension(self):
        xml = FIXTURE.replace(
            '</commands>',
            '<command><proto><type>VkResult</type> <name>vkCreateAndroidTestSurface</name></proto>'
            '<param><type>VkInstance</type> <name>instance</name></param></command></commands>'
        ).replace(
            '<extensions/>',
            '<extensions><extension name="VK_ANDROID_test" supported="vulkan" platform="android">'
            '<require><command name="vkCreateAndroidTestSurface"/></require>'
            '</extension></extensions>'
        ).replace(
            '</registry>',
            '<platforms><platform name="android" protect="VK_USE_PLATFORM_ANDROID_KHR"/></platforms></registry>'
        )
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            data = MODULE.parse_registry(path)
            MODULE.emit_command_bindings(data, pathlib.Path(directory))
            generated = (pathlib.Path(directory) / "native/generated/vk_commands_jni.cpp").read_text()
        command = next(c for c in data["commands"] if c["name"] == "vkCreateAndroidTestSurface")
        self.assertEqual(command["protects"], ["VK_USE_PLATFORM_ANDROID_KHR"])
        self.assertIn("#if defined(VK_USE_PLATFORM_ANDROID_KHR)", generated)
        self.assertIn("vkCreateAndroidTestSurface", generated)

    def test_native_vk_methods_have_jni_implementations(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        command_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        bridge_source = (root / "native/src/vulkan_bridge.cpp").read_text(encoding="utf-8")
        declarations = set(re.findall(r"public static native \w+ (vk\w+)\(", java_source))
        macro_wrappers = set(re.findall(r"VK4J_(?:RESULT|VOID)\((vk\w+),", command_source))
        direct_wrappers = set(re.findall(r"Java_com_valoplay_flux_VulkanNative_(vk\w+)\s*\(", bridge_source + command_source))
        self.assertEqual(declarations, macro_wrappers | direct_wrappers)

    def test_native_fence_wait_rejects_negative_timeout_and_zero_fences(self):
        root = SCRIPT.parents[1]
        source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        self.assertIn("N(count) && count > 0 && R(fences) && (timeout >= 0 || timeout == -1)", source)

    def test_native_query_results_allow_null_data_only_for_zero_size(self):
        root = SCRIPT.parents[1]
        source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        self.assertIn("Q(dataSize) && Q(stride) && (dataSize == 0 || R(data))", source)

    def test_native_query_methods_validate_unsigned_offsets(self):
        root = SCRIPT.parents[1]
        source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        self.assertIn("Q(dataSize) && Q(stride)", source)
        self.assertIn("Q(offset) && Q(stride)", source)
        self.assertIn("N(firstSet) && N(setCount)", source)

    def test_command_buffer_transfer_and_indirect_alignment_validation(self):
        root = SCRIPT.parents[1]
        source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        self.assertIn("offset % 4 == 0 && size > 0 && size <= 65536 && size % 4 == 0", source)
        self.assertIn("size == -1 || (size > 0 && size % 4 == 0)", source)
        self.assertIn("size <= 65536", source)
        self.assertIn("stride % 4 == 0", source)
        self.assertIn("sizeof(VkDrawIndirectCommand)", source)

    def test_dynamic_state_rejects_invalid_floating_point_values(self):
        root = SCRIPT.parents[1]
        source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        self.assertIn("std::isfinite(width) && width > 0.0f", source)
        self.assertIn("minDepth <= maxDepth", source)
        self.assertIn("std::isfinite(constantFactor)", source)


    def test_batch_nine_indirect_and_event_commands_are_declared_and_wrapped(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkCmdDispatchIndirect", "vkCmdDrawIndexedIndirect", "vkCmdSetEvent",
                     "vkCmdResetEvent", "vkCmdWaitEvents"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("VK4J_VOID(" + name + ",", cpp_source)
        self.assertIn("sizeof(VkDrawIndexedIndirectCommand)", cpp_source)

    def test_batch_fourteen_layer_enumeration_and_secondary_commands(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkEnumerateInstanceLayerProperties", "vkEnumerateDeviceLayerProperties", "vkEnumerateDeviceExtensionProperties", "vkGetRenderAreaGranularity", "vkCmdExecuteCommands"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn(name + ",", cpp_source)

    def test_batch_fifteen_dispatch_based_physical_device_queries(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkGetPhysicalDeviceProperties2", "vkGetPhysicalDeviceFeatures2", "vkGetPhysicalDeviceMemoryProperties2", "vkGetPhysicalDeviceQueueFamilyProperties2", "vkGetPhysicalDeviceFormatProperties2"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("Java_com_valoplay_flux_VulkanNative_" + name, cpp_source)
            self.assertIn("PFN_" + name, cpp_source)

    def test_batch_sixteen_dispatch_based_device_memory_commands(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkGetDeviceQueue2", "vkBindBufferMemory2", "vkBindImageMemory2", "vkGetBufferMemoryRequirements2", "vkGetImageMemoryRequirements2"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("Java_com_valoplay_flux_VulkanNative_" + name, cpp_source)
            self.assertIn("PFN_" + name, cpp_source)

    def test_batch_seventeen_timeline_and_buffer_address_commands(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkGetSemaphoreCounterValue", "vkWaitSemaphores", "vkSignalSemaphore", "vkGetBufferDeviceAddress", "vkGetBufferOpaqueCaptureAddress"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("Java_com_valoplay_flux_VulkanNative_" + name, cpp_source)
            self.assertIn("PFN_" + name, cpp_source)

    def test_batch_eighteen_vulkan_13_sync2_and_rendering_commands(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkCmdPipelineBarrier2", "vkQueueSubmit2", "vkCmdBeginRendering", "vkCmdEndRendering", "vkGetDeviceBufferMemoryRequirements"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("Java_com_valoplay_flux_VulkanNative_" + name, cpp_source)
            self.assertIn("PFN_" + name, cpp_source)

    def test_batch_nineteen_khr_acceleration_structure_commands(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkCreateAccelerationStructureKHR", "vkDestroyAccelerationStructureKHR", "vkGetAccelerationStructureBuildSizesKHR", "vkCmdBuildAccelerationStructuresKHR", "vkGetAccelerationStructureDeviceAddressKHR"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("Java_com_valoplay_flux_VulkanNative_" + name, cpp_source)
            self.assertIn("PFN_" + name, cpp_source)

    def test_batch_twenty_khr_ray_tracing_pipeline_commands(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        for name in ("vkCreateRayTracingPipelinesKHR", "vkGetRayTracingShaderGroupHandlesKHR", "vkCmdTraceRaysKHR", "vkCmdTraceRaysIndirectKHR", "vkGetRayTracingCaptureReplayShaderGroupHandlesKHR"):
            self.assertIn(" " + name + "(", java_source)
            self.assertIn("Java_com_valoplay_flux_VulkanNative_" + name, cpp_source)
            self.assertIn("PFN_" + name, cpp_source)

    def test_unsigned_vulkan_timeout_and_whole_size_sentinels(self):
        root = SCRIPT.parents[1]
        java_source = (root / "java/com/valoplay/flux/VulkanNative.java").read_text(encoding="utf-8")
        cpp_source = (root / "native/src/vulkan_commands.cpp").read_text(encoding="utf-8")
        self.assertIn("VK_WHOLE_SIZE = -1L", java_source)
        self.assertIn("VK_TIMEOUT_INFINITE = -1L", java_source)
        self.assertGreaterEqual(cpp_source.count("timeout == -1"), 3)
        self.assertIn("size == -1 || (size > 0 && size % 4 == 0)", cpp_source)

    def test_unknown_require_node_fails_closed(self):
        xml = FIXTURE.replace("<command name=\"vkCreateInstance\"/>",
                              "<mystery name=\"vkCreateInstance\"/>")
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            with self.assertRaises(MODULE.RegistryError):
                MODULE.parse_registry(path)



    def test_multidimensional_array_parameter_keeps_inner_dimensions(self):
        with tempfile.TemporaryDirectory() as directory:
            data = {
                "types": [],
                "commands": [{
                    "name": "vkArrayParameter",
                    "return_type": "VkResult",
                    "params": [{
                        "name": "matrix",
                        "type": "char",
                        "declaration": "char [4][8]",
                        "pointer_depth": 1,
                    }],
                    "protects": [],
                }],
            }
            MODULE.emit_command_bindings(data, pathlib.Path(directory))
            cpp = (pathlib.Path(directory) / "native/generated/vk_commands_jni.cpp").read_text()
        self.assertIn("vk4j_pointer<char (*)[8]>(arg0)", cpp)

    def test_pointer_depth_counts_pointer_arrays(self):
        command = {
            "name": "vkPointerArray",
            "return_type": "VkResult",
            "params": [{
                "name": "ppNames",
                "type": "char",
                "declaration": "const char* [4]",
                "pointer_depth": 2,
            }],
        }
        MODULE.validate_binding_inputs([command])
    def test_android_coverage_reports_platform_exclusions(self):
        commands = [
            {"name": "vkCore", "protects": []},
            {"name": "vkAndroid", "protects": ["VK_USE_PLATFORM_ANDROID_KHR"]},
            {"name": "vkWin32", "protects": ["VK_USE_PLATFORM_WIN32_KHR"]},
        ]
        report = MODULE.android_binding_coverage(commands)
        self.assertEqual(report["registry_command_count"], 3)
        self.assertEqual(report["generated_command_count"], 2)
        self.assertEqual(report["platform_excluded_commands"][0]["name"], "vkWin32")

    def test_generated_java_and_jni_command_counts_match(self):
        with tempfile.TemporaryDirectory() as directory:
            data = {
                "types": [],
                "commands": [{
                    "name": "vkSimple",
                    "return_type": "VkResult",
                    "params": [{"name": "instance", "type": "VkInstance", "declaration": "VkInstance", "pointer_depth": 0}],
                    "protects": [],
                }],
            }
            report = MODULE.emit_command_bindings(data, pathlib.Path(directory))
            java = (pathlib.Path(directory) / "java/com/valoplay/flux/VkCommands.java").read_text()
            cpp = (pathlib.Path(directory) / "native/generated/vk_commands_jni.cpp").read_text()
        self.assertEqual(report["generated_command_count"], 1)
        self.assertEqual(report["java_native_method_count"], 1)
        self.assertEqual(report["java_dispatch_overload_count"], 1)
        self.assertEqual(report["jni_wrapper_count"], 1)
        self.assertIn("COMMAND_COUNT = 1", java)
        java_names = set(re.findall(r"public static native \w+ (vk\w+)\(", java))
        jni_names = set(re.findall(r"Java_com_valoplay_flux_VkCommands_(vk\w+)\(", cpp))
        self.assertEqual(java_names, {"vkSimple"})
        self.assertEqual(jni_names, java_names)
        self.assertIn("Java_com_valoplay_flux_VkCommands_vkSimple", cpp)

    def test_dispatch_aware_overloads_select_global_instance_and_device_domains(self):
        with tempfile.TemporaryDirectory() as directory:
            data = {
                "types": [],
                "commands": [
                    {"name": "vkGlobalProbe", "return_type": "VkResult", "params": [], "protects": []},
                    {"name": "vkGetInstanceProcAddr", "return_type": "PFN_vkVoidFunction", "params": [{"name": "instance", "type": "VkInstance", "declaration": "VkInstance", "pointer_depth": 0}], "protects": []},
                    {"name": "vkInstanceProbe", "return_type": "VkResult", "params": [{"name": "physicalDevice", "type": "VkPhysicalDevice", "declaration": "VkPhysicalDevice", "pointer_depth": 0}], "protects": []},
                    {"name": "vkDeviceProbe", "return_type": "void", "params": [{"name": "device", "type": "VkDevice", "declaration": "VkDevice", "pointer_depth": 0}], "protects": []},
                    {"name": "vkGetDeviceProcAddr", "return_type": "PFN_vkVoidFunction", "params": [{"name": "device", "type": "VkDevice", "declaration": "VkDevice", "pointer_depth": 0}], "protects": []},
                ],
            }
            MODULE.emit_command_bindings(data, pathlib.Path(directory))
            java = (pathlib.Path(directory) / "java/com/valoplay/flux/VkCommands.java").read_text()
        self.assertIn('vkGlobalProbe(VkDispatch dispatch)', java)
        self.assertIn('vkGlobalProbe(dispatch.requireGlobal("vkGlobalProbe"))', java)
        self.assertIn('vkGetInstanceProcAddr(dispatch.requireGlobal("vkGetInstanceProcAddr"), arg0)', java)
        self.assertIn('vkInstanceProbe(VkDispatch dispatch, long arg0)', java)
        self.assertIn('vkInstanceProbe(dispatch.requireInstance("vkInstanceProbe"), arg0)', java)
        self.assertIn('vkDeviceProbe(dispatch.requireDevice("vkDeviceProbe"), arg0)', java)
        self.assertIn('vkGetDeviceProcAddr(dispatch.requireInstance("vkGetDeviceProcAddr"), arg0)', java)

    def test_android_surface_command_is_included_and_other_platforms_are_excluded(self):
        commands = [
            {
                "name": "vkCreateAndroidSurfaceKHR",
                "return_type": "VkResult",
                "params": [],
                "protects": ["VK_USE_PLATFORM_ANDROID_KHR"],
            },
            {
                "name": "vkCreateWin32SurfaceKHR",
                "return_type": "VkResult",
                "params": [],
                "protects": ["VK_USE_PLATFORM_WIN32_KHR"],
            },
        ]
        with tempfile.TemporaryDirectory() as directory:
            report = MODULE.emit_command_bindings(
                {"types": [], "commands": commands}, pathlib.Path(directory))
            java = (pathlib.Path(directory)
                    / "java/com/valoplay/flux/VkCommands.java").read_text()
        self.assertIn("vkCreateAndroidSurfaceKHR", java)
        self.assertNotIn("vkCreateWin32SurfaceKHR", java)
        self.assertEqual(report["generated_command_count"], 1)
        coverage = MODULE.android_binding_coverage(commands)
        self.assertEqual(coverage["platform_excluded_commands"][0]["name"],
                         "vkCreateWin32SurfaceKHR")

if __name__ == "__main__":
    unittest.main()
