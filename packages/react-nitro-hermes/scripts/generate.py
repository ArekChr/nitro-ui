#!/usr/bin/env python3
"""Regenerate SwiftPM's source list and build inputs from the pinned Hermes CMake build."""

import json
import os
from pathlib import Path
import shlex
import subprocess

PACKAGE = Path(__file__).resolve().parents[1]
SOURCE = PACKAGE / "hermes"
BUILD = PACKAGE / ".build/hermes-cmake"
GENERATED = PACKAGE / "Generated"


def run(*args):
    return subprocess.check_output([str(arg) for arg in args], text=True)


def write_if_changed(destination, content):
    content = "\n".join(line.rstrip() for line in content.splitlines()) + "\n"
    destination.parent.mkdir(parents=True, exist_ok=True)
    if not destination.exists() or destination.read_text() != content:
        destination.write_text(content)


def main():
    version = json.loads((SOURCE / "npm/hermes-compiler/package.json").read_text())["version"]
    subprocess.run([
        "cmake", "-S", str(SOURCE), "-B", str(BUILD), "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release", "-DHERMES_APPLE_TARGET_PLATFORM=macosx",
        "-DHERMES_ENABLE_TEST_SUITE=OFF", "-DHERMES_ENABLE_INTL=ON",
        "-DHERMES_ALLOW_BOOST_CONTEXT=0", "-DHERMES_ENABLE_DEBUGGER=OFF",
        "-DHERMES_SLOW_DEBUG=OFF", f"-DHERMES_RELEASE_VERSION={version}",
    ], check=True)
    subprocess.run([
        "cmake", "--build", str(BUILD), "--target", "InternalBytecodeInclude",
        "ExtensionsBytecodeInclude", "--parallel", "10",
    ], check=True)

    # Select exactly the object files in the full runtime archive, plus JSI.
    query = run("ninja", "-C", BUILD, "-t", "query", "lib/libhermesvm_a.a")
    objects = {line.strip() for line in query.splitlines() if line.strip().endswith(".o")}
    targets = {}
    for command in json.loads((BUILD / "compile_commands.json").read_text()):
        args = shlex.split(command["command"])
        source = Path(command["file"]).resolve()
        output = args[args.index("-o") + 1]
        is_jsi = source == SOURCE / "API/jsi/jsi/jsi.cpp"
        if output not in objects and not is_jsi:
            continue

        if is_jsi:
            name = "HermesJSI"
        elif "hermesapi_obj.dir" in output:
            name = "Hermes"
        elif "LLVHSupport_obj.dir" in output:
            name = "HermesLLVH"
        elif "dtoa_obj.dir" in output:
            name = "HermesDTOA"
        elif "zip_obj.dir" in output:
            name = "HermesZip"
        elif "hermesPlatformIntl_obj.dir" in output:
            name = "HermesIntl"
        elif "-frtti" in args:
            name = "HermesRuntimeTypeInfo"
        else:
            name = "HermesVM"

        defines = sorted(arg[2:] for arg in args if arg.startswith("-D") and arg != "-DNDEBUG")
        target = targets.setdefault(name, {"name": name, "sources": [], "defines": defines, "includes": set()})
        if target["defines"] != defines:
            raise RuntimeError(f"Inconsistent preprocessor definitions in {name}: {source}")
        target["sources"].append(str(source.relative_to(PACKAGE)))
        for arg in args:
            if not arg.startswith("-I"):
                continue
            include = Path(arg[2:]).resolve()
            target["includes"].add(
                "Generated/include" if include.is_relative_to(BUILD)
                else str(include.relative_to(PACKAGE))
            )

    GENERATED.mkdir(exist_ok=True)
    generated_files = {
        "external/llvh/include/llvh/Config/config.h": "llvh/Config/config.h",
        "external/llvh/include/llvh/Config/llvm-config.h": "llvh/Config/llvm-config.h",
        "lib/config/libhermesvm-config.h": "libhermesvm-config.h",
        "lib/InternalJavaScript/InternalBytecode.inc": "InternalBytecode.inc",
        "API/hermes/extensions/ExtensionsBytecode.inc": "ExtensionsBytecode.inc",
    }
    for original, relative in generated_files.items():
        destination = GENERATED / "include" / relative
        content = (BUILD / original).read_text()
        # Apple's feature checks differ only for libxar between macOS and iOS.
        if relative == "llvh/Config/config.h":
            content = content.replace(
                "#define HAVE_LIBXAR 1",
                "#include <TargetConditionals.h>\n#if TARGET_OS_OSX\n#define HAVE_LIBXAR 1\n#endif",
            )
        # LLVM uses this for host reporting. Don't bake in the generator's CPU/OS.
        if relative == "llvh/Config/llvm-config.h":
            content = "\n".join(
                '#if defined(__aarch64__)\n#define LLVM_HOST_TRIPLE "aarch64-apple-darwin"\n'
                '#elif defined(__x86_64__)\n#define LLVM_HOST_TRIPLE "x86_64-apple-darwin"\n'
                '#else\n#error Unsupported Apple architecture\n#endif'
                if line.startswith("#define LLVM_HOST_TRIPLE") else line
                for line in content.splitlines()
            ) + "\n"
        write_if_changed(destination, content)

    for name, target in targets.items():
        target["sources"].sort()
        target["includes"] = sorted(target["includes"])
        module = PACKAGE / "Modules" / name
        module.mkdir(parents=True, exist_ok=True)
        if name not in ("Hermes", "HermesJSI"):
            write_if_changed(module / "module.modulemap", f"module {name} {{}}\n")

    write_if_changed(GENERATED / "BuildSettings.json", json.dumps({
        "revision": run("git", "-C", SOURCE, "rev-parse", "HEAD").strip(),
        "version": version,
        "targets": sorted(targets.values(), key=lambda target: target["name"]),
    }, indent=2) + "\n")

    # Export the actual upstream headers, without maintaining copies of them.
    public = PACKAGE / "Modules/Hermes/hermes"
    public.mkdir(parents=True, exist_ok=True)
    links = {public / "Public": SOURCE / "public/hermes/Public"}
    links.update({public / header.name: header for header in (SOURCE / "API/hermes").glob("*.h")})
    links[PACKAGE / "Modules/HermesJSI/jsi"] = SOURCE / "API/jsi/jsi"
    for link, original in links.items():
        relative = os.path.relpath(original, link.parent)
        if link.is_symlink() and os.readlink(link) == relative:
            continue
        if link.is_symlink():
            link.unlink()
        link.symlink_to(relative)
    print(f"Generated {sum(len(t['sources']) for t in targets.values())} sources for Hermes {version}.")


if __name__ == "__main__":
    main()
