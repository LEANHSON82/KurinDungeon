#!/bin/sh
set -e
cd "$(dirname "$0")"
game=$1
version=0.9.1

pack() {
    mkdir -p "out/$1"
    cp "$2" "out/$1/"
    rsync -a --delete --exclude='*.zip' --exclude='*.rar' --exclude='_examples' resources "out/$1/"
}

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DKURIN_TESTS=ON
cmake --build build-release -j
(cd build-release/tests && ./kurin_tests)
pack linux build-release/kurin

cmake -S . -B build-windows -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres \
    -DCMAKE_EXE_LINKER_FLAGS="-static -mwindows"
cmake --build build-windows -j
pack windows build-windows/kurin.exe

if [ -z "$game" ]; then
    echo "Packed in out/. To upload: ./deploy.sh user/game"
    exit 0
fi

butler push --userversion "$version" out/linux "$game:linux"
butler push --userversion "$version" out/windows "$game:windows"
butler status "$game"
