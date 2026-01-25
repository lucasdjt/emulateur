# Émulateur RISC-V RV32I / RV32IM

Projet d’émulateur **RISC-V** développé en C++ dans le cadre de la SAE.  
L’émulateur supporte le jeu d’instructions **RV32I** ainsi que l’extension **RV32M**, intègre un désassembleur, un moteur d’exécution pas à pas et un support minimal (Hello World).

## Fonctionnalités implémentées

### Cœur CPU
- Architecture **RV32**
- Registres x0–x31 (x0 forcé à 0)
- PC 32 bits
- Exécution pas à pas ou continue
- Limite d’instructions (`-n`)

### Instructions supportées
- **RV32I** :  arithmétique, logique, branches, jumps, loads/stores, lui/auipc
- **RV32M** :  mul, mulh, mulhsu, mulhu, div, divu, rem, remu

### Mémoire
- Mémoire linéaire
- Vérification des accès (bornes, alignement)
- Gestion des erreurs (load/store non aligné, accès invalide)

### Semihosting (minimal)
- `SYS_WRITE0` : affichage de chaînes
- `SYS_WRITEC` : affichage d’un caractère
- Utilisé pour le programme **Hello World**

### Désassembleur
- Désassemblage RV32 lisible
- Utilisé pour le debug et l’affichage interactif

## Arborescence du projet

.
├── src/                # Code source C++
├── bin/                # Binaires générés (emu, disas)
├── scripts/            # Scripts de build et de tests
├── tests.zip           # Archive des jeux de tests
├── Dockerfile.l1
├── Dockerfile.l2
├── Dockerfile.l3
├── Dockerfile.l4
├── Makefile
├── sample.bin          # Binaire de démonstration simple
└── README.md

⚠️ Les tests ne sont **pas versionnés directement** : ils sont fournis via `tests.zip`.

## Prérequis

### Local
- `g++` (C++17)
- `make`
- `bash`
- `riscv64-unknown-elf-gcc` pour régénérer les bins de test
- Docker

## Build de l’émulateur

```bash
make clean
make -j
```

Binaire généré :

```sh
./bin/emu
```

## Gestion des tests

### Extraction des tests

Les jeux de tests sont fournis dans `tests.zip`.

Extraction automatique :

```bash
./scripts/unpack_tests.sh
```

Cela crée le dossier :

```
tests/
├── riscv-unit-tests/
└── examples-C/
```

---

## Lancer tous les tests (recommandé)

```bash
./scripts/test_all.sh
```

Ce script :

1. Compile l’émulateur
2. Extrait `tests.zip` si nécessaire
3. Lance tous les tests **RV32UI**
4. Lance tous les tests **RV32UM**
5. Exécute le **Hello World**

Sortie attendue :

```
ALL TESTS OK (L3 + L4)
```

---

## Tests unitaires RV32

Exécution seule des tests RISC-V :

```bash
./scripts/test_rv32.sh
```

Les tests validés :

* `rv32ui/*.bin`
* `rv32um/*.bin`

---

## Hello World (Livrable 4)

Test automatique :

```bash
./scripts/test_hello_world.sh
```

Sortie attendue :

```
Hello world
0xcafedeca
Done
```

---

## Utilisation manuelle de l’émulateur

### Exécuter un binaire simple

```bash
./bin/emu sample.bin -n 20
```

### Exécuter Hello World

```bash
./bin/emu tests/examples-C/hello_world/hello_world.bin \
  --load-addr 0x0 -r 0x100 -n 200000
```

### Mode interactif

Commandes disponibles :

```
step | s        exécute une instruction
continue | c    exécution continue
x/COUNT ADDR    dump mémoire
reset
exit | q
```

## Docker

### Build livrable 3

```bash
./scripts/unpack_tests.sh
docker build -f Dockerfile.l3 -t emulateur:l3 .
docker run --rm emulateur:l3 ./scripts/test_rv32.sh
```

### Build livrable 4

```bash
docker build -f Dockerfile.l4 -t emulateur:l4 .
docker run --rm emulateur:l4 ./scripts/test_all.sh
```