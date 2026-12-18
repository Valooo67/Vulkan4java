#!/usr/bin/env python3
"""Generate Vulkan struct schemas and target-compiler ABI query sources from vk.xml."""
from __future__ import annotations

import argparse
import copy
import json
import pathlib
import re
import xml.etree.ElementTree as ET


class StructRegistryError(RuntimeError):
    pass


def supports_vulkan(api_list: str) -> bool:
    if not api_list:
        return True
    return any(item.strip() in {"vulkan", "vulkanbase"} for item in api_list.split(","))


def node_text(node: ET.Element | None) -> str:
    return "" if node is None else "".join(node.itertext()).strip()


def member_declaration(node: ET.Element) -> str:
    parts = [node.text or ""]
    for child in node:
        if child.tag == "name":
            parts.append(child.tail or "")
            break
        if child.tag == "comment":
            break
        parts.append(child.text or "")
        parts.append(child.tail or "")
    return re.sub(r"\s+", " ", "".join(parts)).strip()


def parse_bitfield(member: ET.Element) -> str:
    if member.get("bitfield", ""):
        return member.get("bitfield", "")
    name_node = member.find("name")
    tail = "" if name_node is None else (name_node.tail or "")
    match = re.search(r":\s*(\d+)", tail)
    return "" if match is None else match.group(1)


def parse_array_dimensions(member: ET.Element) -> list[str]:
    name_node = member.find("name")
    suffix = "" if name_node is None else (name_node.tail or "")
    return re.findall(r"\[\s*([^\]]*)\s*\]", suffix)


