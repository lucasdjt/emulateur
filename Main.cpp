#include <iostream>
#include <string>
#include <vector>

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

    // Analyse simple des arguments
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

    std::cout << "Fichier à décoder : " << filename << std::endl; // Temporaire pour vérifier
    return 0;
}
