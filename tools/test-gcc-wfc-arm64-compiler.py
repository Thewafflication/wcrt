"""Build the WFC BASIC-to-ARM64 compiler path with ARM64 Windows GCC and WCRT."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import importlib.util
import json
from pathlib import Path
import re
import shutil
import subprocess


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "bounded_cpp", ROOT / "tools/test-gcc-cpp-consumer.py")
PROBE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PROBE)

TARGET = "aarch64-w64-mingw32"
CONTROL_LIBRARIES = ("comdlg32", "mscomctl", "mscomctl2", "mswinsck")
GCC_ARCHIVES = ("stdc++", "supc++", "gcc", "mingw32", "mingwex")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gxx", required=True, type=Path)
    parser.add_argument("--dlltool", required=True, type=Path)
    parser.add_argument("--sdk-include", required=True, type=Path,
                        help="ARM64 MinGW SDK include directory")
    parser.add_argument("--wcrt-build", required=True, type=Path)
    parser.add_argument("--wfc-source", required=True, type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-wfc-arm64-compiler")
    parser.add_argument("--jobs", type=int, default=1, help="parallel compilations")
    parser.add_argument("--run", action="store_true", help="execute on a Windows ARM64 host")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    gxx = args.gxx.resolve(strict=True)
    dlltool = args.dlltool.resolve(strict=True)
    sdk = args.sdk_include.resolve(strict=True)
    wcrt = args.wcrt_build.resolve(strict=True)
    wfc = args.wfc_source.resolve(strict=True)
    output = args.output.resolve()
    if output == wcrt:
        parser.error("output must differ from the WCRT build directory")
    output.mkdir(parents=True, exist_ok=True)
    record = {"test": "TC-0132", "architecture": "arm64", "status": "Fail", "commands": []}

    def run(*command):
        arguments = [str(arg) for arg in command]
        result = subprocess.run(arguments, cwd=output, capture_output=True,
                                text=True, timeout=1200, check=False)
        record["commands"].append({"arguments": arguments, "exitCode": result.returncode,
                                   "stdout": result.stdout, "stderr": result.stderr})
        if result.returncode:
            raise RuntimeError(f"{arguments[0]} exited with {result.returncode}\n{result.stderr}")
        return result.stdout.strip()

    try:
        record["compiler"] = run(gxx, "--version").splitlines()[0]
        if run(gxx, "-dumpmachine") != TARGET:
            raise ValueError(f"expected a {TARGET} compiler")
        gcc_headers = Path(run(gxx, "-print-file-name=include")).resolve(strict=True)
        cpp_headers = gcc_headers / "c++"
        if not (cpp_headers / TARGET / "bits/c++config.h").is_file():
            raise ValueError("could not find the toolchain's installed libstdc++ headers")
        runtime = PROBE.PE.PeImage(wcrt / "wcrt.dll")
        if runtime.architecture != "arm64":
            raise ValueError("WCRT DLL must be ARM64")
        if any(row["module"] != "kernel32.dll" for row in runtime.imports()):
            raise ValueError("WCRT DLL has dependencies beyond kernel32.dll")

        # Win32 gthreads uses sys/timeb.h for timespec. Use WCRT's timespec
        # without bringing MinGW's definitions of CRT scalar and stream types in.
        gthr = output / "gthr-headers"
        timeb = gthr / "sys/timeb.h"
        timeb.parent.mkdir(parents=True, exist_ok=True)
        timeb.write_text("#include <time.h>\n", encoding="ascii")
        original_corecrt = sdk / "corecrt.h"
        corecrt, aliases = re.subn(r"(typedef (?:_Mbstatet|int) )mbstate_t;",
                                   r"\1wcrt_mingw_mbstate_t;",
                                   original_corecrt.read_text(encoding="utf-8"))
        if aliases != 2:
            raise ValueError("unexpected MinGW corecrt.h mbstate_t declarations")
        # Windows API declarations use corecrt.h too. Keep its two alternate
        # mbstate_t typedefs private to the SDK and leave WCRT's type active.
        corecrt_overlay = gthr / "corecrt.h"
        corecrt_overlay.write_text(corecrt, encoding="utf-8")
        controls = [wfc / "lib" / f"wfc-{name}" for name in CONTROL_LIBRARIES]
        sources = [ROOT / "tests/cpp/wfc-arm64-compiler.cpp",
                   *(wfc / f"src/compiler/{name}.cpp"
                     for name in ("lexer", "parser", "lower", "arm64", "native_host")),
                   *(wfc / f"src/interpreter/{name}.cpp"
                     for name in ("native_engine", "builtin_misc", "files")),
                   wfc / "src/ui/control_lookup.cpp", wfc / "src/ui/control_tables.cpp",
                   *(control / f"src/{name}_tables.cpp"
                     for name, control in zip(CONTROL_LIBRARIES, controls))]
        compile_flags = [
            "-std=c++20", "-O0", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
            "-DWCRT_DLL=1", "-DWCRT_GNU_CPP=1", "-DWCRT_POSIX=1", "-D_WINT_T=1", "-D_MODE_T_=1",
            "-nostdinc", "-nostdinc++", "-isystem", cpp_headers,
            "-isystem", cpp_headers / TARGET, "-isystem", cpp_headers / "backward",
            "-isystem", wcrt / "include", "-isystem", gthr, "-isystem", gcc_headers,
            "-idirafter", sdk, "-include", "wchar.h", "-include", "stdlib.h",
            "-I", wfc / "src", "-I", wfc / "include",
        ]
        for control in controls:
            compile_flags.extend(["-I", control / "include"])
        compile_flags.extend(["-I", wfc / "lib/wfc-brun71/include"])
        archives = [Path(run(gxx, f"-print-file-name=lib{library}.a")).resolve(strict=True)
                    for library in GCC_ARCHIVES]
        record["wfcRevision"] = run("git", "-C", wfc, "rev-parse", "HEAD")
        record["controls"] = {control.name: run("git", "-C", control, "rev-parse", "HEAD")
                              for control in controls}
        record["brun71Revision"] = run("git", "-C", wfc / "lib/wfc-brun71", "rev-parse", "HEAD")
        record["inputs"] = {str(path): PROBE.sha256(path) for path in
                            [*sources, *archives, timeb, original_corecrt, corecrt_overlay,
                             wcrt / "wcrt.dll", wcrt / "wcrt.def"]}
        def compile_source(source):
            obj = output / f"{source.stem}.o"
            run(gxx, *compile_flags, "-c", source, "-o", obj)
            return obj

        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            objects = list(pool.map(compile_source, sources))
        import_library = output / "libwcrt.dll.a"
        run(dlltool, "-m", "arm64", "-d", wcrt / "wcrt.def", "-D", "wcrt.dll",
            "-l", import_library)
        exe = output / "wfc-arm64-compiler.exe"
        run(gxx, "-nostdlib", "-static",
            "-Wl,--entry,wcrt_cpp_entry,--subsystem,console,--gc-sections,--no-insert-timestamp",
            *objects, "-Wl,--start-group", *archives[:3], import_library,
            *archives[3:], "-lkernel32", "-Wl,--end-group", "-o", exe)
        image = PROBE.PE.PeImage(exe)
        imports = image.imports()
        required = {"_lock_file", "_unlock_file", "malloc", "free", "exit"}
        provided = {row["symbol"] for row in imports if row["module"] == "wcrt.dll"}
        modules = {row["module"] for row in imports}
        if (image.architecture != "arm64" or modules != {"wcrt.dll", "kernel32.dll"} or
                any(row["kind"] != "direct" for row in imports) or not required <= provided):
            raise ValueError(f"unexpected PE imports: modules {sorted(modules)}, "
                             f"missing WCRT symbols {sorted(required - provided)}")
        record["imports"] = imports
        record["executableSha256"] = PROBE.sha256(exe)
        record["wcrtSha256"] = PROBE.sha256(wcrt / "wcrt.dll")
        shutil.copyfile(wcrt / "wcrt.dll", output / "wcrt.dll")
        if args.run:
            if run(exe) != "WFC ARM64 compiler probe passed":
                raise ValueError("unexpected probe output")
        record["status"] = "RuntimePass" if args.run else "LinkPass"
    finally:
        (output / "result.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print(f"{record['status']} {exe} ({len(imports)} imports)")


if __name__ == "__main__":
    main()
