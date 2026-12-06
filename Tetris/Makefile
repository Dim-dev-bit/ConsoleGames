CXX       := g++
CXXFLAGS  := -std=c++20 -Wall -Werror -O2
LIBS      := -lncurses

TARGET    := tetris
SRC_DIR   := src
BIN_DIR   := bin

SOURCES   := $(wildcard $(SRC_DIR)/*.cpp)

.PHONY: all target run clean

all: target

target: $(SOURCES)
	mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(SOURCES) $(LIBS) -o $(BIN_DIR)/$(TARGET)

run: target
	./$(BIN_DIR)/$(TARGET)

clean:
	rm -rf -- "$(BIN_DIR)"