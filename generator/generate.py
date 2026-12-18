#!/usr/bin/env python3
"""Deterministic, fail-closed inventory generator for the Khronos Vulkan XML registry.

This is the first stage of Vulkan4java's registry pipeline. It deliberately
produces a complete machine-readable registry inventory before emitting any
ABI-sensitive JNI declarations. It never silently skips malformed registry
nodes or unknown require/remove constructs.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import re
import sys
import xml.etree.ElementTree as ET
from collections import Counter

ROOT_TAG = "registry"
KNOWN_REQUIRE_CHILDREN = {"type", "command", "enum", "feature"}
KNOWN_FEATURE_TAGS = {"feature", "extension"}
KNOWN_TOP_LEVEL = {
    "comment", "types", "enums", "commands", "feature", "extensions",
    "platforms", "tags", "formats", "sync", "spirvextensions",
    "videocodecs", "dynamicstates", "spirvcapabilities", "registry",
}


class RegistryError(RuntimeError):
    pass


def require_attr(node: ET.Element, attr: str, where: str) -> str:
    value = node.get(attr)
    if value is None or value == "":
        raise RegistryError(f"{where}: missing required @{attr}")
    return value


def text_of(node: ET.Element | None) -> str:
    if node is None:
        return ""
    return "".join(node.itertext()).strip()


def declaration_of(node: ET.Element) -> str:
    """Return the C type declarator, excluding the parameter identifier."""
    parts = [node.text or ""]
    for child in node:
        if child.tag == "comment":
            break
        if child.tag == "name":
            # Array extents follow the <name> node in vk.xml and must remain.
            parts.append(child.tail or "")
            break
        parts.append(child.text or "")
        parts.append(child.tail or "")
    return "".join(parts).strip()


def supports_vulkan(api_list: str) -> bool:
    if not api_list:
        return True
    return any(item.strip() in {"vulkan", "vulkanbase"} for item in api_list.split(","))


def parse_registry(path: pathlib.Path) -> dict:
    try:
        tree = ET.parse(path)
    except (ET.ParseError, OSError) as exc:
        raise RegistryError(f"cannot parse {path}: {exc}") from exc

    root = tree.getroot()
    if root.tag != ROOT_TAG:
        raise RegistryError(f"expected <registry>, got <{root.tag}>")

    unknown_top = sorted({child.tag for child in root} - KNOWN_TOP_LEVEL)

    result = {
        "registry_file": path.name,
        "unparsed_sections": [
            {
                "tag": child.tag,
                "attributes": dict(child.attrib),
                "xml": ET.tostring(child, encoding="unicode"),
            }
            for child in root if child.tag not in KNOWN_TOP_LEVEL
        ],
        "types": [],
        "commands": [],
        "enums": [],
        "features": [],
        "extensions": [],
        "platforms": [],
        "tags": [],
    }

    types_node = root.find("types")
    if types_node is not None:
        for node in types_node.findall("type"):
            api = node.get("api", "")
            if not supports_vulkan(api):
                continue
            name = node.get("name") or text_of(node.find("name")) or text_of(node.find("proto/name"))
            if not name:
                # Some type declarations are intentionally unnamed category wrappers.
                if node.get("category") in {"include", "define"}:
                    continue
                raise RegistryError("unnamed <type> declaration: category=" + repr(node.get("category")) + ", attributes=" + repr(dict(node.attrib)) + ", xml=" + ET.tostring(node, encoding="unicode")[:500])
            result["types"].append({
                "name": name,
                "api": api,
                "category": node.get("category", ""),
                "alias": node.get("alias", ""),
                "requires": node.get("requires", ""),
                "parent": node.get("parent", ""),
                "protect": node.get("protect", ""),
                "declaration": text_of(node),
            })

    commands_node = root.find("commands")
    registry_command_entries = 0
    if commands_node is not None:
        command_nodes = commands_node.findall("command")
        registry_command_entries = len(command_nodes)
        for node in command_nodes:
            api = node.get("api", "")
            if not supports_vulkan(api):
                continue
            alias = node.get("alias", "")
            proto = node.find("proto")
            if node.get("name") and alias:
                name = node.get("name")
                return_type = ""
            else:
                if proto is None:
                    raise RegistryError("command without <proto>")
                name = text_of(proto.find("name"))
                return_type = text_of(proto.find("type"))
                if not name or not return_type:
                    raise RegistryError("command prototype missing name or return type")
            params = []
            for param in node.findall("param"):
                if not supports_vulkan(param.get("api", "")):
                    continue
                pname = text_of(param.find("name"))
                ptype = text_of(param.find("type"))
                declaration = declaration_of(param)
                if not pname or not ptype:
                    raise RegistryError(f"{name}: parameter missing name or type")
                params.append({
                    "name": pname,
                    "type": ptype,
                    "declaration": declaration,
                    "pointer_depth": declaration.count("*") + (1 if "[" in declaration else 0),
                    "const": "const" in declaration,
                    "len": param.get("len", ""),
                    "altlen": param.get("altlen", ""),
                    "optional": param.get("optional", ""),
                    "externsync": param.get("externsync", ""),
                })
            result["commands"].append({
                "name": name,
                "api": api,
                "alias": alias,
                "return_type": return_type,
                "params": params,
                "success_codes": node.get("successcodes", ""),
                "error_codes": node.get("errorcodes", ""),
                "queues": node.get("queues", ""),
                "render_pass": node.get("renderpass", ""),
                "video_coding": node.get("videocoding", ""),
                "protect": node.get("protect", ""),
                "protects": [],
            })

    for group in root.findall("enums"):
        if not supports_vulkan(group.get("api", "")):
            continue
        group_name = require_attr(group, "name", "<enums>")
        for node in group.findall("enum"):
            result["enums"].append({
                "group": group_name,
                "name": node.get("name", ""),
                "value": node.get("value", ""),
                "bitpos": node.get("bitpos", ""),
                "alias": node.get("alias", ""),
                "extends": node.get("extends", ""),
                "offset": node.get("offset", ""),
                "extnumber": node.get("extnumber", ""),
                "dir": node.get("dir", ""),
                "protect": node.get("protect", ""),
            })

    for node in root.findall("feature"):
        feature = {
            "name": require_attr(node, "name", "<feature>"),
            "api": node.get("api", ""),
            "number": node.get("number", ""),
            "depends": node.get("depends", ""),
            "blocks": [],
        }
        for block in list(node):
            if block.tag not in {"require", "remove", "deprecate"}:
                if block.tag == "comment":
                    continue
                raise RegistryError(f"{feature['name']}: unknown feature child <{block.tag}>")
            entries = []
            for entry in list(block):
                if entry.tag == "comment":
                    continue
                if entry.tag not in KNOWN_REQUIRE_CHILDREN:
                    raise RegistryError(f"{feature['name']}: unknown <{block.tag}> child <{entry.tag}>")
                entries.append({
                    "kind": entry.tag,
                    "name": entry.get("name", ""),
                    "extends": entry.get("extends", ""),
                    "feature": entry.get("feature", ""),
                    "comment": entry.get("comment", ""),
                })
            feature["blocks"].append({
                "kind": block.tag,
                "api": block.get("api", ""),
                "profile": block.get("profile", ""),
                "depends": block.get("depends", ""),
                "feature": block.get("feature", ""),
                "entries": entries,
            })
        result["features"].append(feature)

    ext_node = root.find("extensions")
    if ext_node is not None:
        for node in ext_node.findall("extension"):
            ext = {
                "name": require_attr(node, "name", "<extension>"),
                "number": node.get("number", ""),
                "type": node.get("type", ""),
                "supported": node.get("supported", ""),
                "platform": node.get("platform", ""),
                "depends": node.get("depends", ""),
                "requires": node.get("requires", ""),
                "promotedto": node.get("promotedto", ""),
                "deprecatedby": node.get("deprecatedby", ""),
                "obsoletedby": node.get("obsoletedby", ""),
                "blocks": [],
            }
            for block in list(node):
                if block.tag not in {"require", "remove", "deprecate"}:
                    if block.tag in {"comment"}:
                        continue
                    raise RegistryError(f"{ext['name']}: unknown extension child <{block.tag}>")
                entries = []
                for entry in list(block):
                    if entry.tag == "comment":
                        continue
                    if entry.tag not in KNOWN_REQUIRE_CHILDREN:
                        raise RegistryError(f"{ext['name']}: unknown <{block.tag}> child <{entry.tag}>")
                    entries.append({
                        "kind": entry.tag,
                        "name": entry.get("name", ""),
                        "extends": entry.get("extends", ""),
                        "comment": entry.get("comment", ""),
                    })
                ext["blocks"].append({
                    "kind": block.tag,
                    "api": block.get("api", ""),
                    "depends": block.get("depends", ""),
                    "feature": block.get("feature", ""),
                    "entries": entries,
                })
            result["extensions"].append(ext)

    platforms_node = root.find("platforms")
    if platforms_node is not None:
        result["platforms"] = [dict(node.attrib) for node in platforms_node.findall("platform")]
    filter_vulkan_commands(result["commands"], result["features"], result["extensions"])
    deduplicate_commands(result["commands"])
    resolve_command_aliases(result["commands"])
    apply_command_platform_protects(result["commands"], result["extensions"], result["platforms"])
    tags_node = root.find("tags")
    if tags_node is not None:
        result["tags"] = [dict(node.attrib) for node in tags_node.findall("tag")]

    # Validate aliases and require/remove references. Enum declarations may be
    # introduced by any extension block, so collect those before validating
    # core and vendor feature references.
    declared_extension_enums = {
        item["name"]
        for section in ("features", "extensions")
        for owner in result[section]
        for block in owner["blocks"]
        for item in block["entries"]
        if item["kind"] == "enum" and item["name"]
    }
    known = {
        "type": {x["name"] for x in result["types"]},
        "command": {x["name"] for x in result["commands"]},
        "enum": {x["name"] for x in result["enums"]} | declared_extension_enums,
        "feature": {x["name"] for x in result["features"]},
    }
    for section in ("features", "extensions"):
        for owner in result[section]:
            if section == "features" and not supports_vulkan(owner.get("api", "")):
                continue
            if section == "extensions" and owner.get("supported") and not supports_vulkan(owner["supported"]):
                continue
            for block in owner["blocks"]:
                for item in block["entries"]:
                    name = item["name"]
                    if not name:
                        raise RegistryError(f"{owner['name']}: unnamed {item['kind']} in {block['kind']} block")
                    # A <feature> require entry names a VkPhysicalDeviceFeatures member.
                    if item["kind"] == "feature":
                        continue
                    if name not in known[item["kind"]]:
                        # Extension-added enum values can be declared inline in the block.
                        if item["kind"] == "enum" and item["extends"]:
                            continue
                        raise RegistryError(f"{owner['name']}: unresolved {item['kind']} reference {name}")

    result["counts"] = {
        "types": len(result["types"]),
        "commands": len(result["commands"]),
        "registry_command_entries": registry_command_entries,
        "enum_values": len(result["enums"]),
        "features": len(result["features"]),
        "extensions": len(result["extensions"]),
    }
    result["type_categories"] = dict(sorted(Counter(x["category"] or "uncategorized" for x in result["types"]).items()))
    return result


def emit_java(data: dict, out: pathlib.Path) -> None:
    package = "com.valoplay.flux"
    command_names = sorted(x["name"] for x in data["commands"])
    enum_names = sorted(x["name"] for x in data["enums"] if x["name"])
    lines = [
        "// Generated by Vulkan4java generator. DO NOT EDIT.",
        f"package {package};",
        "",
        "/** Registry inventory. This is metadata, not the callable Vulkan binding. */",
        "public final class VkRegistry {",
        "    private VkRegistry() {}",
        f"    public static final int TYPE_COUNT = {data['counts']['types']};",
        f"    public static final int COMMAND_COUNT = {data['counts']['commands']};",
        f"    public static final int ENUM_VALUE_COUNT = {data['counts']['enum_values']};",
        f"    public static final int FEATURE_COUNT = {data['counts']['features']};",
        f"    public static final int EXTENSION_COUNT = {data['counts']['extensions']};",
        "    public static final String[] COMMAND_NAMES = {",
    ]
    lines.extend(f'        "{name}",' for name in command_names)
    lines += ["    };", "    public static final String[] ENUM_NAMES = {"]
    lines.extend(f'        "{name}",' for name in enum_names)
    lines += ["    };", "}"]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")



def deduplicate_commands(commands: list[dict]) -> None:
    """Remove only byte-for-byte compatible repeated Vulkan declarations."""
    unique: dict[str, dict] = {}
    ordered: list[dict] = []
    for command in commands:
        name = command["name"]
        previous = unique.get(name)
        if previous is None:
            unique[name] = command
            ordered.append(command)
            continue
        signature = (command["alias"], command["return_type"], command["params"])
        previous_signature = (previous["alias"], previous["return_type"], previous["params"])
        if signature != previous_signature:
            raise RegistryError(f"{name}: conflicting Vulkan command declarations")
    commands[:] = ordered


def resolve_command_aliases(commands: list[dict]) -> None:
    by_name = {item["name"]: item for item in commands}
    state: dict[str, int] = {}

    def resolve(name: str, chain: list[str]) -> dict:
        if name not in by_name:
            raise RegistryError(f"{chain[-1]}: unknown command alias target {name}")
        status = state.get(name, 0)
        if status == 1:
            raise RegistryError("command alias cycle: " + " -> ".join(chain + [name]))
        command = by_name[name]
        if status == 2 or not command["alias"]:
            return command
        state[name] = 1
        target = resolve(command["alias"], chain + [name])
        if not command["params"]:
            command["params"] = [dict(param) for param in target["params"]]
        if not command["return_type"]:
            command["return_type"] = target["return_type"]
        state[name] = 2
        return command

    for command in commands:
        resolve(command["name"], [])


ANDROID_PROTECTS = {"VK_USE_PLATFORM_ANDROID_KHR"}


def filter_vulkan_commands(commands: list[dict], features: list[dict],
                          extensions: list[dict]) -> None:
    """Drop shared command declarations used only by Vulkan SC extensions."""
    required_by_vulkan: set[str] = set()
    for feature in features:
        if not supports_vulkan(feature.get("api", "")):
            continue
        for block in feature["blocks"]:
            if block["kind"] == "require":
                required_by_vulkan.update(
                    entry["name"] for entry in block["entries"]
                    if entry["kind"] == "command" and entry["name"]
                )
    for extension in extensions:
        if extension.get("supported") and not supports_vulkan(extension["supported"]):
            continue
        for block in extension["blocks"]:
            if block["kind"] == "require":
                required_by_vulkan.update(
                    entry["name"] for entry in block["entries"]
                    if entry["kind"] == "command" and entry["name"]
                )

    commands[:] = [
        command for command in commands
        if command.get("api") or command["name"] in required_by_vulkan
    ]


def apply_command_platform_protects(commands: list[dict], extensions: list[dict],
                                    platforms: list[dict]) -> None:
    """Inherit platform guards from extensions that introduce platform commands."""
    platform_guards = {
        item.get("name", ""): item.get("protect", "")
        for item in platforms if item.get("name") and item.get("protect")
    }
    guarded_usage: dict[str, set[str]] = {}
    unguarded_usage: set[str] = set()
    for extension in extensions:
        if extension.get("supported") and not supports_vulkan(extension["supported"]):
            continue
        guard = platform_guards.get(extension.get("platform", ""), "")
        for block in extension["blocks"]:
            if block["kind"] != "require":
                continue
            for entry in block["entries"]:
                if entry["kind"] != "command" or not entry["name"]:
                    continue
                name = entry["name"]
                if guard:
                    guarded_usage.setdefault(name, set()).add(guard)
                else:
                    unguarded_usage.add(name)

    for command in commands:
        explicit = command.get("protect", "")
        inherited = guarded_usage.get(command["name"], set())
        if explicit:
            protects = [explicit]
        elif inherited and command["name"] not in unguarded_usage:
            protects = sorted(inherited)
        else:
            protects = []
        command["protects"] = protects
        # Keep the original single-guard field for registry consumers.
        command["protect"] = protects[0] if len(protects) == 1 else ""


def java_scalar_type(c_type: str, types: dict[str, dict]) -> str:
    seen = set()
    while c_type in types and types[c_type].get("alias"):
        if c_type in seen:
            raise RegistryError("type alias cycle at " + c_type)
        seen.add(c_type)
        c_type = types[c_type]["alias"]
    if c_type in {"float", "double"}:
        return "double"
    return "long"


def resolve_type_info(c_type: str, types: dict[str, dict]) -> dict:
    seen = set()
    current = c_type
    while current in types and types[current].get("alias"):
        if current in seen:
            raise RegistryError("type alias cycle at " + current)
        seen.add(current)
        current = types[current]["alias"]
    return types.get(current, {})


def command_dispatch_level(command: dict) -> str:
    """Return the Vulkan loader dispatch domain from the command's first dispatch handle."""
    name = command.get("name", "")
    if name == "vkGetInstanceProcAddr":
        return "global"
    if name == "vkGetDeviceProcAddr":
        return "instance"
    params = command.get("params", [])
    if not params:
        return "global"
    first_type = params[0].get("type", "")
    if first_type in {"VkInstance", "VkPhysicalDevice"}:
        return "instance"
    if first_type in {"VkDevice", "VkQueue", "VkCommandBuffer"}:
        return "device"
    return "global"

