#!/usr/bin/env bash
# cmake.sh
# cmake build script for lf
# lf - A lightning fast, lock-free, multi-threaded file finder for linux
# Copyright © Bill Waller 2025, 2026
# MIT License
# billxwaller@gmail.com
# 7t5v3xbwlf
if [ "$PREFIX" == "" ]; then
    PREFIX=/usr/local
fi
if [ "$#" -gt "0" ]; then
    if [ "$1" == "-h" ] || [ "$1" == "--help" ]; then
        echo "Usage: $0 [clean|install|uninstall][<prefix>]"
        exit 0
    fi
    if [ "$1" == "clean" ]; then
        rm -rf build
        exit 0
    fi
    if [ "$1" == "install" ]; then
        if [ "$#" == "2" ]; then
            PREFIX="$2"
            if [ ! -w "$PREFIX"/bin ]; then
                echo "Error: $PREFIX/bin is not writable. Please run as root or use sudo."
                exit 1
            fi
            cmake --install build --prefix "$PREFIX"
        else
            if [ ! -w "$PREFIX"/bin ]; then
                echo "Error: $PREFIX/bin is not writable. Please run as root or use sudo."
                exit 1
            fi
            cmake --install build
        fi
        exit 0
    fi
    if [ "$1" == "uninstall" ]; then
        cmake --build build --target uninstall
        exit 0
    fi
    if [ -d "$1" ]; then
        PREFIX="$1"
    fi
fi
if [ -f "Prefix.mk" ]; then
    . ./Prefix.mk
fi
# EXTRA=-DFSANITIZE_THREAD=ON
# EXTRA=-DFSANITIZE_ADDRESS=ON
echo "cmake -B build"
echo "   -DCMAKE_BUILD_TYPE=Debug"
echo "   -DCMAKE_EXPORT_COMPILE_COMMANDS=ON"
echo "   -DCMAKE_INSTALL_PREFIX="$PREFIX" $EXTRA"
cmake -B build -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" $EXTRA
cmake --build build
