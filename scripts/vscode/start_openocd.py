#!/usr/bin/env python3
"""
start_openocd.py - Cross-platform OpenOCD launcher
Replaces start_openocd.bat (Windows) and start_openocd.sh (Linux)

Usage: python start_openocd.py [GDLink|JLink]
"""

import sys
import os
import subprocess

# Import setup_tools from scripts/
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "scripts"))
from setup_tools import IS_WINDOWS, setup_toolchain, setup_openocd  # noqa: E402


_DEBUGGER_MAP = {d.lower(): d for d in ('GDLink', 'JLink')}


def main():
    debugger_raw = sys.argv[1] if len(sys.argv) > 1 else 'GDLink'
    debugger = _DEBUGGER_MAP.get(debugger_raw.lower(), debugger_raw)

    if debugger not in ('GDLink', 'JLink'):
        print(f"Error: Invalid DEBUGGER '{debugger_raw}'. "
              "Usage: start_openocd.py [GDLink|JLink]")
        sys.exit(1)

    script_dir = os.path.dirname(os.path.abspath(__file__))
    work_dir = os.path.dirname(os.path.dirname(script_dir))

    config_file = os.path.join(script_dir, f'openocd_{debugger.lower()}.cfg')

    # Locate toolchain & OpenOCD (adds them to PATH)
    setup_toolchain(work_dir)
    setup_openocd(work_dir)

    print(f"Starting OpenOCD with config: {config_file}")
    ret = subprocess.run(['openocd', '-f', config_file])
    sys.exit(ret.returncode)


if __name__ == '__main__':
    main()
