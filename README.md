# Projet Émulateur RISC-V

Ce dépôt contient l’implémentation progressive d’un émulateur RISC-V réalisée dans le cadre de la SAE.
Le projet est structuré en trois livrables successifs :

- **Livrable 1** : décodage des instructions RISC-V
- **Livrable 2** : désassemblage
- **Livrable 3** : émulation et exécution

Chaque livrable est fonctionnel et testable indépendamment.

## Structure du projet

```sh
(à mettre au l4)
```

## Compilation

```bash
make clean
make
```

Les exécutables générés sont :

* (liste à mettre au l4)

# Livrable 1 — Décodage RISC-V

## Objectif

Analyser un binaire RISC-V et produire un fichier CSV décrivant chaque instruction.

## Exécution

```bash
./bin/decode_riscv sample.bin
```

# Livrable 2 — Désassemblage

## Objectif

Traduire chaque instruction RISC-V en assembleur lisible.

## Exécution

```bash
./bin/disas sample.bin
```

Instructions supportées :
* RV32I complet
* instructions arithmétiques, logiques, branches
* accès mémoire (`lb/lh/lw`, `sb/sh/sw`)
* `ecall`, `ebreak`

# Livrable 3 — Émulation RISC-V

## Objectif

Exécuter un binaire RISC-V en simulant un processeur RV32.

## Mode interactif

```bash
./bin/emu sample.bin
```

Options :

* `-s` : mode pas-à-pas
* `-n N` : limite d’instructions
* `-r ADDR` : adresse de reset

### Commandes disponibles

* `step` / `s`
* `continue` / `c`
* `x/COUNT ADDR`
* `reset`
* `exit` / `q`

## Gestion des erreurs

* instruction inconnue
* accès mémoire invalide
* accès non aligné

En cas d’erreur, l’émulateur affiche un message et revient en mode pas-à-pas.

## Extension RV32M

Le livrable 3 supporte également l’extension **RV32M** :

* `mul`, `mulh`, `mulhsu`, `mulhu`
* `div`, `divu`
* `rem`, `remu`

## Mode tests (`--tests`)

Un mode non interactif est fourni pour l’exécution automatique des unit-tests :

```sh
./bin/emu --tests <cheminFichier>.bin
```

Caractéristiques :

* pas de prompt interactif
* sortie immédiate avec code retour

## Validation avec les unit-tests

Depuis le répertoire unit-tests (Ici à 3 sous-dossiers de la racine)
### RV32UI

```bash
for f in rv32ui/*.bin; do
  timeout 2s ../../../bin/emu --tests "$f" > /dev/null || exit 1
done
echo "ALL RV32UI OK"
```

### RV32UM

```bash
for f in rv32um/*.bin; do
  timeout 2s ../../../bin/emu --tests "$f" > /dev/null || exit 1
done
echo "ALL RV32UM OK"
```