#!/usr/bin/env bash
set -euo pipefail

ZIP="tests.zip"
DEST="tests"

if [[ -d "$DEST" ]]; then
  echo "[INFO] Dossier tests/ déjà présent, rien à faire."
  exit 0
fi

if [[ ! -f "$ZIP" ]]; then
  echo "[ERR] tests.zip introuvable à la racine du projet."
  echo "➡️  Place tests.zip à la racine ou re-télécharge l’archive."
  exit 2
fi

echo "[INFO] Extraction de $ZIP vers $DEST/ ..."
unzip -q "$ZIP"

if [[ ! -d "$DEST" ]]; then
  echo "[ERR] Extraction échouée : dossier tests/ absent."
  exit 3
fi

echo "[OK] tests/ prêt."