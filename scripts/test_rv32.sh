#!/usr/bin/env bash
set -euo pipefail

EMU="${EMU:-./bin/emu}"
BASE="tests/riscv-unit-tests"

if [[ ! -x "$EMU" ]]; then
  echo "[ERR] EMU introuvable/exécutable: $EMU"
  exit 2
fi

if [[ ! -d "$BASE" ]]; then
  echo "[ERR] Dossier tests manquant: $BASE"
  exit 2
fi

run_group () {
  local dir="$1"
  echo "== $dir =="
  shopt -s nullglob
  local files=( "$BASE/$dir"/*.bin )
  shopt -u nullglob

  if (( ${#files[@]} == 0 )); then
    echo "[ERR] Aucun .bin trouvé dans $BASE/$dir"
    exit 2
  fi

  for f in "${files[@]}"; do
    printf "  %-30s" "$(basename "$f")"
    timeout 2s "$EMU" --tests "$f" > /dev/null \
      && echo " OK" \
      || { echo " FAIL (rc=$?)"; exit 1; }
  done
}

run_group rv32ui
run_group rv32um

echo "ALL RV32UI + RV32UM OK"
