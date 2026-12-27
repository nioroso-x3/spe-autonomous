#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
flags=(-O2 -std=gnu11 -Wall -Wextra -Werror)
if [[ ${1:-} == test ]]; then
    "${CC:-cc}" "${flags[@]}" test.c -o build/test
    exec build/test
fi
: "${PS3DEV:?Set PS3DEV to your toolchain directory}"
export PSL1GHT="${PSL1GHT:-$PS3DEV}"
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PATH"
cd build
spu-gcc "${flags[@]}" -I"$PSL1GHT/spu/include" ../worker.c ../loop.S \
    -L"$PSL1GHT/spu/lib" -lsputhread -o worker.bin
bin2s -a 128 worker.bin | ppu-as -o worker.o
ppu-gcc "${flags[@]}" -mcpu=cell -mhard-float -I"$PSL1GHT/ppu/include" \
    ../main.c worker.o -L"$PSL1GHT/ppu/lib" -llv2 -lrt -o spe-autonomous.elf
ppu-strip spe-autonomous.elf -o stripped.elf
sprxlinker stripped.elf
make_self stripped.elf spe-autonomous.self > build.log
echo "Built $PWD/spe-autonomous.self"
