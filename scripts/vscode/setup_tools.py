#!/usr/bin/env python3
"""
setup_tools.py - Build environment helpers: toolchain & OpenOCD path detection/extraction.

Shared by cmake_build.py and other build scripts.
Supports both Windows (.7z) and Linux (.tar.gz / multi-part .tar.gz00).
"""

import glob
import os
import platform
import shutil
import subprocess
import sys

IS_WINDOWS = platform.system() == "Windows"

# ---------------------------------------------------------------------------
# Optional local settings
# Create local_settings.py at the workspace root to override TOOLCHAIN_PATH /
# OPENOCD_PATH without touching tracked files.
# ---------------------------------------------------------------------------
_WORKSPACE_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, _WORKSPACE_ROOT)
try:
    import local_settings
except ImportError:
    pass


# ---------------------------------------------------------------------------
# Internal helpers
# ---------------------------------------------------------------------------

def ensure_in_path(bin_dir: str) -> None:
    """Prepend bin_dir to PATH if not already present."""
    paths = os.environ.get("PATH", "").split(os.pathsep)
    if bin_dir not in paths:
        os.environ["PATH"] = bin_dir + os.pathsep + os.environ.get("PATH", "")


def _find_7zip() -> str:
    if shutil.which("7z"):
        return "7z"
    default = r"C:\Program Files\7-Zip\7z.exe"
    if os.path.isfile(default):
        return default
    sys.exit("ERROR: 7-Zip not found. Install 7-Zip or add it to PATH.")


def extract_archive(archive: str, out_dir: str) -> None:
    """Extract .7z (Windows) or .tar.gz / multi-part .tar.gz00 (Linux)."""
    if IS_WINDOWS:
        z = _find_7zip()
        print(f"Unzipping {archive} ...")
        subprocess.run([z, "x", archive, f"-o{out_dir}"], check=True)
    else:
        if archive.endswith("00"):
            # Multi-part: *.tar.gz00, *.tar.gz01, ...
            pattern = archive[:-2] + "*"
            parts = sorted(glob.glob(pattern))
            print(f"Unzipping {archive} ...")
            cat = subprocess.Popen(["cat"] + parts, stdout=subprocess.PIPE)
            subprocess.run(["tar", "xvz", "-C", out_dir], stdin=cat.stdout, check=True)
            cat.wait()
        else:
            print(f"Unzipping {archive} ...")
            subprocess.run(["tar", "xvzf", archive, "-C", out_dir], check=True)


# ---------------------------------------------------------------------------
# Public API
# ---------------------------------------------------------------------------

def setup_toolchain(root: str) -> None:
    """Set up toolchain in PATH.

    Priority: repo-local pre-extracted → archive → TOOLCHAIN_PATH env → PATH.

    Args:
        root: workspace root directory (directory containing the tools/ folder).
    """
    if IS_WINDOWS:
        exe  = "riscv-nuclei-elf-gcc.exe"
        tdir = os.path.join(root, "tools", "gd32vw55x_toolchain_windows")
        arch = os.path.join(root, "tools", "gd32vw55x_toolchain_windows.7z.001")
    else:
        exe  = "riscv-nuclei-elf-gcc"
        tdir = os.path.join(root, "tools", "gd32vw55x_toolchain_linux")
        arch = os.path.join(root, "tools", "gd32vw55x_toolchain_linux.tar.gz00")

    bin_dir   = os.path.join(tdir, "bin")
    local_gcc = os.path.join(bin_dir, exe)

    # 1. Repo-local pre-extracted
    if os.path.isfile(local_gcc):
        print(f"Using repo toolchain path: {bin_dir}")
        ensure_in_path(bin_dir)
        return

    # 2. Extract from archive
    if os.path.isfile(arch):
        extract_archive(arch, os.path.join(root, "tools"))
        if os.path.isfile(local_gcc):
            print(f"Using repo toolchain path: {bin_dir}")
            ensure_in_path(bin_dir)
            return

    # 3. Custom TOOLCHAIN_PATH env var
    custom = os.environ.get("TOOLCHAIN_PATH", "")
    if custom and os.path.isdir(custom):
        print(f"Using custom toolchain path: {custom}")
        ensure_in_path(custom)
        return

    # 4. Already in PATH
    found = shutil.which("riscv-nuclei-elf-gcc")
    if found:
        print(f"Toolchain found in PATH: {found}")
        return

    sys.exit("Please download the gd32vw55x toolchain into tools or put it in PATH")


