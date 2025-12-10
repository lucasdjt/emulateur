#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include "common.hpp"

static bool parse_u32(const std::string& s, uint32_t& out) {
    char* end = nullptr;
    unsigned long v = std::strtoul(s.c_str(), &end, 0);
    if (!end || *end != '\0') return false;
    out = static_cast<uint32_t>(v);
    return true;
}

static void print_usage(const char* prog) {
    std::cout
        << "Un emulateur RISC-V RV32I (Livrable 3)\n"
        << "Utilisation: " << prog << " [OPTIONS] FICHIER_BIN\n"
        << "Options:\n"
        << "  -h                Affiche cette aide\n"
        << "  -m SIZE           Taille memoire en octets (defaut 524288)\n"
        << "  -r RESET          Adresse de reset PC (defaut 0)\n"
        << "  -s                Demarre en mode pas-a-pas\n";
}

struct Memory {
    std::vector<uint8_t> mem;

    explicit Memory(size_t size) : mem(size, 0) {}

    bool in_bounds(uint32_t addr, uint32_t size) const {
        uint64_t end = (uint64_t)addr + (uint64_t)size;
        return end <= mem.size();
    }

    bool read8(uint32_t addr, uint8_t& v) const {
        if (!in_bounds(addr, 1)) return false;
        v = mem[addr];
        return true;
    }

    bool read16(uint32_t addr, uint16_t& v) const {
        if (!in_bounds(addr, 2)) return false;
        v = (uint16_t)mem[addr]
          | ((uint16_t)mem[addr + 1] << 8);
        return true;
    }

    bool read32(uint32_t addr, uint32_t& v) const {
        if (!in_bounds(addr, 4)) return false;
        v = (uint32_t)mem[addr]
          | ((uint32_t)mem[addr + 1] << 8)
          | ((uint32_t)mem[addr + 2] << 16)
          | ((uint32_t)mem[addr + 3] << 24);
        return true;
    }

    bool write8(uint32_t addr, uint8_t v) {
        if (!in_bounds(addr, 1)) return false;
        mem[addr] = v;
        return true;
    }

    bool write16(uint32_t addr, uint16_t v) {
        if (!in_bounds(addr, 2)) return false;
        mem[addr]     = (uint8_t)(v & 0xFF);
        mem[addr + 1] = (uint8_t)((v >> 8) & 0xFF);
        return true;
    }

    bool write32(uint32_t addr, uint32_t v) {
        if (!in_bounds(addr, 4)) return false;
        mem[addr]     = (uint8_t)(v & 0xFF);
        mem[addr + 1] = (uint8_t)((v >> 8) & 0xFF);
        mem[addr + 2] = (uint8_t)((v >> 16) & 0xFF);
        mem[addr + 3] = (uint8_t)((v >> 24) & 0xFF);
        return true;
    }
};

struct CPU {
    uint32_t regs[32]{};
    uint32_t pc = 0;

    void reset(uint32_t reset_pc) {
        std::memset(regs, 0, sizeof(regs));
        pc = reset_pc;
    }

    uint32_t get(uint32_t r) const {
        return (r == 0) ? 0u : regs[r];
    }

    void set(uint32_t r, uint32_t v) {
        if (r == 0) return;
        regs[r] = v;
    }
};

struct AsmLine {
    std::string text;
    bool has_imm = false;
    int32_t imm = 0;
};

// Création d'un disas.cpp interne pour tester comme si c'était le désassembleur car je n'ai pas vu comment réaliser un héritage / extends en C++
static AsmLine disas_one(uint32_t insn) {
    AsmLine out;
    uint32_t op = opcode(insn);

    // OP-IMM
    if (op == 0x13) {
        uint32_t f3 = funct3(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t imm = imm_I(insn);
        switch (f3) {
            case 0x0: out.text = "addi " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm); out.has_imm=true; out.imm=imm; return out;
            case 0x7: out.text = "andi " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm); out.has_imm=true; out.imm=imm; return out;
            case 0x6: out.text = "ori "  + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm); out.has_imm=true; out.imm=imm; return out;
            case 0x4: out.text = "xori " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm); out.has_imm=true; out.imm=imm; return out;
            case 0x2: out.text = "slti " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm); out.has_imm=true; out.imm=imm; return out;
            case 0x3: out.text = "sltiu "+ xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm); out.has_imm=true; out.imm=imm; return out;
            case 0x1: {
                uint32_t shamt = bits(insn, 24, 20);
                out.text = "slli " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string((int32_t)shamt);
                out.has_imm=true; out.imm=(int32_t)shamt; return out;
            }
            case 0x5: {
                uint32_t f7 = funct7(insn);
                uint32_t shamt = bits(insn, 24, 20);
                if (f7 == 0x00) out.text = "srli " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string((int32_t)shamt);
                else if (f7 == 0x20) out.text = "srai " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string((int32_t)shamt);
                else out.text = "unknown";
                out.has_imm=true; out.imm=(int32_t)shamt; return out;
            }
        }
        out.text = "unknown"; return out;
    }

    // LUI
    if (op == 0x37) {
        uint32_t d = rd(insn);
        int32_t imm = imm_U(insn);
        out.text = "lui " + xreg(d) + ", " + std::to_string(imm);
        out.has_imm=true; out.imm=imm; return out;
    }

    // AUIPC
    if (op == 0x17) {
        uint32_t d = rd(insn);
        int32_t imm = imm_U(insn);
        out.text = "auipc " + xreg(d) + ", " + std::to_string(imm);
        out.has_imm=true; out.imm=imm; return out;
    }

    // JAL
    if (op == 0x6F) {
        uint32_t d = rd(insn);
        int32_t imm = imm_J(insn);
        out.text = "jal " + xreg(d) + ", " + std::to_string(imm);
        out.has_imm=true; out.imm=imm; return out;
    }

    // JALR
    if (op == 0x67) {
        uint32_t d = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t imm = imm_I(insn);
        out.text = "jalr " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
        out.has_imm=true; out.imm=imm; return out;
    }

    // SYSTEM
    if (op == 0x73) {
        if (insn == 0x00000073u) { out.text = "ecall"; return out; }
        if (insn == 0x00100073u) { out.text = "ebreak"; return out; }
        out.text = "system"; return out;
    }

    // MISC-MEM
    if (op == 0x0F) {
        if (funct3(insn) == 0x0) { out.text = "fence"; return out; }
        out.text = "unknown"; return out;
    }

    out.text = "unknown";
    return out;
}

