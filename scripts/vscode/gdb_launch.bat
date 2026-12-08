@echo off
setlocal
:: gdb_launch.bat - wrapper with robust fallbacks for customer machines.

:: Preferred: python in PATH.
where python >nul 2>nul
if not errorlevel 1 (
	python "%~dp0setup_tools.py" --run riscv-nuclei-elf-gdb %*
	exit /b %errorlevel%
)

:: Fallback: py launcher (common on Windows).
where py >nul 2>nul
if not errorlevel 1 (
	py -3 "%~dp0setup_tools.py" --run riscv-nuclei-elf-gdb %*
	exit /b %errorlevel%
)

:: Last fallback: repo-local pre-extracted toolchain.
set "_GDB=%~dp0..\..\tools\gd32vw55x_toolchain_windows\bin\riscv-nuclei-elf-gdb.exe"
if exist "%_GDB%" (
	"%_GDB%" %*
	exit /b %errorlevel%
)

echo ERROR: python/py not found and local toolchain gdb not found. 1>&2
echo Install Python or place toolchain at tools\gd32vw55x_toolchain_windows\bin. 1>&2
exit /b 1
