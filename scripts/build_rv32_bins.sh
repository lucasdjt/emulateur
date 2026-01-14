#!/usr/bin/env bash
set -euo pipefail

BASE="tests/riscv-unit-tests"
LD_SCRIPT="$BASE/link.ld"

if [[ ! -f "$LD_SCRIPT" ]]; then
  echo "[ERR] link.ld introuvable: $LD_SCRIPT"
  echo "Il doit provenir des unit-tests (Annexe/exemples/unit-tests/link.ld)."
  exit 2
fi

CC="${CC:-riscv64-unknown-elf-gcc}"
OBJCOPY="${OBJCOPY:-riscv64-unknown-elf-objcopy}"

command -v "$CC" >/dev/null || { echo "[ERR] $CC introuvable"; exit 2; }
command -v "$OBJCOPY" >/dev/null || { echo "[ERR] $OBJCOPY introuvable"; exit 2; }

CFLAGS=(-ffreestanding -nostdlib -nostartfiles -march=rv32im -mabi=ilp32 -I"$BASE" -I"$BASE/..")
LDFLAGS=(-Wl,-T,"$LD_SCRIPT")

build_one () {
  local src="$1"
  local out="${src%.S}.bin"
  local elf="${src%.S}.elf"

  echo "  $(basename "$src") -> $(basename "$out")"
  "$CC" "${CFLAGS[@]}" "${LDFLAGS[@]}" -o "$elf" "$src"
  "$OBJCOPY" -O binary -S "$elf" "$out"
}

echo "== Build RV32UI =="
for f in "$BASE"/rv32ui/*.S; do
  build_one "$f"
done

echo "== Build RV32UM =="
for f in "$BASE"/rv32um/*.S; do
  build_one "$f"
done

echo "OK: bins générés dans $BASE/rv32ui et $BASE/rv32um"
