CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -O2

BIN_DIR  = bin
SRC_DIR  = src

L1 = $(BIN_DIR)/decode_riscv
L2 = $(BIN_DIR)/disas
L3 = $(BIN_DIR)/emu



all: $(L1) $(L2) $(L3)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(L1): $(SRC_DIR)/decode_riscv.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(L2): $(SRC_DIR)/disas.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(L3): $(SRC_DIR)/emu.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

clean:
	rm -rf $(BIN_DIR)