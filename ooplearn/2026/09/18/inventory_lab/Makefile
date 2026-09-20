CXX = g++
CPPFLAGS ?=
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -g
LDFLAGS ?=
LDLIBS ?=
SANITIZERS = -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all run sanitize

all: .build/inventory

.build:
	mkdir -p $@

.build/inventory: main.cpp Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) main.cpp $(LDFLAGS) $(LDLIBS) -o $@

.build/inventory_sanitized: main.cpp Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANITIZERS) main.cpp $(LDFLAGS) $(LDLIBS) -o $@

run: .build/inventory
	./.build/inventory

sanitize: .build/inventory_sanitized
	./.build/inventory_sanitized