def setup_openocd(root: str) -> None:
    """Set up OpenOCD in PATH.

    Priority: repo-local pre-extracted (any version) → archive → OPENOCD_PATH env → PATH.
    Version-agnostic: scans for any xpack-openocd-* directory under tools/.

    Args:
        root: workspace root directory (directory containing the tools/ folder).
    """
    tools_dir = os.path.join(root, "tools")
    ocd_exe = "openocd.exe" if IS_WINDOWS else "openocd"

    def _find_in_tools():
        for d in sorted(glob.glob(os.path.join(tools_dir, "xpack-openocd-*"))):
            if os.path.isdir(d):
                candidate = os.path.join(d, "bin", ocd_exe)
                if os.path.isfile(candidate):
                    return os.path.join(d, "bin")
        return None

    # 1. Repo-local pre-extracted (any xpack-openocd-* version)
    ocd_bin = _find_in_tools()
    if ocd_bin:
        print(f"Using repo OpenOCD path: {ocd_bin}")
        ensure_in_path(ocd_bin)
        return

    # 2. Extract from archive
    pattern = "xpack-openocd-*.7z" if IS_WINDOWS else "xpack-openocd-*.tar.gz"
    for arch in sorted(glob.glob(os.path.join(tools_dir, pattern))):
        extract_archive(arch, tools_dir)
    ocd_bin = _find_in_tools()
    if ocd_bin:
        print(f"Using repo OpenOCD path: {ocd_bin}")
        ensure_in_path(ocd_bin)
        return

    # 3. Custom OPENOCD_PATH env var
    custom = os.environ.get("OPENOCD_PATH", "")
    if custom and os.path.isfile(os.path.join(custom, ocd_exe)):
        print(f"Using custom OpenOCD path: {custom}")
        ensure_in_path(custom)
        return

    # 4. Already in PATH
    found = shutil.which("openocd")
    if found:
        print(f"OpenOCD found in PATH: {found}")
        return

    sys.exit("Please download the gd32vw55x OpenOCD into tools or put it in PATH")


def find_tool(root: str, tool_name: str) -> str:
    """Locate a toolchain executable using the same priority as setup_toolchain.

    Priority: repo-local pre-extracted → TOOLCHAIN_PATH env → system PATH.
    Returns the absolute path to the executable, or exits with an error.
    """
    exe = (tool_name + ".exe") if IS_WINDOWS else tool_name
    if IS_WINDOWS:
        local_bin = os.path.join(root, "tools", "gd32vw55x_toolchain_windows", "bin")
    else:
        local_bin = os.path.join(root, "tools", "gd32vw55x_toolchain_linux", "bin")

    # 1. Repo-local pre-extracted
    candidate = os.path.join(local_bin, exe)
    if os.path.isfile(candidate):
        return candidate

    # 2. TOOLCHAIN_PATH env var (may be set by local_settings.py)
    custom = os.environ.get("TOOLCHAIN_PATH", "")
    if custom:
        candidate = os.path.join(custom, exe)
        if os.path.isfile(candidate):
            return candidate

    # 3. System PATH
    found = shutil.which(exe)
    if found:
        return found

    sys.exit(f"ERROR: {exe} not found. Set TOOLCHAIN_PATH or put it in PATH.")


# ---------------------------------------------------------------------------
# CLI entry point: python setup_tools.py --run <tool-name> [args...]
# Used by gdb_launch.bat/.sh and gcc_for_intellisense.bat/.sh
# ---------------------------------------------------------------------------
if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "--run":
        _tool_path = find_tool(_WORKSPACE_ROOT, sys.argv[2])
        _tool_args = sys.argv[3:]
        if IS_WINDOWS:
            _result = subprocess.run([_tool_path] + _tool_args)
            sys.exit(_result.returncode)
        else:
            os.execv(_tool_path, [_tool_path] + _tool_args)
    else:
        print("Usage: setup_tools.py --run <tool-name> [tool-args...]", file=sys.stderr)
        sys.exit(1)
