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

// Fonction pour déterminer le type d'encodage selon l'opcode
std::string get_encoding_type(uint8_t opcode) {
    switch (opcode) {
        case 0x33: return "R-type";
        case 0x03: case 0x13: case 0x67: case 0x73: return "I-type";
        case 0x23: return "S-type";
        case 0x63: return "B-type";
        case 0x37: case 0x17: return "U-type";
        case 0x6F: return "J-type";
        default: return "Unknown";
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string filename;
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
        return 1;
    }

    // Ouverture du fichier source (binaire)
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Erreur: Impossible d'ouvrir le fichier " << filename << std::endl;
        return 1;
    }

    // Création du fichier CSV de sortie
    std::string output_name = "output.csv";
    std::ofstream csv_file(output_name);
    if (!csv_file) {
        std::cerr << "Erreur: Impossible de créer le fichier CSV." << std::endl;
        return 1;
    }

    // Écriture de l'en-tête dans la console ET dans le fichier CSV
    std::string header = "offset,valeur,opcode,encoding";
    std::cout << header << std::endl;
    csv_file << header << std::endl;

    uint32_t instruction;
    uint32_t offset = 0;

    // Lecture mot par mot (4 octets)
    while (file.read(reinterpret_cast<char*>(&instruction), sizeof(instruction))) {

        uint8_t opcode = instruction & 0x7F;
        std::string encoding = get_encoding_type(opcode);

        auto format_line = [&](std::ostream& os) {
            os << "0x" << std::hex << std::setfill('0') << std::setw(8) << offset << ","
               << "0x" << std::setw(8) << instruction << ","
               << "0x" << std::setw(2) << static_cast<int>(opcode) << ","
               << encoding;
        };

        // Écriture fichier CSV
        format_line(csv_file);
        csv_file << "\n";

        offset += 4;
    }

    file.close();
    csv_file.close();

    std::cout << "\nDécodage terminé. Fichier enregistré sous : " << output_name << std::endl;

    return 0;
}
