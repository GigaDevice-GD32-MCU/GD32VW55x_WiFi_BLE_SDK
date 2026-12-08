#!/usr/bin/env bash
# gdb_launch.sh - Thin wrapper; toolchain discovery logic lives in setup_tools.py.
exec python3 "$(dirname "$0")/setup_tools.py" --run riscv-nuclei-elf-gdb "$@"
