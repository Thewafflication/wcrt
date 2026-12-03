"""Build and exercise the WFC command-line or runtime DLL target with GCC and WCRT."""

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
CONTROL_MODULES = ("comdlg32.ocx", "mscomct2.ocx", "mscomctl.ocx", "mswinsck.ocx")


def load_tool(name):
    spec = importlib.util.spec_from_file_location(name, TOOLS / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def target_sources(entries, plan, target, run, skip_import_libraries=False):
    commands = {Path(entry["output"]).relative_to(plan).as_posix(): entry for entry in entries}
    visited = set()
    pending = [target]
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
            if skip_import_libraries and dependency.endswith(".dll.a"):
                continue
            if dependency in commands or dependency.endswith((".a", ".dll", ".ocx")):
                pending.append(dependency)
    if not selected:
        raise ValueError(f"no WFC sources found for {target}")
    return sorted(selected, key=lambda entry: entry["output"])


def qualified_controls(directory, output, wcrt, evidence, gnu):
    receipt_path = directory / "result.json"
    receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
    if (receipt.get("status") != "RuntimePass" or receipt.get("wcrtSha256") != gnu.sha256(wcrt) or
            any(receipt.get(key) != evidence[key] for key in ("architecture", "compiler", "wfcRevision",
                                                              "wfcSubmodules"))):
        raise ValueError("shared controls require a matching WCRT component qualification")
    archives = []
    binaries = []
    for name in CONTROL_MODULES:
        record = receipt.get("components", {}).get(name, {})
        binary = directory / name
        archive = directory / f"lib{name}.a"
        if (gnu.sha256(binary) != record.get("sha256") or
                gnu.sha256(archive) != record.get("importLibrarySha256")):
            raise ValueError(f"shared control does not match its qualified binaries: {name}")
        binaries.append(binary)
        archives.append(archive)
    for binary in binaries:
        shutil.copyfile(binary, output / binary.name)
    return archives, {*binaries, *archives, receipt_path}


def build_wfc(args, work, output, run, evidence, gnu):
    gxx = args.gxx
    package = args.wcrt_build
    target = run([gxx, "-dumpmachine"]).stdout.strip()
    if target not in gnu.ARCHITECTURES:
        raise ValueError("the CLI assessment requires x86 or x64 Windows GCC")
    architecture = gnu.ARCHITECTURES[target]
    component = "runtime DLL" if args.runtime_dll else "CLI"
    evidence["scope"] = f"{architecture} GNU WFC {component} with WCRT"
    evidence["architecture"] = architecture
    builtins = Path(run([gxx, "-print-file-name=include"]).stdout.strip()).resolve(strict=True)
    cpp = builtins / "c++"
    sdk = gxx.parent.parent / "include"
    include = package / "include"
    evidence["compiler"] = run([gxx, "--version"]).stdout.strip()
    evidence["cmake"] = run(["cmake", "--version"]).stdout.splitlines()[0]
    evidence["wfcRevision"] = run(["git", "-C", args.wfc_source, "rev-parse", "HEAD"]).stdout.strip()
    evidence["wfcSubmodules"] = run(["git", "-C", args.wfc_source, "submodule", "status"]).stdout.splitlines()
    dll = package / "wcrt.dll"
    control_archives, control_inputs = [], set()
    if args.control_directory:
        control_archives, control_inputs = qualified_controls(args.control_directory, output, dll,
                                                              evidence, gnu)
        evidence["sharedControls"] = list(CONTROL_MODULES)
    plan = work / "cmake"
    gcc = gnu.target_tool(gxx, target, "gcc")
    windres = gnu.target_tool(gxx, target, "windres")
    objcopy = gnu.target_tool(gxx, target, "objcopy")
    run(["cmake", "-S", args.wfc_source, "-B", plan, "-G", "Ninja",
         "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
         "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF", f"-DCMAKE_CXX_COMPILER={gxx.as_posix()}",
         f"-DCMAKE_C_COMPILER={gcc.as_posix()}", f"-DCMAKE_RC_COMPILER={windres.as_posix()}",
         "-DWFC_BUILD_TESTS=OFF", f"-DWFC_OCX_SHARED={'ON' if control_archives else 'OFF'}"])
    database = plan / "compile_commands.json"
    database_bytes = database.read_text(encoding="utf-8")
    target_name = "wfc_runtime" if args.runtime_dll else "wfc.exe"
    entries = json.loads(database_bytes)
    sources = target_sources(entries, plan, target_name, run, skip_import_libraries=bool(control_archives))
    component_outputs = {entry["output"] for entry in sources}
    launcher_sources = [entry for entry in target_sources(entries, plan, "wfcl.exe", run)
                        if entry["output"] not in component_outputs] if args.runtime_dll else []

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
            # Establish the C linkage before the Windows SDK redeclares these APIs.
            flags += [*cpp_flags, "-include", "wchar.h", "-include", "stdlib.h"]
            if source.name == "com_automation.cpp":
                # This MinGW SDK omits const in a Windows DECIMAL declaration.
                flags.append("-fpermissive")
        else:
            flags.append("-std=gnu99")
        main = source == args.wfc_source / "src/main.cpp"
        if main:
            if args.runtime_dll:
                flags += ["-Dwfc_entry=wfc_runtime_source_entry",
                          "-Dwfc_runtime_version=wfc_runtime_source_version"]
            else:
                flags.append("-Dmain=wfc_application_main")
        if source == args.wfc_source / "src/launcher.cpp":
            flags.append("-Dmain=wfc_application_main")
        command = base + " " + subprocess.list2cmdline(
            [str(arg) for arg in [*common, *flags, *c_headers, "-c", source, "-o", obj]])
        result = run(command, cwd=Path(entry["directory"]))
        if main and args.runtime_dll:
            # The bridge supplies the public exports instead of the original directives.
            run([objcopy, "--remove-section=.drectve", obj])
        headers = set()
        for line in result.stderr.splitlines():
            if match := re.match(r"^\.+ (.+)$", line):
                header = Path(match[1]).resolve(strict=True)
                if header.is_relative_to(sdk) and (include / header.relative_to(sdk)).is_file():
                    raise ValueError(f"MinGW C header displaced WCRT header: {header}")
                headers.add(header)
        return obj, headers

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        compiled = list(pool.map(compile_source, [*sources, *launcher_sources]))
    component_objects = [obj for obj, _ in compiled[:len(sources)]]
    launcher_objects = [obj for obj, _ in compiled[len(sources):]]
    startup_c = ROOT / "src/platform/windows/startup_console.c"
    cpp_root = ROOT / "src/cpp"
    inputs = {gxx, windres, database, startup_c, cpp_root / "gnu-file-locale.h", *control_inputs,
              Path(__file__).resolve(), Path(gnu.__file__).resolve(), TOOLS / "inventory-wfc-imports.py"}

    def support_object(source, flags):
        inputs.add(source)
        obj = work / (source.stem + ".o")
        run([gxx, *common, *flags, *c_headers, "-c", source, "-o", obj])
        return obj

    math_adapter = support_object(cpp_root / "gnu-wfc-math.cpp", cpp_flags)
    import_lib = work / "libwcrt.dll.a"
    definition = package / "wcrt.def"
    tools_used = gnu.build_import_library(gxx, target, definition, import_lib, run)
    archives = [Path(run([gxx, f"-print-file-name={name}"]).stdout.strip()).resolve(strict=True)
                for name in ("libstdc++.a", "libsupc++.a", "libgcc.a", "libmingw32.a",
                             "libmingwex.a", "libssp.a", "libssp_nonshared.a")]
    group = ["-Wl,--start-group", *archives[:4], thread_archive, import_lib, *archives[4:]]
    entry = "__start" if architecture == "x86" else "_start"
    exe_flags = [f"-Wl,--entry,{entry},--subsystem,console,--gc-sections"]
    c_flags = ["-x", "c", "-std=c99"]
    loader = None
    lifetime = None
    launcher = None
    if args.runtime_dll:
        inputs.add(objcopy)
        startup = support_object(cpp_root / "gnu-dll-startup.cpp", cpp_flags)
        bridge = support_object(cpp_root / "gnu-wfc-runtime-bridge.cpp", cpp_flags)
        entry = "_wcrt_cpp_dll_entry@12" if architecture == "x86" else "wcrt_cpp_dll_entry"
        # The x64 PE linker can discard TLS data needed by the DLL loader.
        link_flags = ["-shared", f"-Wl,--entry,{entry},--wrap,atexit"]
        artifact = output / "wfcrt.dll"
        host_flags = [*c_flags, "-Dmain=wcrt_dll_client_main"]
        host_start = support_object(startup_c, host_flags)
        host_main = support_object(ROOT / "tests/cpp/wfc-dll-client.c", host_flags)
        loader = output / "wfc-dll-client.exe"
        run([gxx, "-nostdlib", *exe_flags, host_start, host_main, import_lib,
             "-lkernel32", "-o", loader])
        probe = support_object(ROOT / "tests/cpp/gnu-dll-lifetime.cpp", cpp_flags)
        lifetime = work / "gnu-dll-lifetime.dll"
        run([gxx, "-nostdlib", *link_flags, startup, probe, *group, "-lkernel32",
             "-Wl,--end-group", "-o", lifetime])
        launcher_start = support_object(startup_c, [*c_flags, "-Dmain=wcrt_wfc_main"])
        launcher_bridge = support_object(cpp_root / "gnu-wfc-startup.cpp", cpp_flags)
        launcher = output / "wfcl.exe"
        run([gxx, "-nostdlib", *exe_flags, launcher_start, launcher_bridge,
             *runtime_units, *launcher_objects, *group, "-lkernel32", "-lversion",
             "-Wl,--end-group", "-o", launcher])
    else:
        startup = support_object(startup_c, [*c_flags, "-Dmain=wcrt_wfc_main"])
        bridge = support_object(cpp_root / "gnu-wfc-startup.cpp", cpp_flags)
        link_flags = exe_flags
        artifact = output / "wfc.exe"
    run([gxx, "-nostdlib", *link_flags, "-Wl,--wrap,exp,--wrap,pow", startup, bridge, math_adapter, *runtime_units,
         *component_objects, *group, *control_archives, *(f"-l{name}" for name in WINDOWS_LIBRARIES),
         "-Wl,--end-group", "-o", artifact])
    inputs.update([*tools_used, dll, definition, *archives])
    inputs.update(Path(entry["file"]) for entry in [*sources, *launcher_sources])
    inputs.update(header for _, headers in compiled for header in headers)
    evidence["inputs"].extend({"path": str(path), "sha256": gnu.sha256(path)} for path in sorted(inputs))
    shutil.copyfile(dll, output / "wcrt.dll")
    return artifact, dll, loader, lifetime, launcher


def exercise_wfc(artifact, runtime, loader, lifetime, launcher, work, run, evidence, gnu):
    pe = load_tool("inventory-wfc-imports")
    application = pe.PeImage(artifact)
    dll = pe.PeImage(runtime)
    architecture = evidence["architecture"]
    if application.architecture != architecture or dll.architecture != architecture:
        raise ValueError(f"expected an {architecture} application and WCRT DLL")
    imports = application.imports()
    wcrt_rows = {row["symbol"] for row in imports if row["module"] == "wcrt.dll"}
    required = {"snprintf", "_localtime64_s", "__p__environ", "_dupenv_s", "_wfopen",
                "__wcrt_exp_cpp", "__wcrt_pow_cpp"}
    allowed = {f"{name}.dll" for name in WINDOWS_LIBRARIES} | {"wcrt.dll"}
    controls = set(evidence.get("sharedControls", []))
    modules = {row["module"] for row in imports}
    if not required <= wcrt_rows or not controls <= modules or modules - allowed - controls:
        raise ValueError("unexpected WFC import providers")
    if {row["module"] for row in dll.imports()} != {"kernel32.dll"}:
        raise ValueError("unexpected WCRT import providers")
    program = [artifact]
    if loader:
        entries = application.export_entries()
        exports = {name: ordinal for name, (ordinal, _) in entries.items() if not name.startswith("#")}
        if exports != {"wfc_entry": 1, "wfc_runtime_version": 2} or "atexit" in wcrt_rows:
            raise ValueError("unexpected WFC DLL exports or process-wide exit registration")
        for binary in (loader, lifetime):
            image = pe.PeImage(binary)
            if image.architecture != architecture or {row["module"] for row in image.imports()} != {
                    "wcrt.dll", "kernel32.dll"}:
                raise ValueError(f"unexpected DLL lifecycle harness imports: {binary}")
        probe = run([loader, "--check-lifetime", lifetime])
        if probe.stdout.strip() != "WCRT GNU DLL lifecycle probe passed":
            raise ValueError("GNU DLL lifecycle check did not complete")
        evidence["dllExports"] = exports
        evidence["dllSha256"] = gnu.sha256(artifact)
        evidence["loaderSha256"] = gnu.sha256(loader)
        evidence["lifetimeProbeSha256"] = gnu.sha256(lifetime)
        program = [loader, artifact]
        launcher_image = pe.PeImage(launcher)
        launcher_imports = launcher_image.imports()
        launcher_modules = {row["module"] for row in launcher_imports}
        if (launcher_image.architecture != architecture or "wcrt.dll" not in launcher_modules or
                launcher_modules - allowed):
            raise ValueError("unexpected WFC launcher imports")
        evidence["launcherImports"] = launcher_imports
        evidence["launcherSha256"] = gnu.sha256(launcher)
    else:
        evidence["executableSha256"] = gnu.sha256(artifact)
    evidence["imports"] = imports
    evidence["runtimeImports"] = dll.imports()

    source = work / "sample.bas"
    source.write_text('Attribute VB_Name = "MainModule"\nPublic Sub Main()\n'
                      '    Print CStr(6 * 7)\nEnd Sub\n', encoding="ascii")
    overflow = work / "overflow.bas"
    overflow.write_text('Attribute VB_Name = "MainModule"\nPublic Sub Main()\n'
                        '    On Error Resume Next\n    Dim value As Double\n'
                        '    value = Exp(1000)\n    Print CStr(Err.Number)\n    Err.Clear\n'
                        '    value = 10 ^ 400\n    Print CStr(Err.Number)\nEnd Sub\n', encoding="ascii")
    environment = {"WCRT_WFC_CLI_PROBE": "wcrt-env-fixture"}
    version = run([*program, "--version"]).stdout.rstrip()
    if not re.fullmatch(r"wfc \d+\.\d+\.\d+.*", version):
        raise ValueError(f"unexpected WFC version output: {version}")
    cases = [
        (["--eval", "Print CStr(6 * 7)"], "42"),
        (["--eval", 'Print Format$(#3/14/2024#, "yyyy-mm-dd")'], "2024-03-14"),
        (["--eval", 'Print Environ$("WCRT_WFC_CLI_PROBE")'], "wcrt-env-fixture"),
        (["run", source, "--interpret"], "42"),
        (["run", source], "42"),
        (["run", overflow, "--interpret"], "6\n6"),
        (["run", overflow], "6\n6"),
    ]
    for arguments, expected in cases:
        result = run([*program, *arguments], env=environment)
        if result.stdout.strip() != expected or result.stderr:
            raise ValueError(f"unexpected WFC output for {arguments[0]}: {result.stdout!r}")
    if launcher:
        for arguments, expected in [(["--version"], version), cases[0]]:
            if run([launcher, *arguments]).stdout.strip() != expected:
                raise ValueError("the WFC launcher returned unexpected output")


def exercise_package(cli, launcher, runtime, work, run, evidence, gnu):
    pe = load_tool("inventory-wfc-imports")
    cli_image = pe.PeImage(cli)
    modules = {row["module"] for row in cli_image.imports()}
    controls = evidence.get("sharedControls", [])
    permitted = {f"{name}.dll" for name in WINDOWS_LIBRARIES} | {"wcrt.dll", *controls}
    if (cli_image.architecture != evidence["architecture"] or "wcrt.dll" not in modules or
            modules - permitted):
        raise ValueError("the packaging test requires a matching WCRT-backed WFC CLI")
    distribution = work / "distribution"
    distribution.mkdir()
    dist = work / "package"
    dist.mkdir()
    for path in (cli, launcher, runtime, launcher.parent / "wcrt.dll",
                 *(launcher.parent / name for name in controls)):
        shutil.copyfile(path, distribution / ("wfc.exe" if path == cli else path.name))
    shutil.copyfile(launcher.parent / "wcrt.dll", dist / "wcrt.dll")
    project = work / "project"
    project.mkdir()
    source = project / "sample.bas"
    shutil.copyfile(work / "sample.bas", source)
    packaged = dist / "packaged.exe"
    run([distribution / "wfc.exe", "build", source, "-o", packaged, "--target", "host",
         "--native", "--link", "dynamic", "--bundle"], cwd=project)
    image = pe.PeImage(packaged)
    if (image.architecture != evidence["architecture"] or
            image.imports() != evidence["launcherImports"]):
        raise ValueError("packaging changed the launcher import contract")
    bundled = {"wfcrt.dll": gnu.sha256(runtime)}
    bundled.update({name: gnu.sha256(launcher.parent / name) for name in controls})
    if any(gnu.sha256(dist / name) != sha256 for name, sha256 in bundled.items()):
        raise ValueError("the packager did not copy the qualified runtime and controls")
    result = run([packaged], cwd=project)
    if result.stdout.strip() != "42" or result.stderr:
        raise ValueError("the dynamically packaged BASIC program did not complete")
    evidence["packagingCliSha256"] = gnu.sha256(cli)
    evidence["packagedExecutableSha256"] = gnu.sha256(packaged)
    evidence["bundledModules"] = bundled


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("gxx", "wfc-source", "wcrt-build", "winpthreads-source", "libstdcxx-source"):
        parser.add_argument(f"--{name}", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-wfc-cli")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--runtime-dll", action="store_true", help="build and load the WFC runtime DLL")
    parser.add_argument("--package-with", type=Path, help="use a matching WFC CLI to test dynamic packaging")
    parser.add_argument("--control-directory", type=Path, help="use the qualified shared WFC control builds")
    args = parser.parse_args()
    if not 1 <= args.jobs <= 16:
        parser.error("--jobs must be from 1 to 16")
    if args.package_with and not args.runtime_dll:
        parser.error("--package-with requires --runtime-dll")
    if args.package_with:
        args.package_with = args.package_with.resolve(strict=True)
    if args.control_directory:
        args.control_directory = args.control_directory.resolve(strict=True)
    output = args.output.resolve()
    input_names = ("gxx", "wfc_source", "wcrt_build", "winpthreads_source", "libstdcxx_source")
    for name in input_names:
        setattr(args, name, getattr(args, name).resolve(strict=True))
    if output in {args.wfc_source, args.wcrt_build, args.control_directory}:
        parser.error("--output must differ from the WFC checkout and input packages")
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

            artifact, runtime, loader, lifetime, launcher = build_wfc(args, work, output, run, evidence, gnu)
            exercise_wfc(artifact, runtime, loader, lifetime, launcher, work, run, evidence, gnu)
            if args.package_with:
                exercise_package(args.package_with, launcher, artifact, work, run, evidence, gnu)
            evidence["status"] = "RuntimePass"
    except Exception as error:
        evidence["error"] = str(error)
        raise
    finally:
        (output / "result.json").write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    print(f"{evidence['status']}: {output / 'result.json'}")


if __name__ == "__main__":
    main()
