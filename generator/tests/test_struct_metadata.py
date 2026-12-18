import importlib.util
import pathlib
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).parents[1] / "generate_struct_metadata.py"
SPEC = importlib.util.spec_from_file_location("struct_generator", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

FIXTURE = """<registry><types>
<type category="struct" name="VkExample">
  <member values="VK_STRUCTURE_TYPE_EXAMPLE"><type>VkStructureType</type> <name>sType</name></member>
  <member optional="true"><type>void</type>* <name>pNext</name></member>
  <member><type>uint32_t</type> <name>count</name></member>
  <member len="count"><type>VkThing</type>* <name>pThings</name></member>
  <member><type>uint32_t</type> <name>fixedValues</name>[4]</member>
  <member api="vulkansc"><type>const char</type>* <name>pName</name></member>
</type>
<type category="union" name="VkExampleUnion">
  <member><type>uint64_t</type> <name>value</name></member>
  <member><type>float</type> <name>real</name></member>
</type>
<type category="struct" name="VkExampleAlias" alias="VkExample"/>
<type category="handle" name="VkDevice"/>
</types></registry>"""


class StructMetadataTests(unittest.TestCase):
    def parse(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(FIXTURE, encoding="utf-8")
            return MODULE.parse_structs(path)

    def test_extracts_struct_union_and_member_declarations(self):
        structs = self.parse()
        self.assertEqual([x["name"] for x in structs],
                         ["VkExample", "VkExampleUnion", "VkExampleAlias"])
        self.assertEqual(structs[0]["stype_member_index"], 0)
        self.assertEqual(structs[0]["pnext_member_index"], 1)
        self.assertEqual(structs[0]["members"][1]["declaration"], "void*")
        self.assertEqual(structs[0]["members"][3]["len"], "count")
        self.assertEqual(structs[0]["members"][1]["pointer_depth"], 1)
        self.assertTrue(structs[0]["members"][1]["is_pointer"])
        self.assertTrue(structs[0]["members"][1]["is_optional"])
        self.assertEqual(structs[0]["members"][3]["array_dimensions"], [])
        self.assertEqual(structs[0]["members"][4]["array_dimensions"], ["4"])
        self.assertNotIn("pName", [m["name"] for m in structs[0]["members"]])
        self.assertEqual(structs[1]["category"], "union")
        self.assertEqual(structs[2]["alias"], "VkExample")
        self.assertEqual(structs[2]["members"], structs[0]["members"])
        self.assertEqual(structs[2]["pnext_member_index"], 1)

    def test_emits_java_schema_and_json_without_guessing_abi(self):
        structs = self.parse()
        with tempfile.TemporaryDirectory() as directory:
            out = pathlib.Path(directory)
            MODULE.emit(structs, out)
            java = (out / "java/com/valoplay/flux/VkStructRegistry.java").read_text()
            metadata = (out / "vk-struct-metadata.json").read_text()
            part = (out / "java/com/valoplay/flux/VkStructRegistryPart0.java").read_text()
            native = (out / "native/generated/vk_struct_layouts.cpp").read_text()
            typed = (out / "java/com/valoplay/flux/VkExample.java").read_text()
        self.assertIn("TYPE_COUNT = 3", java)
        self.assertIn("VkExampleUnion", part)
        self.assertIn("sTypeMemberIndex", java)
        self.assertIn("pNextMemberIndex", java)
        self.assertIn("allowDuplicate", java)
        self.assertIn("extends VkStructView", typed)
        self.assertIn("MEMBER_S_TYPE", typed)
        self.assertIn("package com.valoplay.flux;", typed.splitlines())
        self.assertIn("public final class VkExample extends VkStructView {", typed.splitlines())
        self.assertGreater(len(typed.splitlines()), 10)
        self.assertIn("memberPointerDepths", java)
        self.assertIn("memberIsConst", java)
        self.assertIn("memberIsOptional", java)
        self.assertIn("memberTypes", java)
        self.assertIn("memberArrayDimensions", java)
        self.assertIn('"category": "union"', metadata)
        self.assertIn('"VkExampleUnion"', part)
        self.assertNotIn("sizeof", java)
        self.assertIn("sizeof(VkExample)", native)
        self.assertIn("alignof(VkExample)", native)
        self.assertIn("offsetof(VkExample, count)", native)
        self.assertIn("offsetof(VkExampleUnion, real)", native)
        self.assertIn("Java_com_valoplay_flux_VkStructLayout_nativeGetLayout", native)

    def test_filters_require_level_vulkan_sc_types(self):
        extra = '''
<type category="struct" name="VkScOnly">
  <member><type>uint32_t</type> <name>value</name></member>
</type>
</types>
<extensions>
  <extension name="VK_EXAMPLE" supported="vulkan,vulkansc">
    <require api="vulkansc"><type name="VkScOnly"/></require>
  </extension>
</extensions>
</registry>'''
        xml = FIXTURE.replace("</types></registry>", extra)
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            structs = MODULE.parse_structs(path)
        self.assertNotIn("VkScOnly", [item["name"] for item in structs])

    def test_detects_c_bitfield_width(self):
        import xml.etree.ElementTree as ET
        member = ET.fromstring(
            '<member><type>uint32_t</type> <name>mask</name>:24</member>')
        self.assertEqual(MODULE.parse_bitfield(member), "24")

    def test_filters_require_level_vulkan_sc_types(self):
        extra = '''
<type category="struct" name="VkScOnly">
  <member><type>uint32_t</type> <name>value</name></member>
</type>
</types>
<feature api="vulkan" name="VK_VERSION_1_0">
  <require api="vulkansc"><type name="VkScOnly"/></require>
</feature>
</registry>'''
        xml = FIXTURE.replace("</types></registry>", extra)
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            structs = MODULE.parse_structs(path)
        self.assertNotIn("VkScOnly", [item["name"] for item in structs])

    def test_detects_c_bitfield_width(self):
        import xml.etree.ElementTree as ET
        member = ET.fromstring(
            '<member><type>uint32_t</type> <name>mask</name>:24</member>')
        self.assertEqual(MODULE.parse_bitfield(member), "24")
    def test_rejects_duplicate_type_names(self):
        xml = FIXTURE.replace("</types>", '<type category="struct" name="VkExample"/></types>')
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            with self.assertRaises(MODULE.StructRegistryError):
                MODULE.parse_structs(path)


if __name__ == "__main__":
    unittest.main()
