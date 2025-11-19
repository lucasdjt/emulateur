#pragma once
#include <cstdint>
#include <string>
#include <sstream>
#include <iomanip>

static inline uint32_t bits(uint32_t x, int hi, int lo) {
    return (x >> lo) & ((1u << (hi - lo + 1)) - 1u);
}

static inline int32_t sign_extend(uint32_t x, int nbits) {
    uint32_t m = 1u << (nbits - 1);
    return (int32_t)((x ^ m) - m);
}

static inline uint32_t opcode(uint32_t insn) { return bits(insn, 6, 0); }
static inline uint32_t rd(uint32_t insn)     { return bits(insn, 11, 7); }
static inline uint32_t funct3(uint32_t insn) { return bits(insn, 14, 12); }
static inline uint32_t rs1(uint32_t insn)    { return bits(insn, 19, 15); }
static inline uint32_t rs2(uint32_t insn)    { return bits(insn, 24, 20); }
static inline uint32_t funct7(uint32_t insn) { return bits(insn, 31, 25); }
static inline uint32_t funct12(uint32_t insn){ return bits(insn, 31, 20); }

static inline std::string xreg(uint32_t r) {
    return "x" + std::to_string(r);
}

static inline int32_t imm_I(uint32_t insn) {
    return sign_extend(bits(insn, 31, 20), 12);
}

static inline int32_t imm_S(uint32_t insn) {
    uint32_t imm = (bits(insn, 31, 25) << 5) | bits(insn, 11, 7);
    return sign_extend(imm, 12);
}

static inline int32_t imm_B(uint32_t insn) {
    uint32_t imm =
        (bits(insn, 31, 31) << 12) |
        (bits(insn, 7, 7)   << 11) |
        (bits(insn, 30, 25) << 5)  |
        (bits(insn, 11, 8)  << 1);
    return sign_extend(imm, 13);
}

static inline int32_t imm_U(uint32_t insn) {
    return (int32_t)(insn & 0xFFFFF000u);
}

static inline int32_t imm_J(uint32_t insn) {
    uint32_t imm =
        (bits(insn, 31, 31) << 20) |
        (bits(insn, 19, 12) << 12) |
        (bits(insn, 20, 20) << 11) |
        (bits(insn, 30, 21) << 1);
    return sign_extend(imm, 21);
}

static inline std::string hex_imm_comment(int32_t imm) {
    std::ostringstream oss;
    oss << " // 0x" << std::hex << std::nouppercase << (uint32_t)imm;
    return oss.str();
}