def parse_structs(registry: pathlib.Path) -> list[dict]:
    try:
        root = ET.parse(registry).getroot()
    except (OSError, ET.ParseError) as exc:
        raise StructRegistryError(f"cannot parse registry: {exc}") from exc
    if root.tag != "registry":
        raise StructRegistryError(f"expected <registry>, got <{root.tag}>")

    result = []
    seen = set()
    types = root.find("types")
    if types is None:
        raise StructRegistryError("registry has no <types> section")

    # A number of platform and Vulkan-SC declarations have no useful api
    # attribute on their <type> node. Derive their actual availability from
    # feature/extension requirements and the registry's platform protection
    # macros instead of emitting references to unavailable C declarations.
    platform_protect = {
        item.get("name", ""): item.get("protect", "")
        for item in root.findall("./platforms/platform")
    }
    type_apis: dict[str, set[str]] = {}
    type_protects: dict[str, set[str]] = {}
    for feature in root.findall("./feature"):
        feature_apis = {
            item.strip() for item in feature.get("api", "").split(",") if item.strip()
        }
        for requirement in feature.findall("./require"):
            requirement_api = requirement.get("api", "")
            requirement_apis = (
                {item.strip() for item in requirement_api.split(",") if item.strip()}
                if requirement_api else feature_apis
            )
            for required in requirement.findall("type"):
                type_apis.setdefault(required.get("name", ""), set()).update(requirement_apis)
    for extension in root.findall("./extensions/extension"):
        supported = extension.get("supported", extension.get("api", ""))
        supported_apis = {item.strip() for item in supported.split(",") if item.strip()}
        platform = extension.get("platform", "")
        protect = platform_protect.get(platform, "")
        for requirement in extension.findall("./require"):
            requirement_api = requirement.get("api", "")
            requirement_apis = (
                {item.strip() for item in requirement_api.split(",") if item.strip()}
                if requirement_api else supported_apis
            )
            for required in requirement.findall("type"):
                required_name = required.get("name", "")
                type_apis.setdefault(required_name, set()).update(requirement_apis)
                if protect and "vulkan" in requirement_apis:
                    type_protects.setdefault(required_name, set()).add(protect)

    for declared_type in types.findall("type"):
        declared_name = declared_type.get("name") or node_text(declared_type.find("name"))
        declared_api = declared_type.get("api", "")
        if declared_name and declared_api:
            type_apis.setdefault(declared_name, set()).update(
                item.strip() for item in declared_api.split(",") if item.strip()
            )

    # Propagate API reachability through member dependencies. This catches
    # helper types used only inside Vulkan-SC structures even when the helper
    # itself is not listed directly in an extension's <require> block.
    changed = True
    while changed:
        changed = False
        for parent in types.findall("type"):
            parent_name = parent.get("name") or node_text(parent.find("name"))
            parent_apis = type_apis.get(parent_name, set())
            if not parent_apis:
                continue
            for member in parent.findall("member/type"):
                dependency = node_text(member)
                before = len(type_apis.setdefault(dependency, set()))
                type_apis[dependency].update(parent_apis)
                changed = changed or len(type_apis[dependency]) != before

    for node in types.findall("type"):
        category = node.get("category", "")
        if not supports_vulkan(node.get("api", "")):
            continue
        if name := (node.get("name") or node_text(node.find("name"))):
            referenced_apis = type_apis.get(name)
            if referenced_apis is not None and "vulkan" not in referenced_apis:
                continue
        if category not in {"struct", "union"}:
            continue
        name = node.get("name") or node_text(node.find("name"))
        if not name or not re.fullmatch(r"Vk[A-Za-z0-9_]+", name):
            raise StructRegistryError(f"invalid struct/union name: {name!r}")
        if name in seen:
            raise StructRegistryError(f"duplicate struct/union: {name}")
        seen.add(name)

        alias = node.get("alias", "")
        members = []
        for member in node.findall("member"):
            if not supports_vulkan(member.get("api", "")):
                continue
            member_name = node_text(member.find("name"))
            member_type = node_text(member.find("type"))
            declaration = member_declaration(member)
            if not member_name or not member_type or not declaration:
                raise StructRegistryError(f"{name}: incomplete member declaration")
            pointer_depth = declaration.count("*")
            members.append({
                "name": member_name,
                "type": member_type,
                "declaration": declaration,
                "pointer_depth": pointer_depth,
                "is_pointer": pointer_depth > 0,
                "is_const": bool(re.search(r"\bconst\b", declaration)),
                "array_dimensions": parse_array_dimensions(member),
                "is_optional": member.get("optional", "").split(",")[0] == "true",
                "values": member.get("values", ""),
                "len": member.get("len", ""),
                "altlen": member.get("altlen", ""),
                "optional": member.get("optional", ""),
                "selector": member.get("selector", ""),
                "selection": member.get("selection", ""),
                "noautovalidity": member.get("noautovalidity", ""),
                "bitfield": parse_bitfield(member),
            })

        member_names = [m["name"] for m in members]
        if len(member_names) != len(set(member_names)):
            raise StructRegistryError(f"{name}: duplicate member names after Vulkan API filtering: {[n for n in member_names if member_names.count(n) > 1]}")
        result.append({
            "name": name,
            "category": category,
            "alias": alias,
            "structextends": node.get("structextends", ""),
            "allowduplicate": node.get("allowduplicate", ""),
            "returnedonly": node.get("returnedonly", ""),
            "protect": " || ".join(sorted(
                ({node.get("protect", "")} if node.get("protect", "") else set())
                | type_protects.get(name, set())
            )),
            "is_alias": bool(alias),
            "members": members,
            "stype_member_index": member_names.index("sType") if "sType" in member_names else -1,
            "pnext_member_index": member_names.index("pNext") if "pNext" in member_names else -1,
        })
    by_name = {item["name"]: item for item in result}
    for item in result:
        target_name = item.get("alias", "")
        if not target_name:
            continue
        target = by_name.get(target_name)
        if target is None:
            continue
        item["members"] = copy.deepcopy(target["members"])
        if not item["structextends"]:
            item["structextends"] = target["structextends"]
        if not item["allowduplicate"]:
            item["allowduplicate"] = target["allowduplicate"]
        if not item["protect"]:
            item["protect"] = target["protect"]
        member_names = [member["name"] for member in item["members"]]
        item["stype_member_index"] = (
            member_names.index("sType") if "sType" in member_names else -1
        )
        item["pnext_member_index"] = (
            member_names.index("pNext") if "pNext" in member_names else -1
        )

    return result


def java_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=True)


