CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -O2

BIN_DIR  = bin
SRC_DIR  = src

L1 = $(BIN_DIR)/decode_riscv
L2 = $(BIN_DIR)/disas
L3 = $(BIN_DIR)/emu

DISAS_API_OBJ = $(BIN_DIR)/disas_api.o

all: $(L1) $(L2) $(L3)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(L1): $(SRC_DIR)/decode_riscv.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(L2): $(BIN_DIR)/disas.o $(DISAS_API_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(L3): $(BIN_DIR)/emu.o $(DISAS_API_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -rf $(BIN_DIR)