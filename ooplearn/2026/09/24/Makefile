CXX = g++
CPPFLAGS ?=
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -g
LDFLAGS ?=
LDLIBS ?=
SANITIZERS = -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all run sanitize

all: .build/main

.build:
	mkdir -p $@

.build/main: main.cpp Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) main.cpp $(LDFLAGS) $(LDLIBS) -o $@

.build/main_sanitized: main.cpp Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANITIZERS) main.cpp $(LDFLAGS) $(LDLIBS) -o $@

run: .build/main
	./.build/main

sanitize: .build/main_sanitized
	./.build/main_sanitized
