"""Qualify the bounded x64 GCC C++20 -> WCRT DLL consumer boundary.

This deliberately excludes GNU startup, exceptions, RTTI, TLS, static objects,
and libstdc++. It must not be used as evidence of full WFC C++ compatibility.
"""

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("wfc_imports", ROOT / "tools/inventory-wfc-imports.py")
PE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PE)


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def audit_imports(imports):
    modules = {row["module"] for row in imports}
    if modules != {"wcrt.dll", "kernel32.dll"}:
        raise ValueError(f"unexpected consumer DLL dependencies: {sorted(modules)}")
    required = {"malloc", "free", "tmpfile", "fread", "fclose", "atexit", "exit",
                "wcrt_errno", "__wcrt_stdout"}
    actual = {row["symbol"] for row in imports if row["module"] == "wcrt.dll"}
    if not required <= actual:
        raise ValueError(f"missing WCRT imports: {sorted(required - actual)}")
    if any(row["kind"] != "direct" for row in imports):
        raise ValueError("unexpected delayed consumer dependency")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gxx", required=True, type=Path)
    parser.add_argument("--wcrt-build", required=True, type=Path,
                        help="fresh x64 build containing wcrt.dll, wcrt.def, include/")
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-cpp-consumer")
    args = parser.parse_args()
    gxx = args.gxx.resolve(strict=True)
    dlltool = gxx.parent / "dlltool.exe"
    build = args.wcrt_build.resolve(strict=True)
    output = args.output.resolve()
    if output == build:
        parser.error("output must differ from the WCRT build directory")
    output.mkdir(parents=True, exist_ok=True)
    record = {"test": "TC-0093", "status": "Fail", "scope": "x64 C++20 language/WCRT DLL ABI only",
              "excluded": ["C++ startup", "static WCRT archive", "exceptions", "RTTI", "TLS", "libstdc++"],
              "commands": []}

    def run(arguments):
        result = subprocess.run([str(arg) for arg in arguments], cwd=output,
                                capture_output=True, text=True, timeout=120, check=False)
        record["commands"].append({"arguments": [str(arg) for arg in arguments],
                                   "exitCode": result.returncode,
                                   "stdout": result.stdout, "stderr": result.stderr})
        if result.returncode:
            raise RuntimeError(f"command failed ({result.returncode}): {arguments[0]}\n{result.stderr}")
        return result.stdout.strip()

    try:
        record["compiler"] = {"path": str(gxx), "sha256": sha256(gxx),
                              "version": run([gxx, "--version"]),
                              "target": run([gxx, "-dumpmachine"])}
        if record["compiler"]["target"] != "x86_64-w64-mingw32":
            raise ValueError("this qualification requires x86_64-w64-mingw32 GCC")
        source = ROOT / "tests/cpp/language-consumer.cpp"
        inputs = [source, Path(__file__).resolve(), Path(PE.__file__),
                  build / "wcrt.dll", build / "wcrt.def", dlltool,
                  *sorted((build / "include").rglob("*.h"))]
        if not (build / "include/stddef.h").is_file():
            raise ValueError("WCRT build has no packaged headers")
        record["inputs"] = [{"path": str(path), "sha256": sha256(path)} for path in inputs]
        if PE.PeImage(build / "wcrt.dll").architecture != "x64":
            raise ValueError("WCRT DLL must be x64")
        header_source = ROOT / "tests/cpp/integer-headers.cpp"
        record["inputs"].append({"path": str(header_source), "sha256": sha256(header_source)})
        for standard in ("c++11", "c++20"):
            for c89 in (False, True):
                run([gxx, f"-std={standard}", "-Wall", "-Wextra", "-Werror", "-pedantic-errors",
                     "-nostdinc", "-nostdinc++", "-I", build / "include",
                     *(["-DWCRT_C89=1"] if c89 else []), "-fsyntax-only", header_source])
        import_library = output / "libwcrt.dll.a"
        run([dlltool, "-m", "i386:x86-64", "-d", build / "wcrt.def", "-D", "wcrt.dll",
             "-l", import_library])
        obj = output / "language-consumer.o"
        run([gxx, "-std=c++20", "-Wall", "-Wextra", "-Werror", "-fno-builtin",
             "-nostdinc", "-nostdinc++",
             "-fno-exceptions", "-fno-rtti", "-DWCRT_DLL=1", "-I", build / "include",
             "-c", source, "-o", obj])
        exe = output / "language-consumer.exe"
        run([gxx, "-nostdlib", "-Wl,--entry,wcrt_cpp_entry", "-Wl,--subsystem,console",
             obj, import_library, "-lkernel32", "-o", exe])
        target_dll = output / "wcrt.dll"
        if target_dll.resolve() != (build / "wcrt.dll").resolve():
            shutil.copyfile(build / "wcrt.dll", target_dll)
        imports = PE.PeImage(exe).imports()
        audit_imports(imports)
        # Inspect WCRT itself too: a CRT-free consumer is insufficient when its
        # runtime DLL secretly delegates to the host C/C++ runtime.
        runtime_imports = PE.PeImage(target_dll).imports()
        if any(row["module"] != "kernel32.dll" for row in runtime_imports):
            raise ValueError("WCRT DLL has dependencies beyond kernel32.dll")
        record["imports"] = imports
        record["runtimeImports"] = runtime_imports
        record["executableSha256"] = sha256(exe)
        record["runtimeOutput"] = run([exe])
        if record["runtimeOutput"] != "WCRT C++20 language/ABI consumer passed":
            raise ValueError("consumer exit callback did not report success")
        record["status"] = "Pass"
    except Exception as error:
        record["error"] = str(error)
        raise
    finally:
        (output / "result.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print(f"TC-0093 Pass: {output / 'result.json'}")


if __name__ == "__main__":
    main()
