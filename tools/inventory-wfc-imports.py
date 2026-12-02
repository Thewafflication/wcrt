"""Inventory direct and delay-loaded PE imports without loading the binaries.

Use explicit input files, including distributed DLLs. Optional provider DLLs
let the inventory trace dependencies and forwarded exports by symbol.
"""

import argparse
from collections import deque
import csv
import hashlib
import json
from pathlib import Path
import struct


class PeImage:
    def __init__(self, path):
        self.path = Path(path)
        self.data = self.path.read_bytes()
        if self.read(0, 2) != b"MZ":
            raise ValueError("missing DOS signature")
        pe = self.uint(0x3C, 4)
        if self.read(pe, 4) != b"PE\0\0":
            raise ValueError("missing PE signature")
        machine = self.uint(pe + 4, 2)
        self.architecture = {0x14C: "x86", 0x8664: "x64", 0xAA64: "arm64"}.get(machine)
        if self.architecture is None:
            raise ValueError(f"unsupported machine {machine:#x}")
        optional = pe + 24
        optional_size = self.uint(pe + 20, 2)
        magic = self.uint(optional, 2)
        if magic not in (0x10B, 0x20B):
            raise ValueError("unsupported optional header")
        self.width = 4 if magic == 0x10B else 8
        if (self.architecture == "x86") != (self.width == 4):
            raise ValueError("machine and optional header disagree")
        directory = 96 if self.width == 4 else 112
        if optional_size < directory:
            raise ValueError("truncated optional header")
        self.read(optional, optional_size)
        self.image_base = self.uint(optional + (28 if self.width == 4 else 24), self.width)
        self.headers_size = self.uint(optional + 60, 4)
        count = self.uint(optional + directory - 4, 4)
        if count > (optional_size - directory) // 8:
            raise ValueError("data directories exceed optional header")
        self.directories = [
            (self.uint(optional + directory + i * 8, 4),
             self.uint(optional + directory + i * 8 + 4, 4))
            for i in range(count)
        ]
        self.sections = []
        for i in range(self.uint(pe + 6, 2)):
            section = optional + optional_size + i * 40
            self.read(section, 40)
            self.sections.append((self.uint(section + 12, 4),
                                  self.uint(section + 16, 4),
                                  self.uint(section + 20, 4)))

    def read(self, offset, size):
        if offset < 0 or size < 0 or offset + size > len(self.data):
            raise ValueError(f"PE read outside file at {offset:#x}")
        return self.data[offset:offset + size]

    def uint(self, offset, size):
        return int.from_bytes(self.read(offset, size), "little")

    def offset(self, rva, size=1):
        if 0 <= rva and rva + size <= self.headers_size:
            self.read(rva, size)
            return rva
        for address, raw_size, raw_offset in self.sections:
            delta = rva - address
            if 0 <= delta and delta + size <= raw_size:
                self.read(raw_offset + delta, size)
                return raw_offset + delta
        raise ValueError(f"unmapped or unbacked RVA {rva:#x}")

    def string(self, rva, limit=None):
        result = bytearray()
        while limit is None or rva < limit:
            byte = self.data[self.offset(rva)]
            if byte == 0:
                return result.decode("ascii")
            result.append(byte)
            rva += 1
        raise ValueError("unterminated export forwarder")

    def imports(self):
        result = []
        for index, kind, size in ((1, "direct", 20), (13, "delay", 32)):
            if index >= len(self.directories):
                continue
            rva, directory_size = self.directories[index]
            if rva == 0 and directory_size == 0:
                continue
            if rva == 0 or directory_size < size:
                raise ValueError(f"invalid {kind} import directory")
            terminated = False
            for delta in range(0, directory_size - size + 1, size):
                descriptor = self.read(self.offset(rva + delta, size), size)
                if not any(descriptor):
                    terminated = True
                    break
                fields = struct.unpack("<" + "I" * (size // 4), descriptor)
                if kind == "direct":
                    table, _, _, name, address_table = fields
                    table = table or address_table
                    convert = lambda value: value
                else:
                    attributes, name, _, address_table, table, _, _, _ = fields
                    if attributes & ~1:
                        raise ValueError("unsupported delay import attributes")
                    convert = (lambda value: value) if attributes & 1 else (
                        lambda value: value - self.image_base)
                    if not table:
                        raise ValueError("delay import has no name table")
                    table = convert(table)
                if not name or not table:
                    raise ValueError(f"invalid {kind} import descriptor")
                module = self.string(convert(name)).lower()
                if not module:
                    raise ValueError("empty import module")
                while True:
                    thunk = self.uint(self.offset(table, self.width), self.width)
                    if thunk == 0:
                        break
                    if thunk & (1 << (self.width * 8 - 1)):
                        symbol = f"#{thunk & 0xFFFF}"
                    else:
                        symbol = self.string(convert(thunk) + 2)
                    result.append({"module": module, "symbol": symbol, "kind": kind})
                    table += self.width
            if not terminated:
                raise ValueError(f"unterminated {kind} import descriptors")
        return sorted(result, key=lambda row: (row["module"], row["symbol"], row["kind"]))

    def exports(self):
        return {symbol: forwarder for symbol, (_, forwarder) in self.export_entries().items()}

    def export_entries(self):
        if not self.directories or self.directories[0] == (0, 0):
            return {}
        rva, size = self.directories[0]
        if not rva or size < 40:
            raise ValueError("invalid export directory")
        directory = self.offset(rva, 40)
        base, count, names, addresses, name_table, ordinal_table = struct.unpack(
            "<6I", self.read(directory + 16, 24))
        if count == 0:
            if names:
                raise ValueError("named exports without an address table")
            return {}
        if not addresses or (names and (not name_table or not ordinal_table)):
            raise ValueError("missing export tables")
        address_offset = self.offset(addresses, 4 * count)
        entries = {}
        for index in range(count):
            address = self.uint(address_offset + 4 * index, 4)
            if not address:
                continue
            forwarder = None
            if rva <= address < rva + size:
                forwarder = self.string(address, limit=rva + size)
                if not forwarder:
                    raise ValueError("empty export forwarder")
            ordinal = base + index
            entries[f"#{ordinal}"] = (ordinal, forwarder)
        if names:
            name_offset = self.offset(name_table, 4 * names)
            ordinal_offset = self.offset(ordinal_table, 2 * names)
            for index in range(names):
                name_rva = self.uint(name_offset + 4 * index, 4)
                ordinal = self.uint(ordinal_offset + 2 * index, 2)
                entry = f"#{base + ordinal}"
                if not name_rva or ordinal >= count or entry not in entries:
                    raise ValueError("invalid named export")
                name = self.string(name_rva)
                if not name or name in entries:
                    raise ValueError("invalid named export")
                entries[name] = entries[entry]
        return entries


def provider(module):
    if module.startswith(("msvcp", "vcruntime", "libstdc++", "libgcc", "libwinpthread")):
        return "compiler-runtime"
    if module.startswith(("api-ms-win-crt-", "ucrtbase", "ucrtbased", "msvcrt", "msvcr")):
        return "c-runtime"
    if module == "wcrt.dll":
        return "wcrt"
    # Do not assume an unknown DLL is provided by the operating system.
    if module in {"kernel32.dll", "user32.dll", "advapi32.dll", "ole32.dll",
                  "oleaut32.dll", "shell32.dll", "shlwapi.dll", "gdi32.dll",
                  "comdlg32.dll", "comctl32.dll", "ws2_32.dll", "ntdll.dll",
                  "version.dll", "uuid.dll", "winmm.dll", "uxtheme.dll"}:
        return "windows-api"
    return "unclassified"


def inventory(paths, source_revision):
    binaries = []
    matrix = []
    for path in paths:
        pe = PeImage(path)
        identity = str(pe.path.resolve())
        imports = pe.imports()
        binaries.append({"path": identity, "sha256": hashlib.sha256(pe.data).hexdigest(),
                         "architecture": pe.architecture, "imports": imports})
        for row in imports:
            matrix.append({"binary": identity, "architecture": pe.architecture,
                           **row, "provider": provider(row["module"]),
                           "abi": "unassessed", "compatibility": "unassessed"})
    return {"schemaVersion": 1, "sourceRevision": source_revision,
            "scope": "explicit binaries; direct and delay imports; no recursive resolution",
            "binaries": binaries, "matrix": matrix}


def dependency_graph(roots, providers, aliases, leaf_providers=()):
    images = {}
    imports = []
    exports = {}
    scanned = set()
    root_images = [PeImage(path) for path in roots]
    leaves = {Path(path).resolve() for path in leaf_providers}
    for image in [*root_images, *(PeImage(path) for path in [*providers, *leaf_providers])]:
        key = (image.architecture, image.path.name.lower())
        if key in images:
            raise ValueError(f"duplicate {key[0]} module {key[1]}")
        images[key] = image
    queue = deque(root_images)

    def resolve(architecture, module, symbol):
        visited = set()
        chain = []
        while (module, symbol) not in visited:
            visited.add((module, symbol))
            filename = aliases.get(module, module)
            key = (architecture, filename)
            chain.append({"module": module, "provider": filename, "symbol": symbol})
            if key not in images:
                return "MissingModule", chain
            if key not in exports:
                image = images[key]
                exports[key] = image.exports()
                queue.append(image)
            if symbol not in exports[key]:
                return "MissingExport", chain
            forwarder = exports[key][symbol]
            if forwarder is None:
                return "Resolved", chain
            module, separator, symbol = forwarder.rpartition(".")
            if not separator or not module or not symbol or any(char in module for char in "/\\:"):
                return "InvalidForwarder", chain
            module = module.lower()
            if not module.endswith((".dll", ".exe", ".ocx")):
                module += ".dll"
        return "ForwarderCycle", chain

    modules = []
    while queue:
        image = queue.popleft()
        key = (image.architecture, image.path.name.lower())
        if key in scanned:
            continue
        scanned.add(key)
        path = image.path.resolve()
        modules.append({"path": str(path), "architecture": image.architecture,
                        "sha256": hashlib.sha256(image.data).hexdigest(), "importsTraversed": path not in leaves})
        if path in leaves:
            continue
        for row in image.imports():
            status, chain = resolve(image.architecture, row["module"], row["symbol"])
            imports.append({"binary": key[1], "architecture": image.architecture,
                            **row, "status": status, "chain": chain})
    return {"scope": "recursive resolution through supplied modules and aliases",
            "aliases": aliases, "modules": modules, "imports": imports}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries", nargs="+", type=Path)
    parser.add_argument("--source-revision", required=True,
                        help="source checkout revision; does not prove binary provenance")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--provider", action="append", default=[], type=Path,
                        help="explicit provider image to trace (repeatable)")
    parser.add_argument("--leaf-provider", action="append", default=[], type=Path,
                        help="resolve symbols in this image without traversing its own imports")
    parser.add_argument("--module-alias", action="append", default=[], metavar="NAME=DLL",
                        help="map an import module or API-set name to a supplied provider")
    args = parser.parse_args()
    aliases = {}
    for pair in args.module_alias:
        name, separator, filename = pair.lower().partition("=")
        if (not separator or not name or not filename or name in aliases or
                any(char in name + filename for char in "/\\:=")):
            parser.error(f"invalid module alias: {pair}")
        aliases[name] = filename
    # Parse every input before writing, so a malformed image cannot produce a
    # partial inventory that looks complete.
    record = inventory(args.binaries, args.source_revision)
    graph = None
    if args.provider or args.leaf_provider or aliases:
        graph = dependency_graph(args.binaries, args.provider, aliases, args.leaf_provider)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "imports.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    with (args.output / "imports.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=["binary", "architecture", "module",
                                "symbol", "kind", "provider", "abi", "compatibility"])
        writer.writeheader()
        writer.writerows(record["matrix"])
    if graph is not None:
        (args.output / "dependency-graph.json").write_text(
            json.dumps(graph, indent=2) + "\n", encoding="utf-8")
    print(f"Inventoried {len(record['binaries'])} binaries and {len(record['matrix'])} imports.")


if __name__ == "__main__":
    main()
