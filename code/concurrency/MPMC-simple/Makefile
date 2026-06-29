CXX := g++
BASEFLAGS := -std=c++23 -Wall -Wextra -pedantic -Wshadow -Wconversion -flto
DEBUGFLAGS := -Og -g -fno-omit-frame-pointer -fsanitize=undefined,thread
RELEASEFLAGS := -O3

TARGET := mpmc

SRC := main.cpp
HEADERS := $(wildcard *.h)

all: release

release: CXXFLAGS = $(BASEFLAGS) $(RELEASEFLAGS)
release: $(TARGET)

debug: CXXFLAGS = $(BASEFLAGS) $(DEBUGFLAGS)
debug: $(TARGET)

test: CXXFLAGS = $(BASEFLAGS) $(DEBUGFLAGS) -DRUN_TESTS
test: $(TARGET)
	taskset -c 3 ./$(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ $^

run: release
	taskset -c 3 ./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all release debug test run clean