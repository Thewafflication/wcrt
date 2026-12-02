"""Compile the isolated C++20 header probe or exercise the bounded GNU runtime."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import importlib.util
import shutil
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARCHITECTURES = {"i686-w64-mingw32": "x86", "x86_64-w64-mingw32": "x64"}

FILE_ABI_TYPES = ("__codecvt_utf8_base", "__codecvt_utf16_base", "__codecvt_utf8_utf16_base",
                  "basic_filebuf", "basic_ifstream", "basic_ofstream", "basic_fstream")


def file_abi_flags():
    return [f"-D{name}=__wcrt_{name.lstrip('_')}" for name in FILE_ABI_TYPES]


def target_tool(gxx, target, name):
    prefix = f"{target}-" if ARCHITECTURES[target] == "x86" else ""
    return gxx.with_name(f"{prefix}{name}.exe")


def cpp_target_headers(cpp, target):
    directory = cpp / target
    if target == "i686-w64-mingw32" and not directory.is_dir():
        directory = cpp / "x86_64-w64-mingw32/32"
    return directory


def build_import_library(gxx, target, definition, destination, run):
    dlltool = target_tool(gxx, target, "dlltool")
    tools_used = [dlltool]
    if ARCHITECTURES[target] == "x86":
        assembler = target_tool(gxx, target, "as")
        tools_used.append(assembler)
        flags = ["-m", "i386", "-S", assembler]
    else:
        flags = ["-m", "i386:x86-64"]
    run([dlltool, *flags, "-d", definition, "-D", "wcrt.dll", "-l", destination])
    return tools_used


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gxx", required=True, type=Path)
    inputs = parser.add_mutually_exclusive_group(required=True)
    inputs.add_argument("--wcrt-include", type=Path)
    inputs.add_argument("--wcrt-build", type=Path, help="run the runtime probe with a matching packaged WCRT build")
    parser.add_argument("--winpthreads-source", type=Path,
                        help="build and exercise the matching Winpthreads source with WCRT setjmp")
    parser.add_argument("--libstdcxx-source", type=Path,
                        help="build GNU file streams and conversion facets from the matching libstdc++-v3 source")
    parser.add_argument("--wfc-source", type=Path,
                        help="also build and execute the lexer and parser from this WFC source checkout")
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-stdlib-headers")
    args = parser.parse_args()
    gxx = args.gxx.resolve(strict=True)
    build = args.wcrt_build.resolve(strict=True) if args.wcrt_build else None
    if args.winpthreads_source and not build:
        parser.error("--winpthreads-source requires --wcrt-build")
    if args.libstdcxx_source and not args.winpthreads_source:
        parser.error("--libstdcxx-source requires --winpthreads-source")
    if args.wfc_source and not args.winpthreads_source:
        parser.error("--wfc-source requires --winpthreads-source")
    include = (build / "include" if build else args.wcrt_include).resolve(strict=True)
    output = args.output.resolve()
    if output == build:
        parser.error("output must differ from the WCRT build directory")
    output.mkdir(parents=True, exist_ok=True)
    scope = "C++20 standard-library header compilation"
    if build:
        scope = "Bounded x64 GNU C++ thread probe" if args.winpthreads_source else "Bounded single-threaded x64 GNU C++ runtime"
    if args.libstdcxx_source:
        scope = "Bounded x64 GNU C++ thread and file stream probe"
    if args.wfc_source:
        scope += " with WFC lexer and parser"
    record = {"scope": scope, "status": "Fail", "commands": []}

    def run(command, cwd=output):
        result = subprocess.run([str(arg) for arg in command], cwd=cwd, capture_output=True,
                                text=True, timeout=120, check=False)
        record["commands"].append({"arguments": [str(arg) for arg in command],
                                   "cwd": str(cwd),
                                   "exitCode": result.returncode,
                                   "stdout": result.stdout, "stderr": result.stderr})
        if result.returncode:
            diagnostics = "\n".join(line for line in result.stderr.splitlines()
                                    if not re.match(r"^\.+ ", line))
            raise RuntimeError(f"command failed: {command[0]}\n{diagnostics[:6000]}")
        return result

    try:
        target = run([gxx, "-dumpmachine"]).stdout.strip()
        if target not in ARCHITECTURES:
            raise ValueError("this assessment requires x86 or x64 Windows GCC")
        architecture = ARCHITECTURES[target]
        record["scope"] = scope.replace("x64", architecture)
        if build and architecture == "x86" and not args.winpthreads_source:
            raise ValueError("the x86 runtime requires --winpthreads-source")
        builtins = Path(run([gxx, "-print-file-name=include"]).stdout.strip()).resolve(strict=True)
        cpp = builtins / "c++"
        target_headers = cpp_target_headers(cpp, target)
        for header in (include / "stdlib.h", cpp / "string", target_headers / "bits/c++config.h"):
            if not header.is_file():
                raise ValueError(f"required header is unavailable: {header}")
        nm = target_tool(gxx, target, "nm")
        source = ROOT / "tests/cpp" / ("standard-library-runtime.cpp" if build else "standard-library-probe.cpp")
        record["compiler"] = {"path": str(gxx), "sha256": sha256(gxx), "target": target,
                              "version": run([gxx, "--version"]).stdout.strip()}
        record["inputs"] = [{"path": str(path), "sha256": sha256(path)}
                            for path in (source, Path(__file__).resolve(), nm)]
        obj = output / f"{source.stem}.o"
        command = [gxx, "-std=c++20", "-mlong-double-64", "-fno-builtin", "-DWCRT_DLL=1",
                   "-Wall", "-Wextra", "-Werror", "-nostdinc", "-nostdinc++"]
        if build:
            command += ["-DWCRT_MS_ERRNO=1", "-DWCRT_GNU_CPP=1"]
        thread_archive = None
        thread_headers = []
        if args.winpthreads_source:
            thread_archive, header_directory = build_winpthreads(
                args.winpthreads_source.resolve(strict=True), include, output, gxx, target, run, record)
            thread_headers.append(header_directory)
            command += ["-DWCRT_GNU_THREADS=1", "-DWCRT_POSIX=1", "-D_MODE_T_=1"]
        # libstdc++ uses include_next: its wrappers must precede WCRT's C
        # headers. No MinGW C runtime headers belong in this search path.
        for directory in (cpp, target_headers, cpp / "backward", *thread_headers, include, builtins):
            command += ["-isystem", directory]
        file_objects = []
        if args.libstdcxx_source:
            # Keep WCRT's mbstate_t-dependent types distinct from the prebuilt GNU archive.
            command += ["-DWCRT_GNU_FILE_STREAMS=1", *file_abi_flags()]
            file_objects = build_file_support(args.libstdcxx_source.resolve(strict=True),
                                              output, command, run, record)
        roots = [include, builtins, *thread_headers]
        wfc_objects = []
        dependencies = set()
        if args.wfc_source:
            wfc = args.wfc_source.resolve(strict=True)
            roots.extend([wfc / "src", wfc / "include"])
            command += ["-DWCRT_WFC_FRONTEND=1", "-I", wfc / "src", "-I", wfc / "include"]
            for name in ("lexer", "parser"):
                unit = wfc / "src/compiler" / f"{name}.cpp"
                record["inputs"].append({"path": str(unit), "sha256": sha256(unit)})
                wfc_obj = output / f"wfc-{name}.o"
                dependencies.update(compile_with_header_audit(command, unit, wfc_obj, roots, run))
                wfc_objects.append(wfc_obj)
        dependencies.update(compile_with_header_audit(command, source, obj, roots, run))
        if include / "stdlib.h" not in dependencies or not any(path.is_relative_to(cpp) for path in dependencies):
            raise ValueError("probe did not include both WCRT and the C++ standard-library headers")
        record["headers"] = [{"path": str(path), "sha256": sha256(path)}
                             for path in sorted(dependencies)]
        record["objectSha256"] = sha256(obj)
        record["undefinedSymbols"] = run([nm, "--undefined-only", "--format=posix", obj]).stdout.splitlines()
        if build:
            audit_and_run_runtime(build, output, gxx, target, obj, run, record,
                                  thread_archive, file_objects, wfc_objects)
        else:
            record["status"] = "HeaderCompilePass"
    except Exception as error:
        record["error"] = str(error)
        raise
    finally:
        (output / "result.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print(f"{record['status']}: {output / 'result.json'}")


def compile_with_header_audit(command, source, obj, roots, run):
    result = run(command + ["-H", "-c", source, "-o", obj])
    dependencies = set()
    for line in result.stderr.splitlines():
        match = re.match(r"^\.+ (.+)$", line)
        if match:
            header = Path(match.group(1)).resolve(strict=True)
            if not any(header.is_relative_to(base) for base in roots):
                raise ValueError(f"header escaped the isolated search roots: {header}")
            dependencies.add(header)
    return dependencies


def build_winpthreads(source, include, output, gxx, target, run, record):
    gcc = target_tool(gxx, target, "gcc")
    ar = target_tool(gxx, target, "ar")
    overrides = output / "winpthreads-wcrt-headers"
    overrides.mkdir(exist_ok=True)
    shutil.copyfile(include / "setjmp.h", overrides / "setjmp.h")
    inputs = [gcc, ar, include / "setjmp.h"]
    objects = []
    for name in ("barrier", "clock", "cond", "misc", "mutex", "nanosleep",
                 "rwlock", "sem", "spinlock", "sched", "thread"):
        unit = source / "src" / f"{name}.c"
        obj = output / f"winpthread-{name}.o"
        run([gcc, "-std=gnu11", "-O2", "-DNDEBUG", "-DIN_WINPTHREAD=1",
             "-D__USE_MINGW_ANSI_STDIO=0", "-I", overrides, "-I", source / "include",
             "-c", unit, "-o", obj])
        inputs.append(unit)
        objects.append(obj)
    for directory in (source / "src", source / "include"):
        inputs.extend(sorted(directory.glob("*.h")))
    record["inputs"].extend({"path": str(path), "sha256": sha256(path)} for path in inputs)
    archive = output / "libwinpthread-wcrt.a"
    # A deterministic archive with only the selected object files.
    archive.unlink(missing_ok=True)
    run([ar, "rcsD", archive, *objects])
    isolated = output / "winpthreads-public"
    isolated.mkdir(exist_ok=True)
    for name in ("pthread.h", "pthread_compat.h", "pthread_unistd.h", "sched.h"):
        shutil.copyfile(source / "include" / name, isolated / name)
    return archive, isolated


def build_file_support(source, output, command, run, record):
    units = {"codecvt11": source / "src/c++11/codecvt.cc",
             "codecvt98": source / "src/c++98/codecvt.cc",
             "codecvt-members": source / "config/locale/generic/codecvt_members.cc",
             "fstream-inst": source / "src/c++11/fstream-inst.cc",
             "stream-positions": ROOT / "src/cpp/gnu-stream-positions.cpp"}
    objects = []
    for name, unit in units.items():
        record["inputs"].append({"path": str(unit), "sha256": sha256(unit)})
        obj = output / f"{name}.o"
        run(command + ["-O2", "-ffunction-sections", "-fdata-sections", "-include", "stdint.h",
                       "-c", unit, "-o", obj])
        objects.append(obj)
    return objects


def audit_and_run_runtime(build, output, gxx, target, obj, run, record, thread_archive, file_objects, wfc_objects):
    pe_path = ROOT / "tools/inventory-wfc-imports.py"
    spec = importlib.util.spec_from_file_location("wfc_imports", pe_path)
    pe = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(pe)
    import_library = output / "libwcrt.dll.a"
    runtime = build / "wcrt.dll"
    definition = build / "wcrt.def"
    archive_names = ("libstdc++.a", "libsupc++.a", "libgcc.a", "libmingw32.a")
    if not thread_archive:
        archive_names += ("libwinpthread.a",)
    if file_objects:
        archive_names += ("libmingwex.a",)
    archives = []
    for name in archive_names:
        path = Path(run([gxx, f"-print-file-name={name}"]).stdout.strip())
        if not path.is_absolute() or not path.is_file():
            raise ValueError(f"GCC could not locate {name}")
        archives.append(path.resolve(strict=True))
    extensions = [archives.pop()] if file_objects else []
    if thread_archive:
        archives.append(thread_archive)
    architecture = ARCHITECTURES[target]
    runtime_image = pe.PeImage(runtime)
    if runtime_image.architecture != architecture:
        raise ValueError(f"WCRT DLL must target {architecture}")
    tools_used = build_import_library(gxx, target, definition, import_library, run)
    record["inputs"].extend({"path": str(path), "sha256": sha256(path)}
                            for path in [pe_path, *tools_used, runtime, definition, *archives, *extensions])
    exe = output / "standard-library-runtime.exe"
    pthread_provider = archives[-1].name
    providers = {"_tls_index": "libmingw32.a", **dict.fromkeys(
        ("pthread_mutex_lock", "pthread_mutex_unlock", "pthread_mutex_destroy"), pthread_provider)}
    if thread_archive:
        providers.update(dict.fromkeys(("pthread_create", "pthread_exit", "pthread_join"), pthread_provider))
        providers.update(dict.fromkeys(("__wcrt_setjmp", "longjmp"), import_library.name))
    prefix = "_" if architecture == "x86" else ""
    providers = {prefix + symbol: archive for symbol, archive in providers.items()}
    trace_flags = [f"-Wl,--trace-symbol,{symbol}" for symbol in providers]
    link = run([gxx, "-nostdlib", f"-Wl,--entry,{prefix}wcrt_cpp_entry,--subsystem,console", *trace_flags, obj,
                *file_objects, *wfc_objects, "-Wl,--start-group", *archives, import_library, *extensions,
                "-Wl,--end-group", "-lkernel32", "-o", exe])
    for symbol, archive in providers.items():
        providers_found = [line for line in link.stderr.splitlines() if line.endswith(f"definition of {symbol}")]
        if len(providers_found) != 1 or f"/{archive}(" not in providers_found[0].replace("\\", "/"):
            raise ValueError(f"{symbol} did not resolve to {archive}")

    executable = pe.PeImage(exe)
    if (executable.architecture != architecture or len(executable.directories) <= 9 or
            not all(executable.directories[9])):
        raise ValueError(f"expected an {architecture} executable with a native PE TLS directory")
    imports = executable.imports()
    runtime_imports = runtime_image.imports()
    if {row["module"] for row in imports} != {"wcrt.dll", "kernel32.dll"}:
        raise ValueError("unexpected executable imports")
    if {row["module"] for row in runtime_imports} != {"kernel32.dll"}:
        raise ValueError("unexpected WCRT imports")
    wcrt_symbols = {row["symbol"] for row in imports if row["module"] == "wcrt.dll"}
    required = {"_errno", "wcrt_errno", "rand_s", "malloc", "free", "atexit", "exit", "fma", "fmal", "time"}
    if thread_archive:
        required |= {"__wcrt_setjmp", "longjmp", "_beginthreadex", "_endthreadex"}
    if file_objects:
        required |= {"_wfopen", "fseeko64", "ftello64", "strnlen", "wcsnlen"}
    if wfc_objects:
        required |= {"_localtime64_s", "snprintf"}
    if not required <= wcrt_symbols or any(symbol.startswith("pthread_") for symbol in wcrt_symbols):
        raise ValueError(f"unexpected C runtime or pthread symbol provider; missing {sorted(required - wcrt_symbols)}")
    record["imports"] = imports
    record["runtimeImports"] = runtime_imports
    record["tlsDirectory"] = executable.directories[9]
    record["executableSha256"] = sha256(exe)
    shutil.copyfile(runtime, output / "wcrt.dll")
    with tempfile.TemporaryDirectory(prefix="probe-", dir=output) as scratch:
        record["runtimeOutput"] = run([exe], cwd=Path(scratch)).stdout.strip()
    expected = ["WCRT GNU C++ runtime probe passed"]
    if file_objects:
        expected.insert(0, "WCRT GNU C++ file stream probe passed")
    if wfc_objects:
        expected.insert(-1, "WFC lexer and parser probe passed")
    if record["runtimeOutput"].splitlines() != expected:
        raise ValueError("C++ runtime shutdown check did not complete")
    record["status"] = "RuntimePass"


if __name__ == "__main__":
    main()