static void dump_regs(const CPU& cpu) {
    for (int i = 0; i < 32; i += 4) {
        for (int j = 0; j < 4; ++j) {
            int r = i + j;
            std::cout << "x" << std::dec << std::setw(2) << std::setfill('0') << r << "="
                      << "0x" << std::hex << std::setw(8) << std::setfill('0') << cpu.get(r) << "  ";
        }
        std::cout << "\n";
    }
}

static void dump_mem_hex(const Memory& mem, uint32_t addr, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t b = 0;
        if (!mem.read8(addr + i, b)) {
            std::cout << "\n[Erreur] Lecture memoire hors limites a 0x"
                      << std::hex << (addr + i) << "\n";
            return;
        }
        if (i % 16 == 0) {
            std::cout << "\n0x" << std::hex << std::setw(8) << std::setfill('0') << (addr + i) << ": ";
        }
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)b << " ";
    }
    std::cout << "\n";
}

enum class ExecStatus {
    Ok,
    Ebreak,
    Error
};

static ExecStatus execute_one(CPU& cpu, Memory& mem, bool& force_step, std::string& err) {
    if (cpu.pc % 4 != 0) {
        std::ostringstream oss;
        oss << std::hex << cpu.pc;
        err = "PC non aligne: 0x" + oss.str();
        return ExecStatus::Error;
    }

    uint32_t insn = 0;
    if (!mem.read32(cpu.pc, insn)) {
        std::ostringstream oss;
        oss << "Fetch hors memoire a pc=0x" << std::hex << cpu.pc;
        err = oss.str();
        return ExecStatus::Error;
    }

    uint32_t op = opcode(insn);
    uint32_t next_pc = cpu.pc + 4;

    if (op == 0x0F) { cpu.pc = next_pc; return ExecStatus::Ok; }
    if (op == 0x73 && insn == 0x00000073u) { cpu.pc = next_pc; return ExecStatus::Ok; } // ecall

    if (op == 0x73 && insn == 0x00100073u) {
        force_step = true;
        cpu.pc = next_pc;
        return ExecStatus::Ebreak;
    }

    // LUI
    if (op == 0x37) {
        cpu.set(rd(insn), (uint32_t)imm_U(insn));
        cpu.pc = next_pc;
        return ExecStatus::Ok;
    }

    // OP-IMM subset: addi, slli, srai (enough for sample)
    if (op == 0x13) {
        uint32_t f3 = funct3(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);

        int32_t imm = imm_I(insn);
        uint32_t v1 = cpu.get(s1);

        if (f3 == 0x0) { // addi
            cpu.set(d, (uint32_t)((int32_t)v1 + imm));
            cpu.pc = next_pc;
            return ExecStatus::Ok;
        }

        if (f3 == 0x1) { // slli
            uint32_t shamt = bits(insn, 24, 20) & 0x1F;
            cpu.set(d, v1 << shamt);
            cpu.pc = next_pc;
            return ExecStatus::Ok;
        }

        if (f3 == 0x5) { // srli/srai
            uint32_t f7 = funct7(insn);
            uint32_t shamt = bits(insn, 24, 20) & 0x1F;
            if (f7 == 0x20) { // srai
                cpu.set(d, (uint32_t)((int32_t)v1 >> shamt));
                cpu.pc = next_pc;
                return ExecStatus::Ok;
            }
            if (f7 == 0x00) { // srli
                cpu.set(d, v1 >> shamt);
                cpu.pc = next_pc;
                return ExecStatus::Ok;
            }
        }

        err = "OP-IMM non supporte (pour l'instant)";
        return ExecStatus::Error;
    }

    // JAL
    if (op == 0x6F) {
        uint32_t d = rd(insn);
        int32_t imm = imm_J(insn);
        cpu.set(d, next_pc);
        cpu.pc = (uint32_t)((int32_t)cpu.pc + imm);
        return ExecStatus::Ok;
    }

    // JALR
    if (op == 0x67) {
        uint32_t d = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t imm = imm_I(insn);
        uint32_t target = (uint32_t)((int32_t)cpu.get(s1) + imm);
        target &= ~1u;
        cpu.set(d, next_pc);
        cpu.pc = target;
        return ExecStatus::Ok;
    }

    std::ostringstream oss;
    oss << std::hex << op;
    err = "Instruction inconnue (opcode=0x" + oss.str() + ")";
    return ExecStatus::Error;
}

