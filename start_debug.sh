#!/bin/bash -e

meson setup -Ddebug=true -Doptimization=0 -Denable-debug-checks=true build_debug
meson compile -Cbuild_debug

export LD_LIBRARY_PATH=$(realpath -e build_debug/lib)
gdb -ex run --args ./build_debug/bin/poseidon $* ./etc/poseidon