def command_available_for_android(command: dict) -> bool:
    protects = command.get("protects") or ([command["protect"]] if command.get("protect") else [])
    return not protects or any(item in ANDROID_PROTECTS for item in protects)


def validate_binding_inputs(commands: list[dict]) -> None:
    """Reject ambiguous declarations before emitting Java/JNI source."""
    seen: set[str] = set()
    identifier = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
    for command in commands:
        name = command.get("name", "")
        if not identifier.fullmatch(name):
            raise RegistryError(f"invalid Vulkan command identifier: {name!r}")
        if name in seen:
            raise RegistryError(f"duplicate Vulkan command in binding input: {name}")
        seen.add(name)
        if not command.get("return_type"):
            raise RegistryError(f"{name}: unresolved return type after alias resolution")
        parameter_names: set[str] = set()
        for param in command.get("params", []):
            pname = param.get("name", "")
            if not identifier.fullmatch(pname):
                raise RegistryError(f"{name}: invalid parameter identifier: {pname!r}")
            if pname in parameter_names:
                raise RegistryError(f"{name}: duplicate parameter name {pname}")
            parameter_names.add(pname)
            declaration = param.get("declaration", "")
            if not param.get("type") or not declaration:
                raise RegistryError(f"{name}.{pname}: incomplete C parameter declaration")
            actual_depth = declaration.count("*") + (1 if "[" in declaration else 0)
            if actual_depth != param.get("pointer_depth"):
                raise RegistryError(
                    f"{name}.{pname}: pointer depth metadata mismatch "
                    f"({param.get('pointer_depth')} != {actual_depth})"
                )


