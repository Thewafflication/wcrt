"""Ensure the qualification cannot pass by linking a host CRT by accident."""

import importlib.util
from pathlib import Path
import unittest

SPEC = importlib.util.spec_from_file_location(
    "gcc_probe", Path(__file__).resolve().parents[1] / "tools/test-gcc-cpp-consumer.py")
PROBE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PROBE)


class ConsumerImportGateTests(unittest.TestCase):
    def imports(self):
        return [{"module": "wcrt.dll", "symbol": symbol, "kind": "direct"}
                for symbol in ("malloc", "free", "tmpfile", "fread", "fclose", "atexit", "exit",
                               "wcrt_errno", "__wcrt_stdout")] + [
                    {"module": "kernel32.dll", "symbol": "ExitProcess", "kind": "direct"}]

    def test_wcrt_boundary(self):
        PROBE.audit_imports(self.imports())

    def test_host_crt_and_missing_runtime_import_are_rejected(self):
        for module in ("msvcrt.dll", "ucrtbase.dll", "libstdc++-6.dll", "vcruntime140.dll"):
            with self.subTest(module=module), self.assertRaises(ValueError):
                PROBE.audit_imports(self.imports() + [
                    {"module": module, "symbol": "malloc", "kind": "direct"}])
        with self.assertRaises(ValueError):
            PROBE.audit_imports(self.imports()[1:])

    def test_delay_import_is_rejected(self):
        imports = self.imports()
        imports[0]["kind"] = "delay"
        with self.assertRaises(ValueError):
            PROBE.audit_imports(imports)

    def test_wide_profile_requires_its_own_runtime_interfaces(self):
        wide = [row for row in self.imports() if row["symbol"] not in {"malloc", "free", "fread", "atexit"}]
        for symbol in ("wcscpy", "wcslen", "wcscmp", "wmemmove", "wmemcmp", "mbsinit", "mbrtowc",
                       "wcrtomb", "wcstoll", "wcstoull", "wcstold", "swprintf", "swscanf",
                       "fputws", "fgetws", "towlower", "towupper", "wctype", "wctrans",
                       "iswctype", "towctrans", "btowc", "wctob"):
            wide.append({"module": "wcrt.dll", "symbol": symbol, "kind": "direct"})
        PROBE.audit_imports(wide, "wide")
        with self.assertRaises(ValueError):
            PROBE.audit_imports(wide[:-1], "wide")
        with self.assertRaises(ValueError):
            PROBE.audit_imports(wide, "unknown")

    def test_narrow_profile_requires_its_own_runtime_interfaces(self):
        narrow = [row for row in self.imports() if row["symbol"] not in {"fread", "atexit"}]
        for symbol in ("isblank", "strtoll", "strtoull", "atoll", "llabs", "lldiv",
                       "strtof", "strtold", "snprintf", "vsnprintf", "vsscanf", "vfscanf"):
            narrow.append({"module": "wcrt.dll", "symbol": symbol, "kind": "direct"})
        PROBE.audit_imports(narrow, "narrow")
        with self.assertRaises(ValueError):
            PROBE.audit_imports(narrow[:-1], "narrow")


if __name__ == "__main__":
    unittest.main()
