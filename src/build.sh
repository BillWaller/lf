#!/usr/bin/env bash
PREFIX=/usr/local
# EXTRA=-DFSANITIZE_THREAD=ON
# EXTRA=-DFSANITIZE_ADDRESS=ON
if [ -f "Prefix.mk" ]; then
    . ./Prefix.mk
fi
echo cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
echo -DCMAKE_INSTALL_PREFIX="$PREFIX" $EXTRA
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" $EXTRA
cmake --build build