def emit(structs: list[dict], out_dir: pathlib.Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "vk-struct-metadata.json").write_text(
        json.dumps({"struct_count": len(structs), "structs": structs},
                   indent=2, sort_keys=True) + "\n", encoding="utf-8")

    package_dir = out_dir / "java/com/valoplay/flux"
    package_dir.mkdir(parents=True, exist_ok=True)
    part_size = 24
    parts = [structs[i:i + part_size] for i in range(0, len(structs), part_size)]

    def string_array(values: list[str], indent: str = "            ") -> list[str]:
        return [indent + java_string(value) + "," for value in values]

    def matrix(name: str, values: list[list[str]]) -> list[str]:
        lines = [f"        static final String[][] {name} = {{"]
        for row in values:
            lines.append("            new String[] {" + ", ".join(java_string(x) for x in row) + "},")
        lines.append("        };")
        return lines

    helpers = []
    current_part_files = {
        f"VkStructRegistryPart{index}.java" for index in range(len(parts))
    }
    for stale_part in package_dir.glob("VkStructRegistryPart*.java"):
        if stale_part.name not in current_part_files:
            stale_part.unlink()
    for part_index, part in enumerate(parts):
        lines = [
            "// Generated from Khronos vk.xml. DO NOT EDIT.",
            "package com.valoplay.flux;",
            "",
            f"final class VkStructRegistryPart{part_index} {{",
            f"    static final int START = {part_index * part_size};",
            "    static final String[] NAMES = {",
        ]
        lines += string_array([x["name"] for x in part])
        lines += ["    };", "    static final String[] KINDS = {"]
        lines += string_array([x["category"] for x in part])
        lines += ["    };"]
        fields = [
            ("MEMBER_NAMES", lambda x: [m["name"] for m in x["members"]]),
            ("MEMBER_DECLARATIONS", lambda x: [m["declaration"] for m in x["members"]]),
            ("MEMBER_TYPES", lambda x: [m["type"] for m in x["members"]]),
            ("MEMBER_ARRAY_DIMENSIONS", lambda x: [",".join(m["array_dimensions"]) for m in x["members"]]),
        ]
        for field_name, getter in fields:
            lines += matrix(field_name, [getter(x) for x in part])
        lines += ["    static final int[][] MEMBER_POINTER_DEPTHS = {"]
        for item in part:
            lines.append("        new int[] {" + ", ".join(str(m["pointer_depth"]) for m in item["members"]) + "},")
        lines += ["    };", "    static final boolean[][] MEMBER_IS_CONST = {"]
        for item in part:
            lines.append("        new boolean[] {" + ", ".join(str(m["is_const"]).lower() for m in item["members"]) + "},")
        lines += ["    };", "    static final boolean[][] MEMBER_IS_OPTIONAL = {"]
        for item in part:
            lines.append("        new boolean[] {" + ", ".join(str(m["is_optional"]).lower() for m in item["members"]) + "},")
        lines += ["    };", "    static final String[] ALIASES = {"]

        lines += string_array([x["alias"] for x in part])
        lines += ["    };", "    static final String[] STRUCT_EXTENDS = {"]
        lines += string_array([x["structextends"] for x in part])
        lines += ["    };", "    static final String[] ALLOW_DUPLICATE = {"]
        lines += string_array([x["allowduplicate"] for x in part])
        lines += ["    };", "    static final int[] STYPE_MEMBER_INDEX = {"]
        lines += [f"        {x['stype_member_index']}," for x in part]
        lines += ["    };", "    static final int[] PNEXT_MEMBER_INDEX = {"]
        lines += [f"        {x['pnext_member_index']}," for x in part]
        lines += ["    };", "}"]
        path = package_dir / f"VkStructRegistryPart{part_index}.java"
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        helpers.append(part_index)

    java = [
        "// Generated from Khronos vk.xml. DO NOT EDIT.",
        "package com.valoplay.flux;",
        "",
        "/** Registry schema metadata; ABI layout is provided by native Vulkan headers. */",
        "public final class VkStructRegistry {",
        "    private VkStructRegistry() {}",
        f"    public static final int TYPE_COUNT = {len(structs)};",
        f"    private static final int PART_SIZE = {part_size};",
        "    private static int local(int index) {",
        "        if (index < 0 || index >= TYPE_COUNT) throw new IndexOutOfBoundsException(\"type index: \" + index);",
        "        return index % PART_SIZE;",
        "    }",
        "    private static int part(int index) { if (index < 0 || index >= TYPE_COUNT) throw new IndexOutOfBoundsException(\"type index: \" + index); return index / PART_SIZE; }",
        "    public static String typeName(int index) {",
        "        switch (part(index)) {",
    ]
    for i in helpers:
        java.append(f"            case {i}: return VkStructRegistryPart{i}.NAMES[local(index)];")
    java += ["            default: throw new AssertionError();", "        }", "    }",
              "    public static String typeKind(int index) {", "        switch (part(index)) {"]
    for i in helpers:
        java.append(f"            case {i}: return VkStructRegistryPart{i}.KINDS[local(index)];")
    java += ["            default: throw new AssertionError();", "        }", "    }"]

    accessors = [
        ("memberNames", "MEMBER_NAMES", "String[]"),
        ("memberDeclarations", "MEMBER_DECLARATIONS", "String[]"),
        ("memberTypes", "MEMBER_TYPES", "String[]"),
        ("memberArrayDimensions", "MEMBER_ARRAY_DIMENSIONS", "String[]"),
        ("memberPointerDepths", "MEMBER_POINTER_DEPTHS", "int[]"),
        ("memberIsConst", "MEMBER_IS_CONST", "boolean[]"),
        ("memberIsOptional", "MEMBER_IS_OPTIONAL", "boolean[]"),
        ("alias", "ALIASES", "String"),
        ("structExtends", "STRUCT_EXTENDS", "String"),
        ("allowDuplicate", "ALLOW_DUPLICATE", "String"),
        ("sTypeMemberIndex", "STYPE_MEMBER_INDEX", "int"),
        ("pNextMemberIndex", "PNEXT_MEMBER_INDEX", "int"),
    ]
    for method, field, return_type in accessors:
        java += [f"    public static {return_type} {method}(int index) {{",
                 "        switch (part(index)) {"]
        for i in helpers:
            java.append(f"            case {i}: return VkStructRegistryPart{i}.{field}[local(index)];")
        java += ["            default: throw new AssertionError();", "        }", "    }"]
    java.append("}")
    (package_dir / "VkStructRegistry.java").write_text("\n".join(java) + "\n", encoding="utf-8")
    emit_typed_views(structs, package_dir)
    emit_native_layouts(structs, out_dir)



