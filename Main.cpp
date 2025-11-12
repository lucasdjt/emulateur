#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <cstdint>

// Structure pour stocker le résultat du décodage partiel
struct InstructionInfo {
    std::string name;
    std::string encoding;
};

// Affiche l'aide du programme
void print_usage(const char* program_name) {
    std::cout << "Un décodeur d'instruction RISC-V RV32I" << std::endl;
    std::cout << "Utilisation: " << program_name << " [OPTIONS] FICHIER_BIN" << std::endl;
    std::cout << "Arguments:" << std::endl;
    std::cout << "  FICHIER_BIN        Un fichier au format binaire contenant les instructions à décoder" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h                 Affiche ce message d'aide" << std::endl;
}

// Extrait l'opcode et renvoie les infos correspondantes (Tableau 2.1)
InstructionInfo decode_instruction(uint32_t inst) {
    // L'opcode est sur les 7 bits de poids faible
    uint32_t opcode = inst & 0x7F;

    InstructionInfo info;

    switch (opcode) {
        case 0x37: // 0110111
            info.name = "LUI";
            info.encoding = "U";
            break;
        case 0x17: // 0010111
            info.name = "AUIPC";
            info.encoding = "U";
            break;
        case 0x6F: // 1101111
            info.name = "JAL";
            info.encoding = "U_J";
            break;
        case 0x67: // 1100111
            info.name = "JALR";
            info.encoding = "I";
            break;
        case 0x63: // 1100011
            info.name = "BRANCH";
            info.encoding = "S_B";
            break;
        case 0x03: // 0000011
            info.name = "LOAD";
            info.encoding = "I";
            break;
        case 0x23: // 0100011
            info.name = "STORE";
            info.encoding = "S";
            break;
        case 0x13: // 0010011
            info.name = "OP-IMM";
            info.encoding = "I";
            break;
        case 0x33: // 0110011
            info.name = "OP";
            info.encoding = "R";
            break;
        case 0x0F: // 0001111
            info.name = "MISC-MEM";
            info.encoding = "I";
            break;
        case 0x73: // 1110011
            info.name = "SYSTEM";
            info.encoding = "I";
            break;
        default:
            info.name = "UNKNOWN";
            info.encoding = "UNKNOWN";
            break;
    }
    return info;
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

    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Erreur: Impossible d'ouvrir le fichier " << filename << std::endl;
        return 1;
    }

    // Entête du CSV
    std::cout << "offset, valeur, opcode, encoding" << std::endl;

    uint32_t instruction;
    uint32_t offset = 0;

    // Lecture boucle principale
    while (file.read(reinterpret_cast<char*>(&instruction), sizeof(instruction))) {
        InstructionInfo info = decode_instruction(instruction);

        std::cout << std::hex << std::setfill('0');
        std::cout << std::setw(8) << offset << ",";
        std::cout << std::setw(8) << instruction << ",";
        std::cout << " " << info.name << ", " << info.encoding << std::endl;

        offset += 4;
    }

    file.close();
    return 0;
}
