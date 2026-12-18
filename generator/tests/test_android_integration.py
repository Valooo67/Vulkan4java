import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[2]


class AndroidIntegrationTests(unittest.TestCase):
    def test_layer_and_layer_scoped_extension_jni_methods_are_declared_and_implemented(self):
        java = (ROOT / "java/com/valoplay/flux/VulkanNative.java").read_text(
            encoding="utf-8")
        native = (ROOT / "native/src/vulkan_bridge.cpp").read_text(
            encoding="utf-8")
        methods = (
            "nativeEnumerateInstanceLayers",
            "nativeEnumerateInstanceExtensionsForLayer",
            "nativeEnumerateDeviceExtensionsForLayer",
        )
        for method in methods:
            with self.subTest(method=method):
                self.assertIn(method, java)
                self.assertIn("Java_com_valoplay_flux_VulkanNative_" + method, native)

    def test_android_surface_owner_is_linked_into_android_library(self):
        java = (ROOT / "java/com/valoplay/flux/AndroidNativeWindow.java").read_text(
            encoding="utf-8")
        native = (ROOT / "native/src/android_native_window.cpp").read_text(
            encoding="utf-8")
        cmake = (ROOT / "native/CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("implements AutoCloseable", java)
        self.assertIn("fromSurface(Object surface)", java)
        self.assertIn("ANativeWindow_fromSurface", native)
        self.assertIn("ANativeWindow_release", native)
        self.assertIn("src/android_native_window.cpp", cmake)
        self.assertIn("find_library(ANDROID_NATIVE_LIB android REQUIRED)", cmake)
        self.assertIn("${ANDROID_NATIVE_LIB}", cmake)
        self.assertIn("VK_USE_PLATFORM_ANDROID_KHR", cmake)

    def test_android_hardware_buffer_uses_an_independent_native_reference(self):
        java = (ROOT / "java/com/valoplay/flux/AndroidHardwareBuffer.java").read_text(
            encoding="utf-8")
        native = (ROOT / "native/src/android_hardware_buffer.cpp").read_text(
            encoding="utf-8")
        cmake = (ROOT / "native/CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("implements AutoCloseable", java)
        self.assertIn("fromHardwareBuffer(Object hardwareBuffer)", java)
        self.assertIn("AHardwareBuffer_fromHardwareBuffer", native)
        self.assertIn("AHardwareBuffer_acquire(buffer)", native)
        self.assertIn("AHardwareBuffer_release", native)
        self.assertIn("src/android_hardware_buffer.cpp", cmake)


if __name__ == "__main__":
    unittest.main()
