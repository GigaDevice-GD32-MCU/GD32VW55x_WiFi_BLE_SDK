"""
local_settings.py - Machine-specific path overrides.

Usage:
    Fill in the paths for your machine.
    local_settings.py is loaded automatically by scripts/setup_tools.py
    whenever cmake_build.py / download.py / start_openocd.py runs.

    os.environ.setdefault() only sets the variable if it is not already
    defined, so system/user environment variables always take precedence.
"""

import os

# Toolchain bin directory (must contain riscv-nuclei-elf-gcc / .exe)
# Windows example:
# os.environ.setdefault(
#     "TOOLCHAIN_PATH",
#     r"D:\tools\GD32EmbeddedBuilder_v1.4.14.29824\Tools"
#     r"\nuclei_riscv_newlibc_prebuilt_win32_2022.04\gcc\bin",
# )
# Linux example:
# os.environ.setdefault("TOOLCHAIN_PATH", "/opt/nuclei/gcc/bin")

# OpenOCD bin directory (must contain openocd / openocd.exe)
# Windows example:
# os.environ.setdefault(
#     "OPENOCD_PATH",
#     r"D:\tools\GD32EmbeddedBuilder_v1.4.14.29824\Tools"
#     r"\OpenOCD\xpack-openocd-0.11.0-3\bin",
# )
# Linux example:
# os.environ.setdefault("OPENOCD_PATH", "/opt/openocd/bin")
