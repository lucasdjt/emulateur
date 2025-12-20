#include "disas_api.hpp"
#include "common.hpp"
#include <string>

AsmLine disas_one(uint32_t insn) {
    AsmLine out;

    uint32_t op = opcode(insn);

    // --- OP-IMM (0x13) ---
    if (op == 0x13) {
        uint32_t f3 = funct3(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t imm = imm_I(insn);

        switch (f3) {
            case 0x0: // addi
                out.text = "addi " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
                out.has_imm = true; out.imm = imm;
                return out;

            case 0x2: // slti
                out.text = "slti " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
                out.has_imm = true; out.imm = imm;
                return out;

            case 0x3: // sltiu
                out.text = "sltiu " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
                out.has_imm = true; out.imm = imm;
                return out;

            case 0x4: // xori
                out.text = "xori " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
                out.has_imm = true; out.imm = imm;
                return out;

            case 0x6: // ori
                out.text = "ori " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
                out.has_imm = true; out.imm = imm;
                return out;

            case 0x7: // andi
                out.text = "andi " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
                out.has_imm = true; out.imm = imm;
                return out;

            case 0x1: { // slli
                uint32_t shamt = bits(insn, 24, 20);
                out.text = "slli " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string((int32_t)shamt);
                out.has_imm = true; out.imm = shamt;
                return out;
            }

            case 0x5: { // srli / srai
                uint32_t f7 = funct7(insn);
                uint32_t shamt = bits(insn, 24, 20) & 0x1F;

                if (f7 == 0x00) {
                    out.text = "srli " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string((int32_t)shamt);
                } else if (f7 == 0x20) {
                    out.text = "srai " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string((int32_t)shamt);
                } else {
                    out.text = "unknown";
                    return out;
                }

                out.has_imm = true;
                out.imm = (int32_t)shamt;
                return out;
            }
        }

        out.text = "unknown";
        return out;
    }

    // --- LUI (0x37) ---
    if (op == 0x37) {
        uint32_t d = rd(insn);
        int32_t imm = imm_U(insn);
        out.text = "lui " + xreg(d) + ", " + std::to_string(imm);
        out.has_imm = true; out.imm = imm;
        return out;
    }

    // --- JAL (0x6F) ---
    if (op == 0x6F) {
        uint32_t d = rd(insn);
        int32_t imm = imm_J(insn);
        out.text = "jal " + xreg(d) + ", " + std::to_string(imm);
        out.has_imm = true; out.imm = imm;
        return out;
    }

    // --- JALR (0x67) ---
    if (op == 0x67) {
        uint32_t d = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t imm = imm_I(insn);
        out.text = "jalr " + xreg(d) + ", " + xreg(s1) + ", " + std::to_string(imm);
        out.has_imm = true; out.imm = imm;
        return out;
    }

    // --- SYSTEM (0x73): ecall/ebreak ---
    if (op == 0x73) {
        // ecall: 0x00000073 ; ebreak: 0x00100073
        if (insn == 0x00000073u) { out.text = "ecall"; return out; }
        if (insn == 0x00100073u) { out.text = "ebreak"; return out; }
        out.text = "system";
        return out;
    }

    // --- OP (0x33) : R-type ---
    if (op == 0x33) {
        uint32_t f3 = funct3(insn);
        uint32_t f7 = funct7(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);
        uint32_t s2 = rs2(insn);

        auto r3 = [&](const char* m) {
            out.text = std::string(m) + " " + xreg(d) + ", " + xreg(s1) + ", " + xreg(s2);
            return out;
        };

        switch (f3) {
            case 0x0: // add/sub
                if (f7 == 0x00) return r3("add");
                if (f7 == 0x20) return r3("sub");
                break;

            case 0x1: // sll
                if (f7 == 0x00) return r3("sll");
                break;

            case 0x2: // slt
                if (f7 == 0x00) return r3("slt");
                break;

            case 0x3: // sltu
                if (f7 == 0x00) return r3("sltu");
                break;

            case 0x4: // xor
                if (f7 == 0x00) return r3("xor");
                break;

            case 0x5: // srl/sra
                if (f7 == 0x00) return r3("srl");
                if (f7 == 0x20) return r3("sra");
                break;

            case 0x6: // or
                if (f7 == 0x00) return r3("or");
                break;

            case 0x7: // and
                if (f7 == 0x00) return r3("and");
                break;
        }

        out.text = "unknown";
        return out;
    }

    // --- LOAD (0x03) : I-type ---
    if (op == 0x03) {
        uint32_t f3 = funct3(insn);
        uint32_t d  = rd(insn);
        uint32_t s1 = rs1(insn);
        int32_t imm = imm_I(insn);

        const char* m = nullptr;
        switch (f3) {
            case 0x0: m = "lb";  break;
            case 0x1: m = "lh";  break;
            case 0x2: m = "lw";  break;
            case 0x4: m = "lbu"; break;
            case 0x5: m = "lhu"; break;
            default:
                out.text = "unknown";
                return out;
        }

        // Format: lw xD, imm(xS1) // 0x...
        out.text = std::string(m) + " " + xreg(d) + ", " + std::to_string(imm) +
                "(" + xreg(s1) + ")";
        out.has_imm = true;
        out.imm = imm;
        return out;
    }

    // --- STORE (0x23) : S-type ---
    if (op == 0x23) {
        uint32_t f3 = funct3(insn);
        uint32_t s1 = rs1(insn);
        uint32_t s2 = rs2(insn);
        int32_t imm = imm_S(insn);

        const char* m = nullptr;
        switch (f3) {
            case 0x0: m = "sb"; break;
            case 0x1: m = "sh"; break;
            case 0x2: m = "sw"; break;
            default:
                out.text = "unknown";
                return out;
        }

        // Format: sw xS2, imm(xS1) // 0x...
        out.text = std::string(m) + " " + xreg(s2) + ", " + std::to_string(imm) +
                "(" + xreg(s1) + ")";
        out.has_imm = true;
        out.imm = imm;
        return out;
    }

    // --- BRANCH (0x63) : B-type ---
    if (op == 0x63) {
        uint32_t f3 = funct3(insn);
        uint32_t s1 = rs1(insn);
        uint32_t s2 = rs2(insn);
        int32_t imm = imm_B(insn);

        const char* m = nullptr;
        switch (f3) {
            case 0x0: m = "beq";  break;
            case 0x1: m = "bne";  break;
            case 0x4: m = "blt";  break;
            case 0x5: m = "bge";  break;
            case 0x6: m = "bltu"; break;
            case 0x7: m = "bgeu"; break;
            default:
                out.text = "unknown";
                return out;
        }

        // Format: beq xS1, xS2, imm // 0x...
        out.text = std::string(m) + " " + xreg(s1) + ", " + xreg(s2) + ", " + std::to_string(imm);
        out.has_imm = true;
        out.imm = imm;
        return out;
    }

    // --- AUIPC (0x17) : U-type ---
    if (op == 0x17) {
        uint32_t d = rd(insn);
        int32_t imm = imm_U(insn);

        out.text = "auipc " + xreg(d) + ", " + std::to_string(imm);
        out.has_imm = true;
        out.imm = imm;
        return out;
    }

    // --- MISC-MEM (0x0F)
    if (op == 0x0F) {
        if (funct3(insn) == 0x0) {
            out.text = "fence";
            return out;
        }
        out.text = "unknown";
        return out;
    }

    out.text = "unknown";
    return out;
}