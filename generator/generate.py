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
import sys
import xml.etree.ElementTree as ET
from collections import Counter

ROOT_TAG = "registry"
KNOWN_REQUIRE_CHILDREN = {"type", "command", "enum"}
KNOWN_FEATURE_TAGS = {"feature", "extension"}
KNOWN_TOP_LEVEL = {
    "comment", "types", "enums", "commands", "feature", "extensions",
    "platforms", "tags", "formats", "sync", "spirvextensions",
    "videocodecs", "registry",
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


def parse_registry(path: pathlib.Path) -> dict:
    try:
        tree = ET.parse(path)
    except (ET.ParseError, OSError) as exc:
        raise RegistryError(f"cannot parse {path}: {exc}") from exc

    root = tree.getroot()
    if root.tag != ROOT_TAG:
        raise RegistryError(f"expected <registry>, got <{root.tag}>")

    unknown_top = sorted({child.tag for child in root} - KNOWN_TOP_LEVEL)
    if unknown_top:
        raise RegistryError("unknown top-level registry elements: " + ", ".join(unknown_top))

    result = {
        "registry_file": path.name,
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
            name = node.get("name") or text_of(node.find("name"))
            if not name:
                # Some type declarations are intentionally unnamed category wrappers.
                if node.get("category") in {"include", "define"}:
                    continue
                raise RegistryError("unnamed <type> declaration")
            result["types"].append({
                "name": name,
                "category": node.get("category", ""),
                "alias": node.get("alias", ""),
                "requires": node.get("requires", ""),
                "parent": node.get("parent", ""),
                "protect": node.get("protect", ""),
                "declaration": text_of(node),
            })

    commands_node = root.find("commands")
    if commands_node is not None:
        for node in commands_node.findall("command"):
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
                pname = text_of(param.find("name"))
                ptype = text_of(param.find("type"))
                if not pname or not ptype:
                    raise RegistryError(f"{name}: parameter missing name or type")
                params.append({
                    "name": pname,
                    "type": ptype,
                    "declaration": text_of(param),
                    "pointer_depth": text_of(param).count("*"),
                    "const": "const" in (param.text or ""),
                    "len": param.get("len", ""),
                    "altlen": param.get("altlen", ""),
                    "optional": param.get("optional", ""),
                    "externsync": param.get("externsync", ""),
                })
            result["commands"].append({
                "name": name,
                "alias": alias,
                "return_type": return_type,
                "params": params,
                "success_codes": node.get("successcodes", ""),
                "error_codes": node.get("errorcodes", ""),
                "queues": node.get("queues", ""),
                "render_pass": node.get("renderpass", ""),
                "video_coding": node.get(" videocoding", ""),
            })

    enums_node = root.find("enums")
    if enums_node is not None:
        for group in enums_node.findall("enums"):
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
            if block.tag not in {"require", "remove"}:
                if block.tag == "comment":
                    continue
                raise RegistryError(f"{feature['name']}: unknown feature child <{block.tag}>")
            entries = []
            for entry in list(block):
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
                if block.tag not in {"require", "remove"}:
                    if block.tag in {"comment"}:
                        continue
                    raise RegistryError(f"{ext['name']}: unknown extension child <{block.tag}>")
                entries = []
                for entry in list(block):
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
    tags_node = root.find("tags")
    if tags_node is not None:
        result["tags"] = [dict(node.attrib) for node in tags_node.findall("tag")]

    # Validate aliases and require/remove references. Unknown references are errors.
    known = {
        "type": {x["name"] for x in result["types"]},
        "command": {x["name"] for x in result["commands"]},
        "enum": {x["name"] for x in result["enums"]},
    }
    for section in ("features", "extensions"):
        for owner in result[section]:
            for block in owner["blocks"]:
                for item in block["entries"]:
                    name = item["name"]
                    if not name:
                        raise RegistryError(f"{owner['name']}: unnamed {item['kind']} in {block['kind']} block")
                    if name not in known[item["kind"]]:
                        # Extension-added enum values can be declared inline in the block.
                        if item["kind"] == "enum" and item["extends"]:
                            continue
                        raise RegistryError(f"{owner['name']}: unresolved {item['kind']} reference {name}")

    result["counts"] = {
        "types": len(result["types"]),
        "commands": len(result["commands"]),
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
        print(json.dumps({"status": "ok", "counts": data["counts"], "output": str(args.out_dir)}, indent=2))
        return 0
    except RegistryError as exc:
        print(f"registry generation failed: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
