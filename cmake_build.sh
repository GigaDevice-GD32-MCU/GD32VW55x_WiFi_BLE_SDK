#!/bin/bash

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/cmake_build"
TOOLCHAIN_FILE="$SCRIPT_DIR/scripts/cmake/toolchain.cmake"
DEFAULT_MAKEFLAGS="--output-sync=target"
LOCAL_TOOLCHAIN_BIN="$SCRIPT_DIR/tools/gd32vw55x_toolchain_linux/bin"
LOCAL_OPENOCD_BIN="$SCRIPT_DIR/tools/xpack-openocd-0.11.0-3_linux/bin"

# set custom OpenOCD path
# export OPENOCD_PATH=/path/to/openocd/bin
# set custom toolchain path
# export TOOLCHAIN_PATH=/path/to/toolchain/bin

if [[ -n $1 ]]; then
    APP=$1
    if [[ -n $2 ]]; then
        USER_CMD=$2
    else
        USER_CMD="-j"
    fi
else
    APP=app
    USER_CMD="-j"
fi

if [[ ! -e $SCRIPT_DIR/MSDK/${APP} ]]; then
    echo "build app error: $SCRIPT_DIR/MSDK/${APP} does not exist !!"
    exit 1
fi

# toolchain check and setup
# Prefer the repo-local toolchain first
if [[ -e "$LOCAL_TOOLCHAIN_BIN/riscv-nuclei-elf-gcc" ]]; then
    echo "Using repo toolchain path: $LOCAL_TOOLCHAIN_BIN"
    export PATH="$LOCAL_TOOLCHAIN_BIN:$PATH"
elif [[ -e "$SCRIPT_DIR/tools/gd32vw55x_toolchain_linux.tar.gz00" ]]; then
    echo "Unzipping gd32vw55x toolchain ......."
    cat "$SCRIPT_DIR/tools/gd32vw55x_toolchain_linux.tar.gz"* | tar xvz -C "$SCRIPT_DIR/tools/"
    if [[ -e "$LOCAL_TOOLCHAIN_BIN/riscv-nuclei-elf-gcc" ]]; then
        echo "Using repo toolchain path: $LOCAL_TOOLCHAIN_BIN"
        export PATH="$LOCAL_TOOLCHAIN_BIN:$PATH"
    fi
elif [[ -n "$TOOLCHAIN_PATH" ]] && [[ -e "$TOOLCHAIN_PATH" ]]; then
    echo "Using custom toolchain path: $TOOLCHAIN_PATH"
    export PATH="$TOOLCHAIN_PATH:$PATH"
else
    if ! type riscv-nuclei-elf-gcc > /dev/null 2>&1; then
        echo "Please download the gd32vw55x toolchain into tools or put it in PATH"
        exit 1
    else
        echo "Toolchain found in PATH: $(which riscv-nuclei-elf-gcc)"
    fi
fi

# OpenOCD check and setup
# Prefer the repo-local OpenOCD first
if [[ -e "$LOCAL_OPENOCD_BIN/openocd" ]]; then
    echo "Using repo OpenOCD path: $LOCAL_OPENOCD_BIN"
    export PATH="$LOCAL_OPENOCD_BIN:$PATH"
elif [[ -e "$SCRIPT_DIR/tools/xpack-openocd-0.11.0-3_linux.tar.gz" ]]; then
    echo "Unzipping gd32vw55x OpenOCD ......."
    tar xvzf "$SCRIPT_DIR/tools/xpack-openocd-0.11.0-3_linux.tar.gz" -C "$SCRIPT_DIR/tools"
    if [[ -e "$LOCAL_OPENOCD_BIN/openocd" ]]; then
        echo "Using repo OpenOCD path: $LOCAL_OPENOCD_BIN"
        export PATH="$LOCAL_OPENOCD_BIN:$PATH"
    fi
elif [[ -n "$OPENOCD_PATH" ]] && [[ -e "$OPENOCD_PATH" ]]; then
    echo "Using custom OpenOCD path: $OPENOCD_PATH"
    export PATH="$OPENOCD_PATH:$PATH"
else
    if ! type openocd > /dev/null 2>&1; then
        echo "Please download the gd32vw55x OpenOCD into tools or put it in PATH"
        exit 1
    else
        echo "OpenOCD found in PATH: $(which openocd)"
    fi
fi


if type python3 > /dev/null 2>&1; then
    PYTHON=python3
else
    echo "#####################################################"
    echo "Error:"
    echo "Please run the following command to install the dependent libraries:"
    echo "sudo apt install -y python3"
    echo "#####################################################"
    exit 1;
fi

if ! type make >/dev/null 2>&1; then
    echo "#####################################################"
    echo "Error:"
    echo "Please run the following command to install the dependent libraries:"
    echo "sudo apt install -y build-essential"
    echo "#####################################################"
    exit 1;
fi

if ! type srec_cat >/dev/null 2>&1; then
    echo "#####################################################"
    echo "Error:"
    echo "Please run the following command to install the dependent libraries:"
    echo "sudo apt install srecord"
    echo "#####################################################"
    exit 1;
fi

if ! type cmake >/dev/null 2>&1; then
    echo "#####################################################"
    echo "Error:"
    echo "Please run the following command to install the dependent libraries:"
    echo "sudo apt install cmake"
    echo "#####################################################"
    exit 1;
fi


if [[ ! -e "$BUILD_DIR" ]]; then
    mkdir "$BUILD_DIR"
fi

if [[ $USER_CMD = "clean" ]]; then
    rm "$BUILD_DIR"/* -rf
else
    # Configure
    cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" -G "Unix Makefiles" -DCMAKE_MAKE_PROGRAM:FILEPATH="$(which make)" -DAPP=${APP} -DCONFIG_BLE_FEATURE=MAX -DCONFIG_MBEDTLS_VERSION=3.x --toolchain "$TOOLCHAIN_FILE"

    # Make
    if [[ -n "$MAKEFLAGS" ]]; then
        export MAKEFLAGS="$DEFAULT_MAKEFLAGS $MAKEFLAGS"
    else
        export MAKEFLAGS="$DEFAULT_MAKEFLAGS"
    fi
    cmake --build "$BUILD_DIR" -- ${USER_CMD}
fi

