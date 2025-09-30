CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17

TARGET = decode_riscv
SRC = Main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)
