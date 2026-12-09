#!/usr/bin/env python3
"""
cmake_build.py  –  Cross-platform build script for Windows & Linux

Usage:
    python cmake_build.py [<app>] [clean | <make-flags>]

Examples:
    python cmake_build.py                      # APP=app, parallel build (-j)
    python cmake_build.py app                  # same as above
    python cmake_build.py custom/roborock      # roborock app, parallel build
    python cmake_build.py app clean            # clean cmake_build directory
    python cmake_build.py app -j4              # build with 4 threads
"""

import os
import shutil
import subprocess
import sys

# ---------------------------------------------------------------------------
# Workspace root = directory of this script
# ---------------------------------------------------------------------------
ROOT              = os.path.dirname(os.path.abspath(__file__))
BUILD_DIR         = os.path.join(ROOT, "cmake_build")
TOOLCHAIN_FILE    = os.path.join(ROOT, "scripts", "cmake", "toolchain.cmake")
DEFAULT_MAKEFLAGS = "--output-sync=target"

# ---------------------------------------------------------------------------
# Tool setup helpers (shared module)
# ---------------------------------------------------------------------------
sys.path.insert(0, os.path.join(ROOT, "scripts", "vscode"))
from setup_tools import IS_WINDOWS, setup_toolchain, setup_openocd


def validate_app(app: str) -> None:
    app_dir = os.path.join(ROOT, "MSDK", app)
    if not os.path.isdir(app_dir):
        sys.exit(f"build app error: {app_dir} does not exist !!")


def clean_build(build_dir: str) -> None:
    """Clear contents of build_dir without removing the directory itself."""
    if os.path.isdir(build_dir):
        print(f"Cleaning {build_dir} ...")
        for item in os.listdir(build_dir):
            item_path = os.path.join(build_dir, item)
            if os.path.isdir(item_path):
                shutil.rmtree(item_path)
            else:
                os.remove(item_path)
    print("Clean done.")


def _purge_stale_cmake_cache(build_dir: str) -> None:
    """Delete CMakeCache.txt if the cached compiler path no longer exists.

    CMake never re-runs find_program() once a value is cached, so a stale
    cache (e.g. after switching toolchains) causes an immediate configure
    error. Removing the cache file lets CMake re-detect everything cleanly.
    """
    cache_file = os.path.join(build_dir, "CMakeCache.txt")
    if not os.path.isfile(cache_file):
        return
    cached_cc = None
    with open(cache_file, encoding="utf-8", errors="ignore") as f:
        for line in f:
            if line.startswith("CMAKE_C_COMPILER:"):
                cached_cc = line.split("=", 1)[-1].strip()
                break
    if cached_cc and not os.path.isfile(cached_cc):
        print(f"Stale CMake cache detected (compiler gone: {cached_cc})")
        print("Removing CMakeCache.txt for a fresh configuration ...")
        os.remove(cache_file)


def configure_and_build(app: str, build_dir: str, make_flags: list) -> None:
    os.makedirs(build_dir, exist_ok=True)

    _purge_stale_cmake_cache(build_dir)

    make_exe = shutil.which("make")
    if not make_exe:
        sys.exit("ERROR: make not found in PATH.")

    # Configure
    cmake_cmd = [
        "cmake",
        "-S", ROOT,
        "-B", build_dir,
        "-G", "Unix Makefiles",
        f"-DCMAKE_MAKE_PROGRAM:FILEPATH={make_exe}",
        f"-DAPP={app}",
        "-DCONFIG_BLE_FEATURE=MAX",
        "-DCONFIG_MBEDTLS_VERSION=3.x",
        "--toolchain", TOOLCHAIN_FILE,
    ]
    print("Configuring:", " ".join(cmake_cmd))
    result = subprocess.run(cmake_cmd)
    if result.returncode != 0:
        sys.exit(result.returncode)

    # Merge MAKEFLAGS
    existing = os.environ.get("MAKEFLAGS", "")
    os.environ["MAKEFLAGS"] = f"{DEFAULT_MAKEFLAGS} {existing}".strip()

    # Build
    build_cmd = ["cmake", "--build", build_dir, "--"] + make_flags
    print("Building:", " ".join(build_cmd))
    result = subprocess.run(build_cmd)
    if IS_WINDOWS and result.returncode >= 2:
        input("Build finished with errors. Press Enter to continue...")
    sys.exit(result.returncode)


# ---------------------------------------------------------------------------
# Argument parsing
# ---------------------------------------------------------------------------
def parse_args():
    args = sys.argv[1:]

    if not args:
        return "app", ["-j"]

    app = args[0]
    rest = args[1:]

    if not rest:
        return app, ["-j"]

    if rest[0] == "clean":
        return app, ["clean"]

    return app, rest


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    app, user_cmd = parse_args()

    validate_app(app)
    setup_toolchain(ROOT)
    setup_openocd(ROOT)

    if user_cmd == ["clean"]:
        clean_build(BUILD_DIR)
    else:
        configure_and_build(app, BUILD_DIR, user_cmd)


if __name__ == "__main__":
    main()
