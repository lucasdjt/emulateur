#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <cstdint>

// Affiche l'aide du programme
static void print_usage(const char* program_name) {
    std::cout << "Un décodeur d'instruction RISC-V RV32I\n";
    std::cout << "Utilisation: " << program_name << " [OPTIONS] FICHIER_BIN\n";
    std::cout << "Arguments:\n";
    std::cout << "  FICHIER_BIN        Un fichier au format binaire contenant les instructions à décoder\n";
    std::cout << "Options:\n";
    std::cout << "  -h                 Affiche ce message d'aide\n";
}

// Détermine le nom d'opcode (famille) et le type d'encodage
static void get_instruction_info(uint8_t opcode, std::string &name, std::string &type) {
    switch (opcode) {
        case 0x63: name = "BRANCH";   type = "S_B"; break; // 1100011
        case 0x67: name = "JALR";     type = "I";   break; // 1100111
        case 0x03: name = "LOAD";     type = "I";   break; // 0000011
        case 0x0F: name = "MISC-MEM"; type = "I";   break; // 0001111
        case 0x13: name = "OP-IMM";   type = "I";   break; // 0010011
        case 0x73: name = "SYSTEM";   type = "I";   break; // 1110011
        case 0x6F: name = "JAL";      type = "U_J"; break; // 1101111
        case 0x33: name = "OP";       type = "R";   break; // 0110011
        case 0x23: name = "STORE";    type = "S";   break; // 0100011
        case 0x17: name = "AUIPC";    type = "U";   break; // 0010111
        case 0x37: name = "LUI";      type = "U";   break; // 0110111
        default:   name = "UNKNOWN";  type = "UNKNOWN"; break;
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
        std::cerr << "Erreur: Aucun fichier spécifié.\n";
        return 1;
    }

    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Erreur: Impossible d'ouvrir le fichier " << filename << "\n";
        return 1;
    }

    // En-tête CSV sur stdout
    std::cout << "offset,valeur,opcode,encoding\n";

    uint32_t instruction = 0;
    uint32_t offset = 0;

    while (file.read(reinterpret_cast<char*>(&instruction), sizeof(instruction))) {
        uint8_t opcode = static_cast<uint8_t>(instruction & 0x7F);

        std::string opname, encoding;
        get_instruction_info(opcode, opname, encoding);

        // Hex sans 0x, 8 digits
        std::cout << std::hex << std::nouppercase << std::setfill('0')
                  << std::setw(8) << offset << ","
                  << std::setw(8) << instruction << ","
                  << opname << ","
                  << encoding
                  << "\n";

        offset += 4;
    }

    return 0;
}