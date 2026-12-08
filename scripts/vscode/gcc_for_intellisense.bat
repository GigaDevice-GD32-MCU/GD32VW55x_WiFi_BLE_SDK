@echo off
setlocal
:: gcc_for_intellisense.bat - wrapper with robust fallbacks for customer machines.

:: Preferred: python in PATH.
where python >nul 2>nul
if not errorlevel 1 (
	python "%~dp0setup_tools.py" --run riscv-nuclei-elf-gcc %*
	exit /b %errorlevel%
)

:: Fallback: py launcher (common on Windows).
where py >nul 2>nul
if not errorlevel 1 (
	py -3 "%~dp0setup_tools.py" --run riscv-nuclei-elf-gcc %*
	exit /b %errorlevel%
)

:: Last fallback: repo-local pre-extracted toolchain.
set "_GCC=%~dp0..\..\tools\gd32vw55x_toolchain_windows\bin\riscv-nuclei-elf-gcc.exe"
if exist "%_GCC%" (
	"%_GCC%" %*
	exit /b %errorlevel%
)

echo ERROR: python/py not found and local toolchain gcc not found. 1>&2
echo Install Python or place toolchain at tools\gd32vw55x_toolchain_windows\bin. 1>&2
exit /b 1
