#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <cstdint>

// Affiche l'aide du programme
void print_usage(const char* program_name) {
    std::cout << "Un décodeur d'instruction RISC-V RV32I" << std::endl;
    std::cout << "Utilisation: " << program_name << " [OPTIONS] FICHIER_BIN" << std::endl;
    std::cout << "Arguments:" << std::endl;
    std::cout << "  FICHIER_BIN        Un fichier au format binaire contenant les instructions à décoder" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h                 Affiche ce message d'aide" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string filename;

    // Analyse des args
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else {
            filename = arg;
        }
    }

    if (filename.empty()) {
        std::cerr << "Erreur: Aucun fichier spécifié." << std::endl;
        print_usage(argv[0]);
        return 1;
    }

    // Ouverture du fichier en mode binaire
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Erreur: Impossible d'ouvrir le fichier " << filename << std::endl;
        return 1;
    }

    // Affichage de l'en-tête CSV
    std::cout << "offset, valeur, opcode, encoding" << std::endl;

    uint32_t instruction;
    uint32_t offset = 0;

    // Lecture mot par mot de 4 octets
    while (file.read(reinterpret_cast<char*>(&instruction), sizeof(instruction))) {

        std::cout << std::hex << std::setfill('0')
                  << std::setw(8) << offset << ","
                  << std::setw(8) << instruction << ","
                  << "X, X" // Temporaire
                  << std::endl;

        offset += 4;

    file.close();
    return 0;
}
