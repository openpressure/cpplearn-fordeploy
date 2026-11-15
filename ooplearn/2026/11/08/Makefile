CXX = g++
CPPFLAGS ?=
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -g
RELEASE_FLAGS = -std=c++17 -O2 -DNDEBUG
SANITIZERS = -fsanitize=address,undefined -fno-omit-frame-pointer

HEADERS = lotto.h random_source.h bench.h
LIB_SRCS = lotto.cpp random_source.cpp
APP_SRCS = main.cpp bench.cpp $(LIB_SRCS)
TEST_SRCS = tests.cpp $(LIB_SRCS)

.PHONY: all run test bench sanitize

all: .build/lotto .build/tests

.build:
	mkdir -p $@

.build/lotto: $(APP_SRCS) $(HEADERS) Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(APP_SRCS) -o $@

.build/lotto_release: $(APP_SRCS) $(HEADERS) Makefile | .build
	$(CXX) $(CPPFLAGS) $(RELEASE_FLAGS) $(APP_SRCS) -o $@

.build/tests: $(TEST_SRCS) $(HEADERS) Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SRCS) -o $@

.build/tests_sanitized: $(TEST_SRCS) $(HEADERS) Makefile | .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANITIZERS) $(TEST_SRCS) -o $@

# 예: make run ARGS="--seed 42 pick 3"
run: .build/lotto
	./.build/lotto $(ARGS)

test: .build/tests
	./.build/tests

bench: .build/lotto_release
	./.build/lotto_release bench $(ARGS)

sanitize: .build/tests_sanitized
	./.build/tests_sanitized
