"""Qualify bounded GCC C++20 language, wide and narrow WCRT DLL consumers.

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

TARGETS = {
    "x86_64-w64-mingw32": ("x64", "i386:x86-64", ["-mlong-double-64"]),
    # ARM64 uses the target calling convention for these legacy attributes.
    "aarch64-w64-mingw32": ("arm64", "arm64", ["-Wno-error=attributes"]),
}


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def audit_imports(imports, profile="language"):
    modules = {row["module"] for row in imports}
    if modules != {"wcrt.dll", "kernel32.dll"}:
        raise ValueError(f"unexpected consumer DLL dependencies: {sorted(modules)}")
    required = {"tmpfile", "fclose", "exit", "wcrt_errno", "__wcrt_stdout"}
    if profile == "language":
        required |= {"malloc", "free", "fread", "atexit"}
    elif profile == "wide":
        required |= {"wcscpy", "wcslen", "wcscmp", "wmemmove", "wmemcmp",
                     "mbsinit", "mbrtowc", "wcrtomb", "wcstoll", "wcstoull",
                     "wcstold", "swprintf", "swscanf", "fputws", "fgetws",
                     "towlower", "towupper", "wctype", "wctrans", "iswctype", "towctrans",
                     "btowc", "wctob"}
    elif profile == "narrow":
        required |= {"isblank", "strtoll", "strtoull", "atoll", "llabs", "lldiv",
                     "strtof", "strtold", "snprintf", "vsnprintf", "vsscanf", "vfscanf",
                     "malloc", "free"}
    else:
        raise ValueError(f"unknown consumer profile: {profile}")
    actual = {row["symbol"] for row in imports if row["module"] == "wcrt.dll"}
    if not required <= actual:
        raise ValueError(f"missing WCRT imports: {sorted(required - actual)}")
    if any(row["kind"] != "direct" for row in imports):
        raise ValueError("unexpected delayed consumer dependency")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gxx", required=True, type=Path)
    parser.add_argument("--dlltool", type=Path, help="target import library tool for a cross compiler")
    parser.add_argument("--wcrt-build", required=True, type=Path,
                        help="matching build containing wcrt.dll, wcrt.def, include/")
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-cpp-consumer")
    parser.add_argument("--profile", choices=("language", "wide", "narrow"), default="language")
    parser.add_argument("--link-only", action="store_true", help="audit the built PE without executing it")
    args = parser.parse_args()
    gxx = args.gxx.resolve(strict=True)
    dlltool = (args.dlltool or (gxx.parent / "dlltool.exe")).resolve(strict=True)
    build = args.wcrt_build.resolve(strict=True)
    output = args.output.resolve()
    if output == build:
        parser.error("output must differ from the WCRT build directory")
    output.mkdir(parents=True, exist_ok=True)
    test_id = {"language": "TC-0093", "wide": "TC-0094", "narrow": "TC-0095"}[args.profile]
    record = {"test": test_id, "profile": args.profile, "status": "Fail",
              "scope": f"C++20 {args.profile}/WCRT DLL ABI only",
              "excluded": ["C++ startup", "static WCRT archive", "exceptions", "RTTI", "TLS", "libstdc++"],
              "commands": []}

    def run(arguments, expected_failure=False):
        result = subprocess.run([str(arg) for arg in arguments], cwd=output,
                                capture_output=True, text=True, timeout=600, check=False)
        record["commands"].append({"arguments": [str(arg) for arg in arguments],
                                   "exitCode": result.returncode,
                                   "expectedFailure": expected_failure,
                                   "stdout": result.stdout, "stderr": result.stderr})
        if expected_failure:
            if result.returncode == 0 or "WCRT requires binary64 long double" not in result.stderr:
                raise RuntimeError("wide header did not reject an incompatible long-double ABI")
            return result.stdout.strip()
        if result.returncode:
            raise RuntimeError(f"command failed ({result.returncode}): {arguments[0]}\n{result.stderr}")
        return result.stdout.strip()

    try:
        record["compiler"] = {"path": str(gxx), "sha256": sha256(gxx),
                              "version": run([gxx, "--version"]),
                              "target": run([gxx, "-dumpmachine"])}
        target = record["compiler"]["target"]
        if target not in TARGETS:
            raise ValueError("this qualification requires x64 or ARM64 Windows GCC")
        architecture, machine, abi_flags = TARGETS[target]
        record["architecture"] = architecture
        source = ROOT / f"tests/cpp/{args.profile}-consumer.cpp"
        inputs = [source, Path(__file__).resolve(), Path(PE.__file__),
                  build / "wcrt.dll", build / "wcrt.def", dlltool,
                  *sorted((build / "include").rglob("*.h"))]
        if not (build / "include/stddef.h").is_file():
            raise ValueError("WCRT build has no packaged headers")
        record["inputs"] = [{"path": str(path), "sha256": sha256(path)} for path in inputs]
        if PE.PeImage(build / "wcrt.dll").architecture != architecture:
            raise ValueError(f"WCRT DLL must be {architecture}")
        header_source = ROOT / "tests/cpp" / {"language": "integer-headers.cpp",
                                             "wide": "wide-headers.cpp",
                                             "narrow": "narrow-headers.cpp"}[args.profile]
        record["inputs"].append({"path": str(header_source), "sha256": sha256(header_source)})
        for standard in ("c++11", "c++20"):
            for c89 in (False, True):
                run([gxx, f"-std={standard}", *abi_flags, "-fno-builtin", "-Wall", "-Wextra", "-Werror", "-pedantic-errors",
                     "-nostdinc", "-nostdinc++", "-I", build / "include",
                     *(["-DWCRT_C89=1"] if c89 else []), "-fsyntax-only", header_source])
            if args.profile in ("wide", "narrow"):
                headers = (("wchar.h", "wctype.h") if args.profile == "wide" else
                           ("ctype.h", "limits.h", "stdarg.h", "stdio.h", "stdlib.h"))
                for header in headers:
                    run([gxx, f"-std={standard}", *abi_flags, "-fno-builtin", "-Wall", "-Wextra",
                         "-Werror", "-pedantic-errors", "-nostdinc", "-nostdinc++",
                         "-I", build / "include", "-x", "c++", "-fsyntax-only", build / "include" / header])
                if architecture == "x64":
                    run([gxx, f"-std={standard}", "-mlong-double-80", "-nostdinc", "-nostdinc++",
                         "-I", build / "include", "-fsyntax-only", header_source], expected_failure=True)
                    run([gxx, f"-std={standard}", "-mlong-double-80", "-DWCRT_C89=1", "-nostdinc",
                         "-nostdinc++", "-I", build / "include", "-fsyntax-only", header_source])
        import_library = output / "libwcrt.dll.a"
        run([dlltool, "-m", machine, "-d", build / "wcrt.def", "-D", "wcrt.dll",
             "-l", import_library])
        obj = output / f"{args.profile}-consumer.o"
        run([gxx, "-std=c++20", *abi_flags, "-Wall", "-Wextra", "-Werror", "-fno-builtin",
             "-nostdinc", "-nostdinc++",
             "-fno-exceptions", "-fno-rtti", "-DWCRT_DLL=1", "-I", build / "include",
             "-c", source, "-o", obj])
        exe = output / f"{args.profile}-consumer.exe"
        run([gxx, "-nostdlib", "-Wl,--entry,wcrt_cpp_entry", "-Wl,--subsystem,console",
             obj, import_library, "-lkernel32", "-o", exe])
        target_dll = output / "wcrt.dll"
        if target_dll.resolve() != (build / "wcrt.dll").resolve():
            shutil.copyfile(build / "wcrt.dll", target_dll)
        consumer = PE.PeImage(exe)
        if consumer.architecture != architecture:
            raise ValueError(f"consumer must be {architecture}")
        imports = consumer.imports()
        audit_imports(imports, args.profile)
        # Inspect WCRT itself too: a CRT-free consumer is insufficient when its
        # runtime DLL secretly delegates to the host C/C++ runtime.
        runtime_imports = PE.PeImage(target_dll).imports()
        if any(row["module"] != "kernel32.dll" for row in runtime_imports):
            raise ValueError("WCRT DLL has dependencies beyond kernel32.dll")
        record["imports"] = imports
        record["runtimeImports"] = runtime_imports
        record["executableSha256"] = sha256(exe)
        if not args.link_only:
            expected_output = ("WCRT C++20 language/ABI consumer passed" if args.profile == "language"
                               else f"WCRT C++ {args.profile} ABI consumer passed")
            record["runtimeOutput"] = run([exe])
            if record["runtimeOutput"] != expected_output:
                raise ValueError("consumer exit callback did not report success")
        record["status"] = "LinkPass" if args.link_only else "Pass"
    except Exception as error:
        record["error"] = str(error)
        raise
    finally:
        (output / "result.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print(f"{test_id} {record['status']}: {output / 'result.json'}")


if __name__ == "__main__":
    main()
