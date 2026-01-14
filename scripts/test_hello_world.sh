#!/usr/bin/env bash
set -euo pipefail

EMU="${EMU:-./bin/emu}"
DIR="tests/examples-C/hello_world"
BIN="$DIR/hello_world.bin"

if [[ ! -d "$DIR" ]]; then
  echo "[ERR] dossier hello_world manquant: $DIR"
  exit 2
fi

if [[ ! -f "$BIN" ]]; then
  if ! command -v riscv64-unknown-elf-gcc >/dev/null 2>&1; then
    echo "[ERR] hello_world.bin manquant et toolchain RISC-V introuvable (riscv64-unknown-elf-gcc)."
    echo "      -> soit installe la toolchain, soit ajoute hello_world.bin dans tests.zip."
    exit 2
  fi

  echo "[INFO] Compilation de hello_world.bin ..."
  (cd "$DIR" && make clean && make)
fi

"$EMU" "$BIN" --load-addr 0x0 -r 0x100 -n 200000
echo "[OK] hello_world"