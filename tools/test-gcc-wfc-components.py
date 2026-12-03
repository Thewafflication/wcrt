"""Build and load WFC's shared controls, ADODB and VB runtime with GCC and WCRT."""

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
COMPONENTS = {
    "mscomctl.ocx": ("wfc_mscomctl", "lib/wfc-mscomctl/src/wfcmscomctl.def"),
    "mscomct2.ocx": ("wfc_mscomctl2", "lib/wfc-mscomctl2/src/wfcmscomctl2.def"),
    "comdlg32.ocx": ("wfc_comdlg32", "lib/wfc-comdlg32/src/wfccomdlg32.def"),
    "mswinsck.ocx": ("wfc_mswinsck", "lib/wfc-mswinsck/src/wfcmswinsck.def"),
    "msado15.dll": ("wfc_adodb_dll", "lib/wfc-adodb/src/adodb.def"),
    "msvbvm60.dll": ("wfc_vbrun", "lib/wfc-vbrun/src/wfcvbrun.def"),
}
WINDOWS_LIBRARIES = ("kernel32", "user32", "advapi32", "gdi32", "ole32", "oleaut32",
                     "uuid", "rpcrt4", "odbc32")


def name_ordinals(image):
    return {name: ordinal for name, (ordinal, _) in image.export_entries().items()
            if not name.startswith("#")}


def prepare_definition(source, output, reference):
    lines = []
    required = {}
    in_exports = False
    for line in source.read_text(encoding="utf-8-sig").splitlines():
        fields = line.partition(";")[0].strip()
        if in_exports and fields:
            name = re.split(r"[=\s]", fields, maxsplit=1)[0]
            marker = re.search(r"\s@(\d+)\b", fields)
            ordinal = int(marker[1]) if marker else None
            if ordinal is None and name.startswith("Dll"):
                if name not in reference:
                    raise ValueError(f"missing reference COM export {name} for {source}")
                ordinal = reference[name]
                line = line.replace(name, f"{name} @{ordinal}", 1)
            required[name] = ordinal
        if fields.upper() == "EXPORTS":
            in_exports = True
        lines.append(line)
    if not required:
        raise ValueError(f"no exports found in {source}")
    output.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return required


