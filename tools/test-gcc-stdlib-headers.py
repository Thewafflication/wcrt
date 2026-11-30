"""Compile the C++20 string/vector/exception probe with isolated WCRT headers.

This is a compile-only gate. It does not link or execute libstdc++, nor qualify
GNU startup, allocation operators, exception machinery, or prebuilt libraries.
"""

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gxx", required=True, type=Path)
    parser.add_argument("--wcrt-include", required=True, type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "output/gcc-stdlib-headers")
    args = parser.parse_args()
    gxx = args.gxx.resolve(strict=True)
    include = args.wcrt_include.resolve(strict=True)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    record = {"scope": "C++20 standard-library header compilation only; no linking or execution",
              "status": "Fail", "commands": []}

    def run(command):
        result = subprocess.run([str(arg) for arg in command], cwd=output, capture_output=True,
                                text=True, timeout=120, check=False)
        record["commands"].append({"arguments": [str(arg) for arg in command],
                                   "exitCode": result.returncode,
                                   "stdout": result.stdout, "stderr": result.stderr})
        if result.returncode:
            raise RuntimeError(f"command failed: {command[0]}\n{result.stderr}")
        return result

    try:
        target = run([gxx, "-dumpmachine"]).stdout.strip()
        if target != "x86_64-w64-mingw32":
            raise ValueError("this assessment requires x86_64-w64-mingw32 GCC")
        builtins = Path(run([gxx, "-print-file-name=include"]).stdout.strip()).resolve(strict=True)
        cpp = builtins / "c++"
        for header in (include / "stdlib.h", cpp / "string", cpp / target / "bits/c++config.h"):
            if not header.is_file():
                raise ValueError(f"required header is unavailable: {header}")
        nm = gxx.parent / "nm.exe"
        source = ROOT / "tests/cpp/standard-library-probe.cpp"
        record["compiler"] = {"path": str(gxx), "sha256": sha256(gxx), "target": target,
                              "version": run([gxx, "--version"]).stdout.strip()}
        record["inputs"] = [{"path": str(path), "sha256": sha256(path)}
                            for path in (source, Path(__file__).resolve(), nm)]
        obj = output / "standard-library-probe.o"
        command = [gxx, "-std=c++20", "-mlong-double-64", "-fno-builtin", "-DWCRT_DLL=1",
                   "-Wall", "-Wextra", "-Werror", "-nostdinc", "-nostdinc++"]
        # libstdc++ uses include_next: its wrappers must precede WCRT's C
        # headers. No MinGW C runtime headers belong in this search path.
        for directory in (cpp, cpp / target, cpp / "backward", include, builtins):
            command += ["-isystem", directory]
        result = run(command + ["-H", "-c", source, "-o", obj])
        dependencies = set()
        for line in result.stderr.splitlines():
            match = re.match(r"^\.+ (.+)$", line)
            if match:
                header = Path(match.group(1)).resolve(strict=True)
                if not header.is_relative_to(include) and not header.is_relative_to(builtins):
                    raise ValueError(f"header escaped the isolated search roots: {header}")
                dependencies.add(header)
        if include / "stdlib.h" not in dependencies or not any(path.is_relative_to(cpp) for path in dependencies):
            raise ValueError("probe did not include both WCRT and the C++ standard-library headers")
        record["headers"] = [{"path": str(path), "sha256": sha256(path)}
                             for path in sorted(dependencies)]
        record["objectSha256"] = sha256(obj)
        record["undefinedSymbols"] = run([nm, "--undefined-only", "--format=posix", obj]).stdout.splitlines()
        record["status"] = "HeaderCompilePass"
    except Exception as error:
        record["error"] = str(error)
        raise
    finally:
        (output / "result.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print(f"C++20 header compilation passed; runtime unqualified: {output / 'result.json'}")


if __name__ == "__main__":
    main()
