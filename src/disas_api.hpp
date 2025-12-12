#pragma once
#include <cstdint>
#include <string>

struct AsmLine {
    std::string text;
    bool has_imm = false;
    int32_t imm = 0;
};

AsmLine disas_one(uint32_t insn);