def build_components(args, work, run, report, cli, gnu, pe):
    gxx = args.gxx
    target = run([gxx, "-dumpmachine"]).stdout.strip()
    if target not in gnu.ARCHITECTURES:
        raise ValueError("expected x86 or x64 Windows GCC")
    architecture = gnu.ARCHITECTURES[target]
    dll = args.wcrt_build / "wcrt.dll"
    library = pe.PeImage(dll)
    if library.architecture != architecture or {row["module"] for row in library.imports()} != {"kernel32.dll"}:
        raise ValueError("unexpected WCRT architecture or import providers")
    report["architecture"] = architecture
    report["compiler"] = run([gxx, "--version"]).stdout.strip()
    report["wfcRevision"] = run(["git", "-C", args.wfc_source, "rev-parse", "HEAD"]).stdout.strip()
    report["wcrtSha256"] = gnu.sha256(dll)
    report["wfcSubmodules"] = run(["git", "-C", args.wfc_source, "submodule", "status"]).stdout.splitlines()
    gnu_builtin = Path(run([gxx, "-print-file-name=include"]).stdout.strip()).resolve(strict=True)
    cpp = gnu_builtin / "c++"
    sdk = gxx.parent.parent / "include"
    include = args.wcrt_build / "include"
    gcc = gnu.target_tool(gxx, target, "gcc")
    windres = gnu.target_tool(gxx, target, "windres")
    plan = work / "cmake"
    run(["cmake", "-S", args.wfc_source, "-B", plan, "-G", "Ninja",
         "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
         "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF", f"-DCMAKE_CXX_COMPILER={gxx.as_posix()}",
         f"-DCMAKE_C_COMPILER={gcc.as_posix()}", f"-DCMAKE_RC_COMPILER={windres.as_posix()}",
         "-DWFC_BUILD_TESTS=OFF", "-DWFC_OCX_SHARED=ON"])
    database = plan / "compile_commands.json"
    entries = json.loads(database.read_text(encoding="utf-8"))
    selected = {name: cli.target_sources(entries, plan, COMPONENTS[name][0], run) for name in args.only}
    generated_inputs = set()
    if "msado15.dll" in selected:
        adodb_plan = plan / "lib/wfc-adodb"
        midl_plan = run(["ninja", "-t", "commands", "lib/wfc-adodb/adodb_i.c"], cwd=plan)
        midl_command = midl_plan.stdout.splitlines()[-1]
        midl_env = "win32" if architecture == "x86" else "x64"
        midl_command, count = re.subn(r"(?i)( /env )\w+",
                                     lambda match: match[1] + midl_env, midl_command)
        if count != 1 or " /tlb " not in midl_command:
            raise ValueError("ADODB build did not provide a MIDL type-library command")
        run(midl_command, cwd=plan)
        generated_inputs.update({args.wfc_source / "lib/wfc-adodb/src/adodb.idl", adodb_plan / "adodb.tlb"})
    source_entries = {entry["output"]: entry for units in selected.values() for entry in units}
    support = work / "support"
    support.mkdir()
    thread_archive, thread_headers = gnu.build_winpthreads(
        args.winpthreads_source, include, support, gxx, target, run, report)
    common = ["-mlong-double-64", "-fno-builtin", "-DWCRT_DLL=1", "-DWCRT_GNU_CPP=1",
              "-DWCRT_POSIX=1", "-D_MODE_T_=1", "-nostdinc"]
    c_headers = ["-isystem", include, "-isystem", gnu_builtin]
    cpp_flags = ["-std=c++20", "-nostdinc++", *gnu.file_abi_flags()]
    for directory in (cpp, gnu.cpp_target_headers(cpp, target), cpp / "backward", thread_headers):
        cpp_flags += ["-isystem", directory]
    stream_units = gnu.build_file_support(args.libstdcxx_source, support,
                                          [gxx, *common, *cpp_flags, *c_headers], run, report)
    input_paths = {Path(__file__), Path(cli.__file__), Path(gnu.__file__), Path(pe.__file__),
                   gxx, windres, dll, database, *generated_inputs}

    def compile_source(entry):
        source = Path(entry["file"]).resolve(strict=True)
        obj = work / Path(entry["output"]).relative_to(plan)
        obj.parent.mkdir(parents=True, exist_ok=True)
        if source.suffix == ".rc":
            run([windres, "--input", source, "--output", obj, "--output-format=coff"], cwd=plan)
            return obj, {source}
        base, separator, suffix = entry["command"].rpartition(" -o ")
        if not separator or " -c " not in suffix:
            raise ValueError(f"unrecognized CMake compilation command for {source}")
        flags = ["-O0", "-D_WINT_T=1", "-idirafter", sdk, "-include", "stdint.h", "-H", "-Wno-error"]
        if architecture == "x86":
            flags.append("-D_WIN32_WINNT=0x0a00")
        if source.suffix == ".cpp":
            # Establish the C linkage before the Windows SDK redeclares these APIs.
            flags += [*cpp_flags, "-include", "wchar.h", "-include", "stdlib.h"]
            if source == args.wfc_source / "lib/wfc-adodb/src/registration.cpp":
                flags += ["-include", ROOT / "tests/cpp/wfc-mingw-oleauto.h"]
            # The MinGW SDK uses non-const parameters for some read-only COM inputs.
            if (source == args.wfc_source / "lib/wfc-mscomctl/src/registration.cpp" or
                    source.stem in {"helpers_scalars", "helpers_foreach", "helpers_settings", "helpers_regcall"}):
                flags.append("-fpermissive")
        else:
            flags.append("-std=gnu99")
        command = base + " " + subprocess.list2cmdline(
            [str(v) for v in [*common, *flags, *c_headers, "-c", source, "-o", obj]])
        response = run(command, cwd=plan)
        dependencies = {source}
        for line in response.stderr.splitlines():
            if match := re.match(r"^\.+ (.+)$", line):
                header = Path(match[1]).resolve(strict=True)
                if header.is_relative_to(sdk) and (include / header.relative_to(sdk)).is_file():
                    raise ValueError(f"MinGW C header displaced WCRT header: {header}")
                dependencies.add(header)
        return obj, dependencies

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        built = list(pool.map(compile_source, source_entries.values()))
    by_output = dict(zip(source_entries, built))
    input_paths.update(path for _, paths in built for path in paths)
    definition = args.wcrt_build / "wcrt.def"
    import_lib = work / "libwcrt.dll.a"
    input_paths.update([definition, *gnu.build_import_library(gxx, target, definition, import_lib, run)])
    archives = [Path(run([gxx, f"-print-file-name={name}"]).stdout.strip()).resolve(strict=True)
                for name in ("libstdc++.a", "libsupc++.a", "libgcc.a", "libmingw32.a",
                             "libmingwex.a", "libssp.a", "libssp_nonshared.a")]
    input_paths.update(archives)
    group = ["-Wl,--start-group", *archives[:4], thread_archive, import_lib, *archives[4:],
             *(f"-l{name}" for name in WINDOWS_LIBRARIES), "-Wl,--end-group"]

    def support_object(source, name, flags):
        input_paths.add(source)
        obj = work / f"{name}.o"
        run([gxx, *common, *flags, *c_headers, "-c", source, "-o", obj])
        return obj

    c_flags = ["-x", "c", "-std=c99", "-Dmain=wcrt_component_client_main"]
    host_start = support_object(ROOT / "src/platform/windows/startup_console.c", "host-start", c_flags)
    host_main = support_object(ROOT / "tests/cpp/wfc-component-client.c", "host-main",
                               [*c_flags, "-D_WINT_T=1", "-idirafter", sdk])
    exe_entry = "__start" if architecture == "x86" else "_start"
    loader = work / "component-client.exe"
    run([gxx, "-nostdlib", f"-Wl,--entry,{exe_entry},--subsystem,console",
         host_start, host_main, import_lib, "-lkernel32", "-lole32", "-loleaut32", "-luuid", "-o", loader])
    loader_image = pe.PeImage(loader)
    if {row["module"] for row in loader_image.imports()} != {
            "wcrt.dll", "kernel32.dll", "ole32.dll", "oleaut32.dll"}:
        raise ValueError("unexpected WFC component loader imports")
    shutil.copyfile(dll, work / "wcrt.dll")
    dll_entry = "_wcrt_cpp_dll_entry@12" if architecture == "x86" else "wcrt_cpp_dll_entry"
    allowed = {f"{name}.dll" for name in WINDOWS_LIBRARIES} | {"wcrt.dll"}
    module_start = ROOT / "src/cpp/gnu-dll-startup.cpp"
    start = support_object(module_start, "dll-start", cpp_flags)
    artifacts = []
    for name, units in selected.items():
        vb = name == "msvbvm60.dll"
        startup = support_object(module_start, "vb-start", [*cpp_flags, "-DWCRT_GNU_USER_DLLMAIN=1"]) if vb else start
        reference_path = args.reference_directory / name
        original = pe.PeImage(reference_path)
        if original.architecture != architecture:
            raise ValueError(f"wrong reference architecture for {name}")
        reference = name_ordinals(original)
        input_paths.add(reference_path)
        source_def = args.wfc_source / COMPONENTS[name][1]
        input_paths.add(source_def)
        local_def = work / source_def.name
        required = prepare_definition(source_def, local_def, reference)
        artifact = work / name
        component_import_library = work / f"lib{name}.a"
        objects = [by_output[entry["output"]][0] for entry in units]
        run([gxx, "-shared", "-nostdlib", f"-Wl,--entry,{dll_entry},--wrap,atexit",
             "-Xlinker", "--out-implib", "-Xlinker", component_import_library,
             startup, *stream_units, *objects, local_def, *group, "-o", artifact])
        image = pe.PeImage(artifact)
        exports = name_ordinals(image)
        imports = image.imports()
        modules = {row["module"] for row in imports}
        if image.architecture != architecture or "wcrt.dll" not in modules or modules - allowed:
            raise ValueError(f"unexpected import providers for {name}")
        if any(key not in exports or (ordinal is not None and exports[key] != ordinal)
               for key, ordinal in required.items()):
            raise ValueError(f"incorrect export ABI for {name}")
        if any(row["module"] == "wcrt.dll" and row["symbol"] == "atexit" for row in imports):
            raise ValueError(f"process-wide exit registration in {name}")
        result = run([loader, name, artifact])
        expected = "WFC VB runtime BSTR probe passed" if vb else "WFC COM component loader probe passed"
        if result.stdout.strip() != expected:
            raise ValueError(f"the loader probe did not complete for {name}")
        report["components"][name] = {"sha256": gnu.sha256(artifact), "imports": imports,
                                     "exports": exports, "output": expected,
                                     "importLibrarySha256": gnu.sha256(component_import_library)}
        artifacts.extend([artifact, component_import_library])
    report["inputs"].extend({"path": str(path), "sha256": gnu.sha256(path)} for path in sorted(input_paths))
    for artifact in [work / "wcrt.dll", *artifacts]:
        artifact.replace(args.output / artifact.name)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__,
        epilog="Run from a Visual Studio developer prompt when including ADODB so SDK MIDL can find cl.exe.")
    for name in ("gxx", "wfc-source", "wcrt-build", "winpthreads-source", "libstdcxx-source", "output"):
        parser.add_argument(f"--{name}", type=Path, required=True)
    parser.add_argument("--reference-directory", type=Path, required=True,
                        help="match COM export ordinals to this WFC build")
    parser.add_argument("--only", action="append", choices=COMPONENTS)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    args.only = tuple(dict.fromkeys(args.only or COMPONENTS))
    if not 1 <= args.jobs <= 16:
        parser.error("--jobs must be from 1 to 16")
    for name, value in vars(args).items():
        if isinstance(value, Path):
            setattr(args, name, value.resolve(strict=name != "output"))
    if args.output in {args.wfc_source, args.wcrt_build, args.reference_directory}:
        parser.error("--output must differ from all input directories")
    args.output.mkdir(parents=True, exist_ok=True)
    env = {**os.environ, "PATH": str(args.gxx.parent) + os.pathsep + os.environ["PATH"]}
    path = ROOT / "tools/test-gcc-wfc-cli.py"
    spec = importlib.util.spec_from_file_location("wfc_cli", path)
    cli = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(cli)
    report = {"status": "Fail", "inputs": [], "commands": [], "components": {}}
    try:
        with tempfile.TemporaryDirectory(prefix="assessment-", dir=args.output) as folder:
            work = Path(folder)

            def run(command, cwd=work):
                command = command if isinstance(command, str) else [str(part) for part in command]
                result = subprocess.run(command, cwd=cwd, env=env, capture_output=True,
                                        text=True, errors="replace", timeout=480)
                diagnostics = "\n".join(line for line in result.stderr.splitlines() if not line.startswith("."))
                report["commands"].append({"arguments": command, "cwd": str(cwd), "exitCode": result.returncode,
                                           "stdout": result.stdout, "stderr": diagnostics[:12000]})
                if result.returncode:
                    raise RuntimeError(f"command exited {result.returncode}: {diagnostics[:4000]}")
                return result

            build_components(args, work, run, report, cli, cli.load_tool("test-gcc-stdlib-headers"),
                             cli.load_tool("inventory-wfc-imports"))
            report["status"] = "RuntimePass"
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        (args.output / "result.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{report['status']}: {args.output / 'result.json'}")


if __name__ == "__main__":
    main()
