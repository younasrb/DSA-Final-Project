CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2 -Iinclude
SRC      := $(wildcard src/*.cpp)
TARGET   := hajj_system

all: $(TARGET)

$(TARGET): $(SRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

web: $(TARGET)
	./$(TARGET) --web

verify: $(TARGET)
	./$(TARGET) --verify

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all run web verify clean
