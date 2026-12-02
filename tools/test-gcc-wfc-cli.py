"""Build and exercise the WFC command-line target with GCC and WCRT."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools"
WINDOWS_LIBRARIES = (
    "odbc32", "kernel32", "user32", "gdi32", "winspool", "shell32", "ole32", "oleaut32",
    "uuid", "comdlg32", "comctl32", "advapi32", "ws2_32", "uxtheme", "version", "dbghelp",
)


def load_tool(name):
    spec = importlib.util.spec_from_file_location(name, TOOLS / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def cli_sources(entries, plan, run):
    commands = {Path(entry["output"]).relative_to(plan).as_posix(): entry for entry in entries}
    visited = set()
    pending = ["wfc.exe"]
    selected = []
    while pending:
        artifact = pending.pop()
        if artifact in visited:
            continue
        visited.add(artifact)
        if artifact in commands:
            selected.append(commands[artifact])
            continue
        query = run(["ninja", "-t", "query", artifact], cwd=plan).stdout
        inputs = query.partition("  outputs:")[0].splitlines()[2:]
        for line in inputs:
            dependency = line.strip()
            if dependency.startswith("||"):
                continue
            dependency = dependency.lstrip("| ").replace("\\", "/")
            if dependency in commands or dependency.endswith(".a"):
                pending.append(dependency)
    if not any(Path(entry["file"]).name == "main.cpp" for entry in selected):
        raise ValueError("the WFC CLI entry source is missing from the Ninja graph")
    return sorted(selected, key=lambda entry: entry["output"])


def build_cli(args, work, output, run, evidence, gnu):
    gxx = args.gxx
    package = args.wcrt_build
    target = run([gxx, "-dumpmachine"]).stdout.strip()
    if target not in gnu.ARCHITECTURES:
        raise ValueError("the CLI assessment requires x86 or x64 Windows GCC")
    architecture = gnu.ARCHITECTURES[target]
    evidence["scope"] = f"{architecture} GNU WFC CLI with WCRT"
    evidence["architecture"] = architecture
    builtins = Path(run([gxx, "-print-file-name=include"]).stdout.strip()).resolve(strict=True)
    cpp = builtins / "c++"
    sdk = gxx.parent.parent / "include"
    include = package / "include"
    evidence["compiler"] = run([gxx, "--version"]).stdout.strip()
    evidence["cmake"] = run(["cmake", "--version"]).stdout.splitlines()[0]
    evidence["wfcRevision"] = run(["git", "-C", args.wfc_source, "rev-parse", "HEAD"]).stdout.strip()
    evidence["wfcSubmodules"] = run(["git", "-C", args.wfc_source, "submodule", "status"]).stdout.splitlines()
    plan = work / "cmake"
    gcc = gnu.target_tool(gxx, target, "gcc")
    windres = gnu.target_tool(gxx, target, "windres")
    run(["cmake", "-S", args.wfc_source, "-B", plan, "-G", "Ninja",
         "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
         "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF", f"-DCMAKE_CXX_COMPILER={gxx.as_posix()}",
         f"-DCMAKE_C_COMPILER={gcc.as_posix()}", f"-DCMAKE_RC_COMPILER={windres.as_posix()}",
         "-DWFC_BUILD_TESTS=OFF", "-DWFC_OCX_SHARED=OFF"])
    database = plan / "compile_commands.json"
    database_bytes = database.read_text(encoding="utf-8")
    sources = cli_sources(json.loads(database_bytes), plan, run)

    support = work / "support"
    support.mkdir()
    thread_archive, thread_headers = gnu.build_winpthreads(
        args.winpthreads_source, include, support, gxx, target, run, evidence)
    common = ["-mlong-double-64", "-fno-builtin", "-DWCRT_DLL=1", "-DWCRT_GNU_CPP=1",
              "-DWCRT_POSIX=1", "-D_MODE_T_=1", "-nostdinc"]
    c_headers = ["-isystem", include, "-isystem", builtins]
    cpp_headers = []
    for directory in (cpp, gnu.cpp_target_headers(cpp, target), cpp / "backward", thread_headers):
        cpp_headers += ["-isystem", directory]
    cpp_flags = ["-std=c++20", "-nostdinc++", *cpp_headers, *gnu.file_abi_flags()]
    runtime_units = gnu.build_file_support(args.libstdcxx_source, support,
                                           [gxx, *common, *cpp_flags, *c_headers], run, evidence)

    def compile_source(entry):
        source = Path(entry["file"]).resolve(strict=True)
        obj = work / Path(entry["output"]).relative_to(plan)
        obj.parent.mkdir(parents=True, exist_ok=True)
        if source.suffix == ".rc":
            run([windres, "--input", source, "--output", obj, "--output-format=coff"],
                cwd=plan)
            return obj, set()
        base, separator, suffix = entry["command"].rpartition(" -o ")
        if not separator or " -c " not in suffix:
            raise ValueError(f"unrecognized CMake compilation command for {source}")
        flags = ["-O0", "-ffunction-sections", "-fdata-sections", "-D_WINT_T=1",
                 "-idirafter", sdk, "-include", "stdint.h", "-H", "-Wno-error"]
        if architecture == "x86":
            # The x86 compiler defaults to XP, but WFC uses Windows 10 DPI APIs.
            flags.append("-D_WIN32_WINNT=0x0a00")
        if source.suffix == ".cpp":
            flags += [*cpp_flags, "-include", "wchar.h"]
            if source.name == "com_automation.cpp":
                # This MinGW SDK omits const in a Windows DECIMAL declaration.
                flags.append("-fpermissive")
        else:
            flags.append("-std=gnu99")
        if source == args.wfc_source / "src/main.cpp":
            flags.append("-Dmain=wfc_application_main")
        command = base + " " + subprocess.list2cmdline(
            [str(arg) for arg in [*common, *flags, *c_headers, "-c", source, "-o", obj]])
        result = run(command, cwd=Path(entry["directory"]))
        headers = set()
        for line in result.stderr.splitlines():
            if match := re.match(r"^\.+ (.+)$", line):
                header = Path(match[1]).resolve(strict=True)
                if header.is_relative_to(sdk) and (include / header.relative_to(sdk)).is_file():
                    raise ValueError(f"MinGW C header displaced WCRT header: {header}")
                headers.add(header)
        return obj, headers

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        compiled = list(pool.map(compile_source, sources))
    startup_c = ROOT / "src/platform/windows/startup_console.c"
    startup_cpp = ROOT / "src/cpp/gnu-wfc-startup.cpp"
    startup = work / "startup.o"
    bridge = work / "wfc-startup.o"
    run([gxx, "-x", "c", "-std=c99", *common, *c_headers, "-Dmain=wcrt_wfc_main",
         "-c", startup_c, "-o", startup])
    run([gxx, *common, *cpp_flags, *c_headers, "-c", startup_cpp, "-o", bridge])
    import_lib = work / "libwcrt.dll.a"
    dll = package / "wcrt.dll"
    definition = package / "wcrt.def"
    tools_used = gnu.build_import_library(gxx, target, definition, import_lib, run)
    archives = [Path(run([gxx, f"-print-file-name={name}"]).stdout.strip()).resolve(strict=True)
                for name in ("libstdc++.a", "libsupc++.a", "libgcc.a", "libmingw32.a",
                             "libmingwex.a", "libssp.a", "libssp_nonshared.a")]
    exe = output / "wfc.exe"
    entry = "__start" if architecture == "x86" else "_start"
    run([gxx, "-nostdlib", f"-Wl,--entry,{entry},--subsystem,console,--gc-sections", startup, bridge,
         *runtime_units, *(obj for obj, _ in compiled), "-Wl,--start-group", *archives[:4],
         thread_archive, import_lib, *archives[4:], *(f"-l{name}" for name in WINDOWS_LIBRARIES),
         "-Wl,--end-group", "-o", exe])
    inputs = {gxx, windres, *tools_used, dll, definition, database, startup_c, startup_cpp, *archives,
              Path(__file__).resolve(), Path(gnu.__file__).resolve(), TOOLS / "inventory-wfc-imports.py"}
    inputs.update(Path(entry["file"]) for entry in sources)
    inputs.update(header for _, headers in compiled for header in headers)
    evidence["inputs"].extend({"path": str(path), "sha256": gnu.sha256(path)} for path in sorted(inputs))
    shutil.copyfile(dll, output / "wcrt.dll")
    return exe, dll


def exercise_cli(exe, runtime, work, run, evidence, gnu):
    pe = load_tool("inventory-wfc-imports")
    application = pe.PeImage(exe)
    dll = pe.PeImage(runtime)
    architecture = evidence["architecture"]
    if application.architecture != architecture or dll.architecture != architecture:
        raise ValueError(f"expected an {architecture} application and WCRT DLL")
    imports = application.imports()
    wcrt_rows = {row["symbol"] for row in imports if row["module"] == "wcrt.dll"}
    required = {"snprintf", "_localtime64_s", "__p__environ", "_dupenv_s", "_wfopen"}
    allowed = {f"{name}.dll" for name in WINDOWS_LIBRARIES} | {"wcrt.dll"}
    if not required <= wcrt_rows or {row["module"] for row in imports} - allowed:
        raise ValueError("unexpected WFC import providers")
    if {row["module"] for row in dll.imports()} != {"kernel32.dll"}:
        raise ValueError("unexpected WCRT import providers")
    evidence["executableSha256"] = gnu.sha256(exe)
    evidence["imports"] = imports
    evidence["runtimeImports"] = dll.imports()

    source = work / "sample.bas"
    source.write_text('Attribute VB_Name = "MainModule"\nPublic Sub Main()\n'
                      '    Print CStr(6 * 7)\nEnd Sub\n', encoding="ascii")
    environment = {"WCRT_WFC_CLI_PROBE": "wcrt-env-fixture"}
    version = run([exe, "--version"]).stdout.rstrip()
    if not re.fullmatch(r"wfc \d+\.\d+\.\d+.*", version):
        raise ValueError(f"unexpected WFC version output: {version}")
    cases = [
        (["--eval", "Print CStr(6 * 7)"], "42"),
        (["--eval", 'Print Format$(#3/14/2024#, "yyyy-mm-dd")'], "2024-03-14"),
        (["--eval", 'Print Environ$("WCRT_WFC_CLI_PROBE")'], "wcrt-env-fixture"),
        (["run", source, "--interpret"], "42"),
        (["run", source], "42"),
    ]
    for arguments, expected in cases:
        result = run([exe, *arguments], env=environment)
        if result.stdout.strip() != expected or result.stderr:
            raise ValueError(f"unexpected WFC output for {arguments[0]}: {result.stdout!r}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("gxx", "wfc-source", "wcrt-build", "winpthreads-source", "libstdcxx-source"):
        parser.add_argument(f"--{name}", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-wfc-cli")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if not 1 <= args.jobs <= 16:
        parser.error("--jobs must be from 1 to 16")
    output = args.output.resolve()
    input_names = ("gxx", "wfc_source", "wcrt_build", "winpthreads_source", "libstdcxx_source")
    for name in input_names:
        setattr(args, name, getattr(args, name).resolve(strict=True))
    if output in {args.wfc_source, args.wcrt_build}:
        parser.error("--output must differ from the WFC checkout and WCRT package")
    output.mkdir(parents=True, exist_ok=True)
    base_env = {**os.environ, "PATH": str(args.gxx.parent) + os.pathsep + os.environ["PATH"]}
    evidence = {"scope": "GNU WFC CLI with WCRT", "status": "Fail", "inputs": [], "commands": []}
    gnu = load_tool("test-gcc-stdlib-headers")
    try:
        with tempfile.TemporaryDirectory(prefix="assessment-", dir=output) as folder:
            work = Path(folder)

            def run(command, cwd=work, env=None):
                arguments = command if isinstance(command, str) else [str(arg) for arg in command]
                result = subprocess.run(arguments, cwd=cwd, env={**base_env, **(env or {})},
                                        capture_output=True, text=True, errors="replace", timeout=960)
                diagnostics = "\n".join(line for line in result.stderr.splitlines()
                                        if not re.match(r"^\.+ ", line))
                evidence["commands"].append({"arguments": arguments, "cwd": str(cwd),
                                             "exitCode": result.returncode, "stdout": result.stdout,
                                             "stderr": diagnostics[:12000]})
                if result.returncode:
                    raise RuntimeError(f"command exited {result.returncode}: {arguments}\n{diagnostics[:4000]}")
                return result

            exe, runtime = build_cli(args, work, output, run, evidence, gnu)
            exercise_cli(exe, runtime, work, run, evidence, gnu)
            evidence["status"] = "RuntimePass"
    except Exception as error:
        evidence["error"] = str(error)
        raise
    finally:
        (output / "result.json").write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    print(f"{evidence['status']}: {output / 'result.json'}")


if __name__ == "__main__":
    main()
