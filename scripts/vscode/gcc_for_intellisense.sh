#!/usr/bin/env bash
# gcc_for_intellisense.sh - Thin wrapper; toolchain discovery logic lives in setup_tools.py.
exec python3 "$(dirname "$0")/setup_tools.py" --run riscv-nuclei-elf-gcc "$@"
