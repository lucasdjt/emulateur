#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <cstdint>
#include "common.hpp"
#include "disas_api.hpp"

static void print_usage(const char* program_name) {
    std::cout << "Un désassembleur RISC-V pour le jeu d'instruction RV32I\n";
    std::cout << "Utilisation: " << program_name << " [OPTIONS] FICHIER_BIN\n";
    std::cout << "Arguments:\n";
    std::cout << "  FICHIER_BIN        Un fichier contenant les instructions à désassembler\n";
    std::cout << "Options:\n";
    std::cout << "  -h                 Affiche ce message d'aide\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) { print_usage(argv[0]); return 1; }

    std::string filename;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h") { print_usage(argv[0]); return 0; }
        filename = arg;
    }
    if (filename.empty()) { std::cerr << "Erreur: Aucun fichier spécifié.\n"; return 1; }

    std::ifstream file(filename, std::ios::binary);
    if (!file) { std::cerr << "Erreur: Impossible d'ouvrir " << filename << "\n"; return 1; }

    uint32_t insn = 0;
    uint32_t off = 0;

    while (file.read(reinterpret_cast<char*>(&insn), sizeof(insn))) {
        AsmLine a = disas_one(insn);

        std::cout << std::hex << std::nouppercase << std::setfill('0') << std::setw(8) << off
                  << ": " << a.text;

        if (a.has_imm) std::cout << hex_imm_comment(a.imm);

        std::cout << "\n";
        off += 4;
    }

    return 0;
}