def java_constant(member_name: str) -> str:
    value = re.sub(r"(?<!^)(?=[A-Z])", "_", member_name).upper()
    value = re.sub(r"[^A-Z0-9_]", "_", value)
    if not value or value[0].isdigit():
        value = "FIELD_" + value
    return value


def emit_typed_views(structs: list[dict], package_dir: pathlib.Path) -> None:
    """Emit a small strongly named Java wrapper for every Vulkan struct/union."""
    manifest = package_dir.parents[3] / "vk-struct-generated-files.json"
    previous = []
    if manifest.is_file():
        try:
            previous = json.loads(manifest.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            previous = []
    current = [f"{item['name']}.java" for item in structs]
    current_set = set(current)
    for stale_name in previous:
        if stale_name not in current_set and re.fullmatch(r"Vk[A-Za-z0-9_]+\.java", stale_name):
            stale_path = package_dir / stale_name
            if stale_path.is_file():
                stale_path.unlink()
    manifest.write_text(json.dumps(current, indent=2) + "\n", encoding="utf-8")
    for type_index, item in enumerate(structs):
        name = item["name"]
        lines = [
            "// Generated from Khronos vk.xml. DO NOT EDIT.",
            "package com.valoplay.flux;",
            "",
            f"/** Typed Java view for the native Vulkan {item['category']} {name}. */",
            f"public final class {name} extends VkStructView {{",
            f"    public static final int TYPE_INDEX = {type_index};",
        ]
        used = set()
        for member_index, member in enumerate(item["members"]):
            constant = java_constant(member["name"])
            if constant in used:
                constant += "_" + str(member_index)
            used.add(constant)
            lines.append(f"    public static final int MEMBER_{constant} = {member_index};")
        lines += [
            "",
            f"    private {name}(NativeMemoryBlock memory) {{",
            "        super(TYPE_INDEX, memory);",
            "    }",
            "",
            f"    public static {name} wrap(NativeMemoryBlock memory) {{",
            f"        return new {name}(memory);",
            "    }",
            "",
            "    /** Allocates native storage with this type's compiled size and alignment. */",
            "    public static NativeMemoryBlock allocateMemory() {",
            "        return VkStructView.allocateMemory(TYPE_INDEX);",
            "    }",
            "}",
            "",
        ]
        (package_dir / f"{name}.java").write_text("\n".join(lines) + "\n", encoding="utf-8")



def emit_native_layouts(structs: list[dict], out_dir: pathlib.Path) -> None:
    """Emit target-compiler ABI queries; never infer layout from vk.xml."""
    native_dir = out_dir / "native/generated"
    native_dir.mkdir(parents=True, exist_ok=True)
    lines = [
        "// Generated from Khronos vk.xml. DO NOT EDIT.",
        "#include <jni.h>",
        "#include <vulkan/vulkan.h>",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <cstring>",
        "",
        'extern "C" JNIEXPORT jlongArray JNICALL',
        "Java_com_valoplay_flux_VkStructLayout_nativeGetLayout(",
        "        JNIEnv* env, jclass, jstring requestedName) {",
        "    if (requestedName == nullptr) return nullptr;",
        "    const char* name = env->GetStringUTFChars(requestedName, nullptr);",
        "    if (name == nullptr) return nullptr;",
    ]
    for item in structs:
        name = item["name"]
        protect = item.get("protect", "")
        if item.get("is_alias"):
            # Vulkan aliases are typedefs in the matching headers. Query their ABI too.
            pass
        lines.append(f'    #if { " || ".join("defined(" + item.strip() + ")" for item in protect.split("||")) }' if protect else "")
        lines.append(f'    if (std::strcmp(name, "{name}") == 0) {{')
        member_layouts = []
        for member in item["members"]:
            if member.get("bitfield"):
                member_layouts.extend(["static_cast<jlong>(-1)", "static_cast<jlong>(-1)"])
            else:
                member_layouts.append(
                    f"static_cast<jlong>(offsetof({name}, {member['name']}))"
                )
                member_layouts.append(
                    f"static_cast<jlong>(sizeof((({name}*)nullptr)->{member['name']}))"
                )
        values = [f"static_cast<jlong>(sizeof({name}))",
                  f"static_cast<jlong>(alignof({name}))"] + member_layouts
        lines.append(f"        const jlong values[] = {{{', '.join(values)}}};")
        lines.append(f"        jlongArray result = env->NewLongArray({len(values)});")
        lines.append("        if (result != nullptr) env->SetLongArrayRegion(result, 0, "
                     f"{len(values)}, values);")
        lines.append("        env->ReleaseStringUTFChars(requestedName, name);")
        lines.append("        return result;")
        lines.append("    }")
        if protect:
            lines.append("#endif")
    lines += [
        "    env->ReleaseStringUTFChars(requestedName, name);",
        "    return nullptr;",
        "}",
        "",
    ]
    (native_dir / "vk_struct_layouts.cpp").write_text(
        "\n".join(line for line in lines if line) + "\n", encoding="utf-8")



def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--registry", required=True, type=pathlib.Path)
    parser.add_argument("--out-dir", required=True, type=pathlib.Path)
    args = parser.parse_args()
    try:
        structs = parse_structs(args.registry)
        emit(structs, args.out_dir)
        print(json.dumps({"status": "ok", "struct_count": len(structs),
                          "union_count": sum(x["category"] == "union" for x in structs)}))
        return 0
    except StructRegistryError as exc:
        parser.exit(2, f"struct metadata generation failed: {exc}\n")


if __name__ == "__main__":
    raise SystemExit(main())
