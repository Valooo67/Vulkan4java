#!/usr/bin/env python3
"""Generate Java-readable Vulkan struct/union schema metadata from Khronos vk.xml.

This stage emits registry schema, not guessed native offsets. ABI sizes and
offsets must come from the target Vulkan headers/compiler in a later step.
"""
from __future__ import annotations

import argparse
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


def parse_array_dimensions(declaration: str, member_name: str) -> list[str]:
    suffix = declaration.split(member_name, 1)[1] if member_name in declaration else ""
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

    for node in types.findall("type"):
        category = node.get("category", "")
        if not supports_vulkan(node.get("api", "")):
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
                "is_const": bool(re.search(r"\\bconst\\b", declaration)),
                "array_dimensions": parse_array_dimensions(declaration, member_name),
                "is_optional": member.get("optional", "").split(",")[0] == "true",
                "values": member.get("values", ""),
                "len": member.get("len", ""),
                "altlen": member.get("altlen", ""),
                "optional": member.get("optional", ""),
                "selector": member.get("selector", ""),
                "selection": member.get("selection", ""),
                "noautovalidity": member.get("noautovalidity", ""),
                "bitfield": member.get("bitfield", ""),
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
            "protect": node.get("protect", ""),
            "is_alias": bool(alias),
            "members": members,
            "stype_member_index": member_names.index("sType") if "sType" in member_names else -1,
            "pnext_member_index": member_names.index("pNext") if "pNext" in member_names else -1,
        })
    return result


def java_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=True)


def emit(structs: list[dict], out_dir: pathlib.Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "vk-struct-metadata.json").write_text(
        json.dumps({"struct_count": len(structs), "structs": structs},
                   indent=2, sort_keys=True) + "\n", encoding="utf-8")

    java = [
        "// Generated from Khronos vk.xml. DO NOT EDIT.",
        "package com.valoplay.flux;",
        "",
        "/** Registry schema metadata; does not claim target ABI offsets or sizes. */",
        "public final class VkStructRegistry {",
        "    private VkStructRegistry() {}",
        f"    public static final int TYPE_COUNT = {len(structs)};",
        "    public static final String[] TYPE_NAMES = {",
    ]
    java.extend("        " + java_string(item["name"]) + "," for item in structs)
    java += ["    };", "    public static final String[] TYPE_KINDS = {"]
    java.extend("        " + java_string(item["category"]) + "," for item in structs)
    java += ["    };", "    public static final String[][] MEMBER_NAMES = {"]
    for item in structs:
        java.append("        new String[] {" + ", ".join(java_string(m["name"]) for m in item["members"]) + "},")
    java += ["    };", "    public static final String[][] MEMBER_DECLARATIONS = {"]
    for item in structs:
        java.append("        new String[] {" + ", ".join(java_string(m["declaration"]) for m in item["members"]) + "},")
    java += ["    };", "    public static final String[][] MEMBER_TYPES = {"]
    for item in structs:
        java.append("        new String[] {" + ", ".join(java_string(m["type"]) for m in item["members"]) + "},")
    java += ["    };", "    public static final int[][] MEMBER_POINTER_DEPTHS = {"]
    for item in structs:
        java.append("        new int[] {" + ", ".join(str(m["pointer_depth"]) for m in item["members"]) + "},")
    java += ["    };", "    public static final String[][] MEMBER_ARRAY_DIMENSIONS = {"]
    for item in structs:
        java.append("        new String[] {" + ", ".join(java_string(",".join(m["array_dimensions"])) for m in item["members"]) + "},")
    java += ["    };", "    public static final String[] ALIASES = {"]
    java.extend("        " + java_string(item["alias"]) + "," for item in structs)
    java += ["    };", "    public static final String[] STRUCT_EXTENDS = {"]
    java.extend("        " + java_string(item["structextends"]) + "," for item in structs)
    java += ["    };", "    public static final int[] STYPE_MEMBER_INDEX = {"]
    java.extend("        " + str(item["stype_member_index"]) + "," for item in structs)
    java += ["    };", "    public static final int[] PNEXT_MEMBER_INDEX = {"]
    java.extend("        " + str(item["pnext_member_index"]) + "," for item in structs)
    java += ["    };", "}"]
    path = out_dir / "java/com/valoplay/flux/VkStructRegistry.java"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(java) + "\n", encoding="utf-8")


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
