"""Synthetic PE fixtures exercise imports, exports and recursive resolution."""

import importlib.util
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location(
    "inventory", Path(__file__).resolve().parents[1] / "tools/inventory-wfc-imports.py")
INVENTORY = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(INVENTORY)


def image(width=8, delay=False, va=False):
    data = bytearray(0x800)

    def put(offset, value, size=4):
        data[offset:offset + size] = value.to_bytes(size, "little")

    data[:2] = b"MZ"
    put(0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    put(0x84, 0x14C if width == 4 else 0x8664, 2)
    put(0x86, 1, 2)
    optional_size = 224 if width == 4 else 240
    put(0x94, optional_size, 2)
    optional = 0x98
    put(optional, 0x10B if width == 4 else 0x20B, 2)
    base = 0x400000
    put(optional + (28 if width == 4 else 24), base, width)
    put(optional + 60, 0x200)
    directory = optional + (96 if width == 4 else 112)
    put(directory - 4, 16)
    index = 13 if delay else 1
    put(directory + index * 8, 0x1000)
    put(directory + index * 8 + 4, 64 if delay else 40)
    section = optional + optional_size
    put(section + 8, 0x600)
    put(section + 12, 0x1000)
    put(section + 16, 0x600)
    put(section + 20, 0x200)
    bias = base if va else 0
    if delay:
        values = [0 if va else 1, 0x1100 + bias, 0, 0x1200 + bias,
                  0x1200 + bias, 0, 0, 0]
    else:
        values = [0x1200, 0, 0, 0x1100, 0x1200]
    data[0x200:0x200 + len(values) * 4] = struct.pack("<" + "I" * len(values), *values)
    data[0x300:0x30D] = b"MSVCP140.dll\0"
    put(0x400, 0x1300 + bias, width)
    put(0x400 + width, (1 << (width * 8 - 1)) | 42, width)
    data[0x502:0x50A] = b"?cpp@@Y\0"
    return data


def exported_image(base, forwarder=None, width=8, imports=False):
    data = image(width)
    directory = 0x98 + (96 if width == 4 else 112)
    if not imports:
        data[directory + 8:directory + 16] = bytes(8)
    struct.pack_into("<II", data, directory, 0x1380, 0x180)
    struct.pack_into("<6I", data, 0x590, base, 2, 1, 0x13B0, 0x13C0, 0x13C4)
    struct.pack_into("<II", data, 0x5B0, 0x1400 if forwarder else 0x1550, 0x1551)
    struct.pack_into("<IH", data, 0x5C0, 0x1440, 0)
    data[0x640:0x648] = b"?cpp@@Y\0"
    if forwarder:
        data[0x600:0x600 + len(forwarder)] = forwarder
    return data


class ImportInventoryTests(unittest.TestCase):
    def parse(self, data):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.exe"
            path.write_bytes(data)
            return INVENTORY.PeImage(path).imports()

    def test_named_and_ordinal_for_both_widths_and_import_kinds(self):
        for width in (4, 8):
            for delay in (False, True):
                with self.subTest(width=width, delay=delay):
                    rows = self.parse(image(width, delay))
                    self.assertEqual([row["symbol"] for row in rows], ["#42", "?cpp@@Y"])
                    self.assertTrue(all(row["module"] == "msvcp140.dll" for row in rows))
                    self.assertTrue(all(row["kind"] == ("delay" if delay else "direct")
                                        for row in rows))

    def test_legacy_delay_virtual_addresses(self):
        self.assertEqual(len(self.parse(image(4, True, True))), 2)

    def test_direct_import_address_table_fallback(self):
        data = image()
        data[0x200:0x204] = bytes(4)
        self.assertEqual(len(self.parse(data)), 2)

    def test_reject_unmapped_thunk_and_unterminated_directory(self):
        data = image()
        data[0x200:0x204] = (0x8000).to_bytes(4, "little")
        with self.assertRaisesRegex(ValueError, "unmapped"):
            self.parse(data)
        data = image()
        data[0x200 + 20:0x200 + 40] = data[0x200:0x200 + 20]
        with self.assertRaisesRegex(ValueError, "unterminated"):
            self.parse(data)

    def test_reject_truncated_image_and_unsupported_machine(self):
        with self.assertRaises(ValueError):
            self.parse(image()[:0x410])
        data = image()
        data[0x84:0x86] = b"\x00\x00"
        with self.assertRaisesRegex(ValueError, "unsupported machine"):
            self.parse(data)

    def test_no_imports_and_provider_classification(self):
        data = image()
        data[0x110:0x118] = bytes(8)  # PE32+ import directory
        self.assertEqual(self.parse(data), [])
        self.assertEqual(INVENTORY.provider("msvcp140.dll"), "compiler-runtime")
        self.assertEqual(INVENTORY.provider("vcruntime140.dll"), "compiler-runtime")
        self.assertEqual(INVENTORY.provider("api-ms-win-crt-heap-l1-1-0.dll"), "c-runtime")
        self.assertEqual(INVENTORY.provider("kernel32.dll"), "windows-api")
        self.assertEqual(INVENTORY.provider("wfcrt.dll"), "unclassified")

    def test_cli_does_not_write_partial_reports(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            valid = root / "valid.exe"
            invalid = root / "invalid.exe"
            output = root / "report"
            valid.write_bytes(image())
            invalid.write_bytes(b"not a PE")
            command = [sys.executable, str(Path(INVENTORY.__file__)),
                       str(valid), str(invalid), "--source-revision", "fixture",
                       "--output", str(output)]
            result = subprocess.run(command, capture_output=True, check=False)
            self.assertNotEqual(result.returncode, 0)
            self.assertFalse(output.exists())
            command.remove(str(invalid))
            result = subprocess.run(command, capture_output=True, check=False)
            self.assertEqual(result.returncode, 0, result.stderr.decode())
            self.assertTrue((output / "imports.json").is_file())
            self.assertTrue((output / "imports.csv").is_file())

    def test_resolve_named_and_ordinal_exports_and_recursive_imports(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            consumer = root / "consumer.exe"
            provider = root / "runtime.dll"
            backend = root / "backend.dll"
            consumer.write_bytes(image())
            provider.write_bytes(exported_image(41, b"backend.#7\0", imports=True))
            backend.write_bytes(exported_image(7))
            self.assertEqual(INVENTORY.PeImage(provider).export_entries()["?cpp@@Y"],
                             (41, "backend.#7"))
            graph = INVENTORY.dependency_graph([consumer], [provider, backend],
                                               {"msvcp140.dll": "runtime.dll"})
            self.assertEqual(len(graph["modules"]), 3)
            self.assertEqual(len(graph["imports"]), 4)
            self.assertTrue(all(row["status"] == "Resolved" for row in graph["imports"]))
            chain = graph["imports"][1]["chain"]
            self.assertEqual([(part["provider"], part["symbol"]) for part in chain],
                             [("runtime.dll", "?cpp@@Y"), ("backend.dll", "#7")])
            graph = INVENTORY.dependency_graph([consumer], [backend], {"msvcp140.dll": "runtime.dll"},
                                               leaf_providers=[provider])
            self.assertEqual(len(graph["imports"]), 2)
            self.assertFalse(graph["modules"][1]["importsTraversed"])

    def test_missing_architecture_export_and_forward_cycle(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            consumer = root / "consumer.exe"
            provider = root / "msvcp140.dll"
            consumer.write_bytes(image())
            provider.write_bytes(exported_image(41, width=4))
            graph = INVENTORY.dependency_graph([consumer], [provider], {})
            self.assertEqual([row["status"] for row in graph["imports"]],
                             ["MissingModule", "MissingModule"])
            provider.write_bytes(exported_image(7, b"msvcp140.?cpp@@Y\0"))
            graph = INVENTORY.dependency_graph([consumer], [provider], {})
            self.assertEqual([row["status"] for row in graph["imports"]],
                             ["MissingExport", "ForwarderCycle"])

    def test_reject_export_forwarder_outside_string_boundary(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "fixture.dll"
            data = exported_image(41, b"backend.#7\0")
            struct.pack_into("<I", data, 0x98 + 112 + 4, 0x82)
            path.write_bytes(data)
            with self.assertRaisesRegex(ValueError, "unterminated export forwarder"):
                INVENTORY.PeImage(path).exports()


if __name__ == "__main__":
    unittest.main()
