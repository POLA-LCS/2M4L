DIR_SRC := src
DIR_BUILD := build
DIR_CORE := $(DIR_SRC)/core

CXX := g++
CXXFLAGS := -Wall -Wextra -std=c++17 -Iinclude -I$(DIR_SRC)/CLAB -I$(DIR_CORE)
TARGET := $(DIR_BUILD)/smal.exe

SRC := $(wildcard $(DIR_SRC)/*.cpp) $(wildcard $(DIR_CORE)/*.cpp)
OBJECTS := $(patsubst $(DIR_SRC)/%.cpp, $(DIR_BUILD)/%.o, $(SRC))

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(DIR_BUILD)/%.o: $(DIR_SRC)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(DIR_BUILD)

.PHONY: all clean