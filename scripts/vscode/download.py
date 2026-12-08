#!/usr/bin/env python3
"""
download.py - Cross-platform firmware download script
Replaces download.bat (Windows) and download.sh (Linux)

Usage: python download.py [TARGET] [DEBUGGER]
  TARGET:   MSDK, MBL, ALL  (default: MSDK)
  DEBUGGER: GDLink, JLink   (default: GDLink)
"""

import sys
import os
import subprocess

# Import setup_tools from scripts/vsocde/
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "vsocde"))
from setup_tools import setup_openocd


_DEBUGGER_MAP = {d.lower(): d for d in ('GDLink', 'JLink')}


def main():
    target = (sys.argv[1] if len(sys.argv) > 1 else 'MSDK').upper()
    debugger_raw = sys.argv[2] if len(sys.argv) > 2 else 'GDLink'
    debugger = _DEBUGGER_MAP.get(debugger_raw.lower(), debugger_raw)

    script_dir = os.path.dirname(os.path.abspath(__file__))
    work_dir = os.path.dirname(os.path.dirname(script_dir))

    # Validate
    if target not in ('MSDK', 'MBL', 'ALL'):
        print(f"Error: Invalid TARGET '{target}'. "
              "Usage: download.py [MSDK|MBL|ALL] [GDLink|JLink]")
        sys.exit(1)
    if debugger not in ('GDLink', 'JLink'):
        print(f"Error: Invalid DEBUGGER '{debugger_raw}'. "
              "Usage: download.py [MSDK|MBL|ALL] [GDLink|JLink]")
        sys.exit(1)

    # Locate OpenOCD (adds it to PATH)
    setup_openocd(work_dir)

    # Binary file and flash address per target
    targets = {
        'MSDK': (
            os.path.join(work_dir, 'MSDK', 'projects', 'cmake', 'output', 'bin', 'msdk.bin'),
            '0x0800A000',
        ),
        'MBL': (
            os.path.join(work_dir, 'MBL', 'project', 'cmake', 'bin', 'mbl.bin'),
            '0x08000000',
        ),
        'ALL': (
            os.path.join(work_dir, 'scripts', 'images', 'image-all.bin'),
            '0x08000000',
        ),
    }
    bin_file, flash_addr = targets[target]

    # OpenOCD config file
    cfg_base = os.path.join(work_dir, 'scripts', 'vscode')
    config_file = os.path.join(cfg_base, f'openocd_{debugger.lower()}.cfg')

    # Validate files exist
    if not os.path.isfile(bin_file):
        print(f"Error: Binary file not found: {bin_file}")
        print("Please make sure you have built the project first.")
        sys.exit(1)
    if not os.path.isfile(config_file):
        print(f"Error: OpenOCD config file not found: {config_file}")
        sys.exit(1)

    print(f"\nTarget:        {target}")
    print(f"Debugger:      {debugger}")
    print(f"Binary:        {bin_file}")
    print(f"Flash address: {flash_addr}")
    print(f"Config:        {config_file}\n")

    # OpenOCD requires forward slashes in paths
    bin_file_fwd = bin_file.replace('\\', '/')

    ret = subprocess.run([
        'openocd',
        '-f', config_file,
        '-c', 'init',
        '-c', f'program {bin_file_fwd} {flash_addr} verify reset',
        '-c', 'exit',
    ])
    if ret.returncode != 0:
        print("\nDownload failed!")
        sys.exit(ret.returncode)
    else:
        print("\nDownload completed successfully!")


if __name__ == '__main__':
    main()