def android_binding_coverage(commands: list[dict]) -> dict:
    generated = [item for item in commands if command_available_for_android(item)]
    excluded = [
        {"name": item["name"], "protects": item.get("protects", [])}
        for item in commands if not command_available_for_android(item)
    ]
    return {
        "target": "android",
        "registry_command_count": len(commands),
        "generated_command_count": len(generated),
        "platform_excluded_command_count": len(excluded),
        "platform_excluded_commands": excluded,
    }


def emit_command_bindings(data: dict, out_dir: pathlib.Path) -> dict:
    types = {item["name"]: item for item in data["types"]}
    commands = [item for item in data["commands"] if command_available_for_android(item)]
    validate_binding_inputs(commands)
    java = [
        "// Generated by Vulkan4java from Khronos vk.xml. DO NOT EDIT.",
        "package com.valoplay.flux;",
        "",
        "/** Low-level raw JNI entry points. Pointer arguments are native addresses.",
        " * Obtain function addresses from VkDispatch before calling these methods.",
        " * Higher-level memory-safe wrappers are generated in a later stage. */",
        "public final class VkCommands {",
        f"    public static final int COMMAND_COUNT = {len(commands)};",
        "    static { System.loadLibrary(\"Vulkan4java\"); }",
        "    private VkCommands() {}",
    ]
    cpp = [
        "// Generated by Vulkan4java from Khronos vk.xml. DO NOT EDIT.",
        "#include <jni.h>",
        "#include <vulkan/vulkan.h>",
        "#include <cstdint>",
        "",
        "namespace {",
        "template <typename T> T vk4j_pointer(jlong value) {",
        "    return reinterpret_cast<T>(static_cast<uintptr_t>(value));",
        "}",
        "}",
        "",
    ]

    signature_prefix = 'extern "C" JNIEXPORT '
    for command in commands:
        name = command["name"]
        params = command["params"]
        java_args = ["long functionAddress"]
        cpp_args = ["jlong functionAddress"]
        call_args = []
        for index, param in enumerate(params):
            arg_name = "arg" + str(index)
            java_type = "long" if param["pointer_depth"] > 0 or "[" in param["declaration"] else java_scalar_type(param["type"], types)
            java_args.append(java_type + " " + arg_name)
            cpp_args.append(("jdouble " if java_type == "double" else "jlong ") + arg_name)

            type_info = resolve_type_info(param["type"], types)
            is_pointer = param["pointer_depth"] > 0 or "[" in param["declaration"]
            is_handle = type_info.get("category") == "handle"
            is_function_pointer = type_info.get("category") == "funcpointer"
            if is_pointer:
                # Preserve the complete declarator: VkHandle**, const T*, T* const*, etc.
                pointer_type = param["declaration"].strip()
                if "[" in pointer_type:
                    array_start = pointer_type.index("[")
                    base_type = pointer_type[:array_start].strip()
                    dimensions = re.findall(r"\[[^]]*\]", pointer_type[array_start:])
                    if len(dimensions) > 1:
                        pointer_type = base_type + " (*)" + "".join(dimensions[1:])
                    else:
                        pointer_type = base_type + "*"
                call_args.append("vk4j_pointer<" + pointer_type + ">(" + arg_name + ")")
            elif is_handle or is_function_pointer:
                call_args.append("vk4j_pointer<" + param["type"] + ">(" + arg_name + ")")
            elif java_type == "double":
                call_args.append("static_cast<" + param["type"] + ">(" + arg_name + ")")
            else:
                call_args.append("static_cast<" + param["type"] + ">(" + arg_name + ")")

        return_type = command["return_type"]
        return_info = resolve_type_info(return_type, types)
        function_pointer_return = return_info.get("category") == "funcpointer"
        java_return = "void" if return_type == "void" else java_scalar_type(return_type, types)
        java.append("    public static native " + java_return + " " + name
                    + "(" + ", ".join(java_args) + ");")

        # Resolve the proper Vulkan loader dispatch domain for the convenience overload.
        dispatch_level = command_dispatch_level(command)
        dispatch_method = dispatch_level[0].upper() + dispatch_level[1:]
        wrapper_args = ["VkDispatch dispatch"]
        for index, param in enumerate(params):
            wrapper_type = "long" if param["pointer_depth"] > 0 or "[" in param["declaration"] else java_scalar_type(param["type"], types)
            wrapper_args.append(wrapper_type + " arg" + str(index))
        forwarded_args = ["dispatch.require" + dispatch_method + "(" + json.dumps(name) + ")"]
        forwarded_args.extend("arg" + str(index) for index in range(len(params)))
        java.append("    public static " + java_return + " " + name
                    + "(" + ", ".join(wrapper_args) + ") {")
        java.append("        if (dispatch == null) throw new NullPointerException(\"dispatch\");")
        invocation = name + "(" + ", ".join(forwarded_args) + ")"
        java.append("        " + ("" if java_return == "void" else "return ") + invocation + ";")
        java.append("    }")

        jni_return = "void" if return_type == "void" else ("jdouble" if java_return == "double" else "jlong")
        signature = "extern \"C\" JNIEXPORT " + jni_return + " JNICALL Java_com_valoplay_flux_VkCommands_" + name
        protects = command.get("protects") or ([command["protect"]] if command.get("protect") else [])
        if protects:
            guard_expression = " || ".join("defined(" + protect + ")" for protect in protects)
            cpp.append("#if " + guard_expression)
        cpp.append(signature + "(JNIEnv* env, jclass clazz, " + ", ".join(cpp_args) + ") {")
        cpp.append("    (void)clazz;")
        cpp.append("    auto fn = reinterpret_cast<PFN_" + name + ">(static_cast<uintptr_t>(functionAddress));")
        cpp.append("    if (fn == nullptr) {")
        cpp.append('        jclass errorClass = env->FindClass("java/lang/IllegalStateException");')
        cpp.append('        if (errorClass != nullptr) env->ThrowNew(errorClass, "Vulkan function pointer is null");')
        if return_type == "void":
            cpp.append("        return;")
        elif java_return == "double":
            cpp.append("        return 0.0;")
        else:
            cpp.append("        return 0;")
        cpp.append("    }")
        invocation = "fn(" + ", ".join(call_args) + ")"
        if return_type == "void":
            cpp.append("    " + invocation + ";")
            cpp.append("}")
        elif java_return == "double":
            cpp.append("    return static_cast<jdouble>(" + invocation + ");")
            cpp.append("}")
        elif function_pointer_return:
            cpp.append("    auto result = " + invocation + ";")
            cpp.append("    return static_cast<jlong>(reinterpret_cast<uintptr_t>(result));")
            cpp.append("}")
        else:
            cpp.append("    return static_cast<jlong>(" + invocation + ");")
            cpp.append("}")
        if protects:
            cpp.append("#endif")

    java.append("}")
    java_path = out_dir / "java/com/valoplay/flux/VkCommands.java"
    cpp_path = out_dir / "native/generated/vk_commands_jni.cpp"
    java_path.parent.mkdir(parents=True, exist_ok=True)
    cpp_path.parent.mkdir(parents=True, exist_ok=True)
    java_path.write_text("\n".join(java) + "\n", encoding="utf-8")
    cpp_path.write_text("\n".join(cpp) + "\n", encoding="utf-8")
    java_method_count = sum(1 for line in java if "public static native " in line)
    java_dispatch_overload_count = sum(
        1 for line in java
        if re.match(r"    public static (?:void|double|long) vk[A-Za-z0-9_]+\\(", line)
    )
    jni_wrapper_count = sum(1 for line in cpp if line.startswith(signature_prefix))
    if (java_method_count != len(commands) or java_dispatch_overload_count != len(commands)
            or jni_wrapper_count != len(commands)):
        raise RegistryError(
            "generated Java/JNI command count mismatch: "
            f"registry={len(commands)}, java_native={java_method_count}, "
            f"java_dispatch={java_dispatch_overload_count}, jni={jni_wrapper_count}"
        )
    return {
        "generated_command_count": len(commands),
        "java_native_method_count": java_method_count,
        "java_dispatch_overload_count": java_dispatch_overload_count,
        "jni_wrapper_count": jni_wrapper_count,
        "command_names": [item["name"] for item in commands],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--registry", required=True, type=pathlib.Path, help="path to Khronos vk.xml")
    parser.add_argument("--out-dir", required=True, type=pathlib.Path)
    args = parser.parse_args()
    try:
        data = parse_registry(args.registry)
        args.out_dir.mkdir(parents=True, exist_ok=True)
        (args.out_dir / "vk-registry.json").write_text(
            json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8"
        )
        emit_java(data, args.out_dir / "java/com/valoplay/flux/VkRegistry.java")
        binding_report = emit_command_bindings(data, args.out_dir)
        coverage = android_binding_coverage(data["commands"])
        report = {
            "registry": data["counts"],
            "android": coverage,
            "generated": {
                key: value for key, value in binding_report.items() if key != "command_names"
            },
        }
        (args.out_dir / "vk-binding-coverage.json").write_text(
            json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8"
        )
        print(json.dumps({"status": "ok", "counts": data["counts"],
                          "android_bindings": report["android"],
                          "generated": report["generated"],
                          "output": str(args.out_dir)}, indent=2))
        return 0
    except RegistryError as exc:
        print(f"registry generation failed: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
