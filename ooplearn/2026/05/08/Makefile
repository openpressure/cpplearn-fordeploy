CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
TARGET = game
SRCS = game.cpp Game.cpp Input.cpp

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: run clean
