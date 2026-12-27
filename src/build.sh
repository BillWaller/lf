#!/usr/bin/env bash

if [ "$PREFIX" == "" ]; then
    PREFIX=/usr/local
fi
if [ "$#" ] >"0"; then
    if [ "$1" == "-h" ] || [ "$1" == "--help" ]; then
        echo "Usage: $0 [clean|install|uninstall][<prefix>]"
        exit 0
    fi
    if [ "$1" == "clean" ]; then
        rm -rf build
        exit 0
    fi
    if [ "$1" == "install" ]; then
        #        cmake --build build --target install --prefix "$PREFIX"
        if [ "$#" == "2" ]; then
            PREFIX="$2"
            cmake --install build --prefix "$PREFIX"
        else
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