static bool step_shell(CPU& cpu, Memory& mem, uint32_t reset_addr, bool& running, bool& step_mode) {
    uint32_t insn = 0;
    if (mem.read32(cpu.pc, insn)) {
        AsmLine a = disas_one(insn);
        std::cout << "\nPC=0x" << std::hex << std::setw(8) << std::setfill('0') << cpu.pc
                  << "  INS=0x" << std::hex << std::setw(8) << std::setfill('0') << insn
                  << "  " << a.text;
        if (a.has_imm) std::cout << hex_imm_comment(a.imm);
        std::cout << "\n";
    } else {
        std::cout << "\nPC=0x" << std::hex << cpu.pc << "  [fetch impossible]\n";
    }

    dump_regs(cpu);

    std::cout << "\n(cmd: step|s, continue|c, x/COUNT ADDR, reset, exit|q) > ";
    std::string line;
    if (!std::getline(std::cin, line)) return false;

    while (!line.empty() && (line.back()=='\r' || line.back()=='\n' || line.back()==' ' || line.back()=='\t')) line.pop_back();

    if (line == "q" || line == "exit") { running = false; return true; }
    if (line == "c" || line == "continue") { step_mode = false; return true; }
    if (line == "s" || line == "step" || line.empty()) { step_mode = true; return true; }

    if (line == "reset") {
        cpu.reset(reset_addr);
        std::cout << "[reset] PC=0x" << std::hex << reset_addr << "\n";
        step_mode = true;
        return true;
    }

    if (line.rfind("x/", 0) == 0) {
        std::istringstream iss(line);
        std::string xpart, addr_s;
        iss >> xpart >> addr_s;

        uint32_t count = 0;
        uint32_t addr = 0;

        std::string count_s = xpart.substr(2);
        if (!parse_u32(count_s, count) || !parse_u32(addr_s, addr)) {
            std::cout << "[Erreur] Syntaxe: x/COUNT ADDR (ADDR en decimal ou 0x...)\n";
            return true;
        }
        dump_mem_hex(mem, addr, count);
        return true;
    }

    std::cout << "[Erreur] Commande inconnue.\n";
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2) { print_usage(argv[0]); return 1; }

    size_t mem_size = 512 * 1024;
    uint32_t reset_addr = 0;
    bool start_step = false;

    std::string filename;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-h") { print_usage(argv[0]); return 0; }
        else if (a == "-s") { start_step = true; }
        else if (a == "-m" && i + 1 < argc) {
            uint32_t v = 0;
            if (!parse_u32(argv[++i], v) || v == 0) {
                std::cerr << "Erreur: -m SIZE invalide\n";
                return 1;
            }
            mem_size = (size_t)v;
        } else if (a == "-r" && i + 1 < argc) {
            uint32_t v = 0;
            if (!parse_u32(argv[++i], v)) {
                std::cerr << "Erreur: -r RESET invalide\n";
                return 1;
            }
            reset_addr = v;
        } else {
            filename = a;
        }
    }

    if (filename.empty()) { std::cerr << "Erreur: Aucun fichier specifie.\n"; return 1; }

    Memory mem(mem_size);
    CPU cpu;
    cpu.reset(reset_addr);

    {
        std::ifstream f(filename, std::ios::binary);
        if (!f) { std::cerr << "Erreur: Impossible d'ouvrir " << filename << "\n"; return 1; }

        std::vector<uint8_t> buf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (buf.size() > mem.mem.size()) {
            std::cerr << "Erreur: binaire trop gros (" << buf.size() << " bytes) pour memoire (" << mem.mem.size() << " bytes)\n";
            return 1;
        }
        std::copy(buf.begin(), buf.end(), mem.mem.begin());
    }

    bool running = true;
    bool step_mode = start_step;

    while (running) {
        if (step_mode) {
            if (!step_shell(cpu, mem, reset_addr, running, step_mode)) break;
            if (!running) break;
        }

        bool force_step = false;
        std::string err;
        ExecStatus st = execute_one(cpu, mem, force_step, err);

        if (st == ExecStatus::Error) {
            std::cerr << "[Erreur] " << err << "\n";
            step_mode = true;
            continue;
        }

        if (st == ExecStatus::Ebreak) {
            step_mode = true;
        }

        if (force_step) step_mode = true;
    }

    return 0;
}