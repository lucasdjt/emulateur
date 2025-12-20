#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <climits>
#include "common.hpp"
#include "disas_api.hpp"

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
        << "  -n MAX            Nombre max d'instructions executees (defaut 1000000)\n"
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
    Stop,
    Error
};

static ExecStatus execute_one(CPU& cpu, Memory& mem, bool& force_step, std::string& err, bool allow_unaligned) { 
    (void)force_step;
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

    // Ecall
    if (op == 0x73 && insn == 0x00000073u) {
    cpu.pc = next_pc;
    return ExecStatus::Stop;
    }

    // Ebreak
    if (op == 0x73 && insn == 0x00100073u) {
        cpu.pc = next_pc;
        return ExecStatus::Stop;
    }


    // LUI
    if (op == 0x37) {
        cpu.set(rd(insn), (uint32_t)imm_U(insn));
        cpu.pc = next_pc;
        return ExecStatus::Ok;
    }
    
    // AUIPC
    if (op == 0x17) {
        cpu.set(rd(insn), (uint32_t)((int32_t)cpu.pc + imm_U(insn)));
        cpu.pc = next_pc;
        return ExecStatus::Ok;
    }

    // OP-IMM : addi, slti, sltiu, xori, ori, andi, slli, srli, srai
    // Note à moi-même : Vérifier srli, srai puis commit
    if (op == 0x13) {
        uint32_t f3 = funct3(insn);
        uint32_t f7 = funct7(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);

        int32_t imm  = imm_I(insn);
        uint32_t v1  = cpu.get(s1);
        uint32_t shamt = bits(insn, 24, 20) & 0x1F;

        switch (f3) {
            case 0x0: // addi
                cpu.set(d, (uint32_t)((int32_t)v1 + imm));
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x2: // slti (si)
                cpu.set(d, ((int32_t)v1 < imm) ? 1u : 0u);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x3: // sltiu (unsi)
                cpu.set(d, (v1 < (uint32_t)(int32_t)imm) ? 1u : 0u);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x4: // xori
                cpu.set(d, v1 ^ (uint32_t)imm);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x6: // ori
                cpu.set(d, v1 | (uint32_t)imm);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x7: // andi
                cpu.set(d, v1 & (uint32_t)imm);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x1: // slli
                cpu.set(d, v1 << shamt);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x5: // srli / srai (f7 différence)
                if (f7 == 0x00) { // srli
                    cpu.set(d, v1 >> shamt);
                    cpu.pc = next_pc;
                    return ExecStatus::Ok;
                }
                if (f7 == 0x20) { // srai
                    cpu.set(d, (uint32_t)((int32_t)v1 >> shamt));
                    cpu.pc = next_pc;
                    return ExecStatus::Ok;
                }
                err = "OP-IMM shift invalide (funct7)";
                return ExecStatus::Error;
        }

        err = "OP-IMM non supporte (funct3)";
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

        // OP (R-type)
    if (op == 0x33) {
        uint32_t f3 = funct3(insn);
        uint32_t f7 = funct7(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);
        uint32_t s2 = rs2(insn);

        uint32_t v1 = cpu.get(s1);
        uint32_t v2 = cpu.get(s2);

        // Extension M (RV32IM): funct7 == 0x01
        // Important: must be handled before the RV32I cases (e.g. f3==0x5 is SRL/SRA in RV32I but DIVU in RV32M).
        if (f7 == 0x01) {
            switch (f3) {
                case 0x0: { // MUL
                    int64_t a = (int64_t)(int32_t)v1;
                    int64_t b = (int64_t)(int32_t)v2;
                    cpu.set(d, (uint32_t)(a * b));
                    break;
                }
                case 0x1: { // MULH (signed * signed, high 32)
                    int64_t a = (int64_t)(int32_t)v1;
                    int64_t b = (int64_t)(int32_t)v2;
                    cpu.set(d, (uint32_t)((uint64_t)(a * b) >> 32));
                    break;
                }
                case 0x2: { // MULHSU (signed * unsigned, high 32)
                    int64_t  a = (int64_t)(int32_t)v1;
                    uint64_t b = (uint64_t)v2;
                    int64_t prod = a * (int64_t)b;
                    cpu.set(d, (uint32_t)((uint64_t)prod >> 32));
                    break;
                }
                case 0x3: { // MULHU (unsigned * unsigned, high 32)
                    uint64_t prod = (uint64_t)v1 * (uint64_t)v2;
                    cpu.set(d, (uint32_t)(prod >> 32));
                    break;
                }
                case 0x4: { // DIV (signed)
                    int32_t a = (int32_t)v1;
                    int32_t b = (int32_t)v2;
                    if (b == 0) cpu.set(d, 0xFFFFFFFFu);
                    else if (a == INT32_MIN && b == -1) cpu.set(d, (uint32_t)INT32_MIN);
                    else cpu.set(d, (uint32_t)(a / b));
                    break;
                }
                case 0x5: { // DIVU (unsigned)
                    uint32_t a = v1;
                    uint32_t b = v2;
                    if (b == 0) cpu.set(d, 0xFFFFFFFFu);
                    else cpu.set(d, a / b);
                    break;
                }
                case 0x6: { // REM (signed)
                    int32_t a = (int32_t)v1;
                    int32_t b = (int32_t)v2;
                    if (b == 0) cpu.set(d, (uint32_t)a);
                    else if (a == INT32_MIN && b == -1) cpu.set(d, 0u);
                    else cpu.set(d, (uint32_t)(a % b));
                    break;
                }
                case 0x7: { // REMU (unsigned)
                    uint32_t a = v1;
                    uint32_t b = v2;
                    if (b == 0) cpu.set(d, a);
                    else cpu.set(d, a % b);
                    break;
                }
                default:
                    err = "OP invalide (extension M)";
                    return ExecStatus::Error;
            }
            cpu.pc = next_pc;
            return ExecStatus::Ok;
        }

        switch (f3) {
            case 0x0: // add/sub
                if (f7 == 0x00) cpu.set(d, v1 + v2);
                else if (f7 == 0x20) cpu.set(d, v1 - v2);
                else { err = "OP invalide (add/sub)"; return ExecStatus::Error; }
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x1: // sll
                cpu.set(d, v1 << (v2 & 0x1F));
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x2: // slt (signed)
                cpu.set(d, ((int32_t)v1 < (int32_t)v2) ? 1u : 0u);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x3: // sltu (unsigned)
                cpu.set(d, (v1 < v2) ? 1u : 0u);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x4: // xor
                cpu.set(d, v1 ^ v2);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x5: // srl/sra
                if (f7 == 0x00) cpu.set(d, v1 >> (v2 & 0x1F));                 // srl
                else if (f7 == 0x20) cpu.set(d, (uint32_t)((int32_t)v1 >> (v2 & 0x1F))); // sra
                else { err = "OP invalide (srl/sra)"; return ExecStatus::Error; }
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x6: // or
                cpu.set(d, v1 | v2);
                cpu.pc = next_pc;
                return ExecStatus::Ok;

            case 0x7: // and
                cpu.set(d, v1 & v2);
                cpu.pc = next_pc;
                return ExecStatus::Ok;
        }

        err = "OP non supporte";
        return ExecStatus::Error;
    }

    // LOAD (I-type)
    if (op == 0x03) {
        uint32_t f3 = funct3(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t  imm = imm_I(insn);

        uint32_t addr = (uint32_t)((int32_t)cpu.get(s1) + imm);

        if ((f3 == 0x1 || f3 == 0x5) && (addr % 2 != 0) && !allow_unaligned) { err = "LH/LHU non aligne"; return ExecStatus::Error; }
        if (f3 == 0x2 && (addr % 4 != 0) && !allow_unaligned) { err = "LW non aligne"; return ExecStatus::Error; }

        uint8_t  b = 0;
        uint16_t h = 0;
        uint32_t w = 0;

        switch (f3) {
            case 0x0: // lb
                if (!mem.read8(addr, b)) { err = "LB hors memoire"; return ExecStatus::Error; }
                cpu.set(d, (uint32_t)(int32_t)(int8_t)b);
                break;

            case 0x1: // lh
                if (allow_unaligned && (addr % 2 != 0)) {
                    uint8_t lo=0, hi=0;
                    if (!mem.read8(addr, lo) || !mem.read8(addr+1, hi)) { err = "LH hors memoire"; return ExecStatus::Error; }
                    h = (uint16_t)lo | ((uint16_t)hi << 8);
                } else {
                    if (!mem.read16(addr, h)) { err = "LH hors memoire"; return ExecStatus::Error; }
                }
                cpu.set(d, (uint32_t)(int32_t)(int16_t)h);
                break;

            case 0x2: // lw
                if (allow_unaligned && (addr % 4 != 0)) {
                    uint8_t b0=0,b1=0,b2=0,b3=0;
                    if (!mem.read8(addr,b0) || !mem.read8(addr+1,b1) || !mem.read8(addr+2,b2) || !mem.read8(addr+3,b3)) { err = "LW hors memoire"; return ExecStatus::Error; }
                    w = (uint32_t)b0 | ((uint32_t)b1<<8) | ((uint32_t)b2<<16) | ((uint32_t)b3<<24);
                } else {
                    if (!mem.read32(addr, w)) { err = "LW hors memoire"; return ExecStatus::Error; }
                }
                cpu.set(d, w);
                break;

            case 0x4: // lbu
                if (!mem.read8(addr, b)) { err = "LBU hors memoire"; return ExecStatus::Error; }
                cpu.set(d, (uint32_t)b);
                break;

            case 0x5: // lhu
                if (allow_unaligned && (addr % 2 != 0)) {
                    uint8_t lo=0, hi=0;
                    if (!mem.read8(addr, lo) || !mem.read8(addr+1, hi)) { err = "LHU hors memoire"; return ExecStatus::Error; }
                    h = (uint16_t)lo | ((uint16_t)hi << 8);
                } else {
                    if (!mem.read16(addr, h)) { err = "LHU hors memoire"; return ExecStatus::Error; }
                }
                cpu.set(d, (uint32_t)h);
                break;

            default:
                err = "LOAD non supporte";
                return ExecStatus::Error;
        }

        cpu.pc = next_pc;
        return ExecStatus::Ok;
    }

    // STORE (S-type)
    if (op == 0x23) {
        uint32_t f3 = funct3(insn);
        uint32_t s1 = rs1(insn);
        uint32_t s2 = rs2(insn);
        int32_t  imm = imm_S(insn);

        uint32_t addr = (uint32_t)((int32_t)cpu.get(s1) + imm);
        uint32_t v2 = cpu.get(s2);

        if (f3 == 0x1 && (addr % 2 != 0) && !allow_unaligned) { err = "SH non aligne"; return ExecStatus::Error; }
        if (f3 == 0x2 && (addr % 4 != 0) && !allow_unaligned) { err = "SW non aligne"; return ExecStatus::Error; }

        switch (f3) {
            case 0x0: // sb
                if (!mem.write8(addr, (uint8_t)(v2 & 0xFF))) { err = "SB hors memoire"; return ExecStatus::Error; }
                break;

            case 0x1: // sh
                if (allow_unaligned && (addr % 2 != 0)) {
                    uint16_t vv = (uint16_t)(v2 & 0xFFFF);
                    if (!mem.write8(addr, (uint8_t)(vv & 0xFF)) || !mem.write8(addr+1, (uint8_t)((vv >> 8) & 0xFF))) { err = "SH hors memoire"; return ExecStatus::Error; }
                } else {
                    if (!mem.write16(addr, (uint16_t)(v2 & 0xFFFF))) { err = "SH hors memoire"; return ExecStatus::Error; }
                }
                break;

            case 0x2: // sw
                if (allow_unaligned && (addr % 4 != 0)) {
                    uint32_t vv = v2;
                    if (!mem.write8(addr, (uint8_t)(vv & 0xFF))
                        || !mem.write8(addr+1, (uint8_t)((vv >> 8) & 0xFF))
                        || !mem.write8(addr+2, (uint8_t)((vv >> 16) & 0xFF))
                        || !mem.write8(addr+3, (uint8_t)((vv >> 24) & 0xFF))) { err = "SW hors memoire"; return ExecStatus::Error; }
                } else {
                    if (!mem.write32(addr, v2)) { err = "SW hors memoire"; return ExecStatus::Error; }
                }
                break;

            default:
                err = "STORE non supporte";
                return ExecStatus::Error;
        }

        cpu.pc = next_pc;
        return ExecStatus::Ok;
    }

    // BRANCH (B-type)
    if (op == 0x63) {
        uint32_t f3 = funct3(insn);
        uint32_t s1 = rs1(insn);
        uint32_t s2 = rs2(insn);
        int32_t  off = imm_B(insn);

        uint32_t v1 = cpu.get(s1);
        uint32_t v2 = cpu.get(s2);

        bool take = false;
        switch (f3) {
            case 0x0: take = (v1 == v2); break;                         // beq
            case 0x1: take = (v1 != v2); break;                         // bne
            case 0x4: take = ((int32_t)v1 < (int32_t)v2); break;        // blt
            case 0x5: take = ((int32_t)v1 >= (int32_t)v2); break;       // bge
            case 0x6: take = (v1 < v2); break;                          // bltu
            case 0x7: take = (v1 >= v2); break;                         // bgeu
            default:
                err = "BRANCH non supporte";
                return ExecStatus::Error;
        }

        cpu.pc = take ? (uint32_t)((int32_t)cpu.pc + off) : next_pc;
        return ExecStatus::Ok;
    }

    std::ostringstream oss;
    oss << std::hex << op;
    err = "Instruction inconnue (opcode=0x" + oss.str() + ")";
    return ExecStatus::Error;
}

static bool step_shell(CPU& cpu, Memory& mem, uint32_t reset_addr,
                       bool& running, bool& step_mode, bool& do_exec) {
    do_exec = false;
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
    if (line == "c" || line == "continue") { step_mode = false; do_exec = true; return true; }
    if (line == "s" || line == "step" || line.empty()) { step_mode = true; do_exec = true; return true; }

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
    uint64_t max_steps = 1000000;

    std::string filename;
    bool tests_mode = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-h") { print_usage(argv[0]); return 0; }
        else if (a == "-s") { start_step = true; 
        } else if (a == "-n" && i + 1 < argc) {
            uint32_t v = 0;
            if (!parse_u32(argv[++i], v) || v == 0) {
                std::cerr << "Erreur: -n MAX invalide\n";
                return 1;
            }
            max_steps = v;
        } else if (a == "-m" && i + 1 < argc) {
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
        } else if (a == "--tests" || a == "--non-interactive") {
            tests_mode = true;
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
    uint64_t steps = 0;

    while (running) {
        if (step_mode) {
            if (tests_mode) {
                step_mode = false;
            }
            bool do_exec = false;
            if (!step_shell(cpu, mem, reset_addr, running, step_mode, do_exec)) break;
            if (!running) break;
            if (!do_exec) continue;
        }

        bool force_step = false;
        std::string err;
        if (steps >= max_steps) {
            std::cerr << "[Erreur] Limite d'instructions atteinte (-n " << std::dec << max_steps << ")\n";
            return 2;
        }
        steps++;

        ExecStatus st = execute_one(cpu, mem, force_step, err, tests_mode);

        if (st == ExecStatus::Error) {
            std::cerr << "[Erreur] " << err << "\n";
            if (tests_mode) {
                return 1;
            }
            step_mode = true;
            continue;
        }

        if (st == ExecStatus::Stop) {
            return 0;
        }

        if (force_step) step_mode = true;
    }

    return 0;
}