#!/usr/bin/env bash
set -euo pipefail

make clean && make -j

./scripts/unpack_tests.sh

if ! ls -1 tests/riscv-unit-tests/rv32ui/*.bin >/dev/null 2>&1; then
  ./scripts/build_rv32_bins.sh
fi

./scripts/test_rv32.sh
./scripts/test_hello_world.sh

echo "ALL TESTS OK (L3 + L4)"