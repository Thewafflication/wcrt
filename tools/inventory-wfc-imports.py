"""Inventory direct and delay-loaded PE imports without loading the binaries.

Use explicit input files, including distributed DLLs. This is an inventory,
not an ABI compatibility or dependency-resolution claim.
"""

import argparse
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

    def string(self, rva):
        result = bytearray()
        while True:
            byte = self.data[self.offset(rva)]
            if byte == 0:
                return result.decode("ascii")
            result.append(byte)
            rva += 1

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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries", nargs="+", type=Path)
    parser.add_argument("--source-revision", required=True,
                        help="source checkout revision; does not prove binary provenance")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    # Parse every input before writing, so a malformed image cannot produce a
    # partial inventory that looks complete.
    record = inventory(args.binaries, args.source_revision)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "imports.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    with (args.output / "imports.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=["binary", "architecture", "module",
                                "symbol", "kind", "provider", "abi", "compatibility"])
        writer.writeheader()
        writer.writerows(record["matrix"])
    print(f"Inventoried {len(record['binaries'])} binaries and {len(record['matrix'])} imports.")


if __name__ == "__main__":
    main()
