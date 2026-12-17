import importlib.util
import pathlib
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

    def test_unknown_require_node_fails_closed(self):
        xml = FIXTURE.replace("<command name=\"vkCreateInstance\"/>",
                              "<mystery name=\"vkCreateInstance\"/>")
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "vk.xml"
            path.write_text(xml, encoding="utf-8")
            with self.assertRaises(MODULE.RegistryError):
                MODULE.parse_registry(path)


if __name__ == "__main__":
    unittest.main()
