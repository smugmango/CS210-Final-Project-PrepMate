# Makefile for CS210 Final Project - Recipe Manager
# Builds the ncurses-based application.

# Compiler and flags
CXX      = g++
CXXFLAGS = -std=c++17 -Wall
LDFLAGS  = -lncurses

# Output executable name
TARGET = RecipeManager

# Source files
SRCS = main.cpp UnitConverter.cpp

# Object files (same names but with .o)
OBJS = $(SRCS:.cpp=.o)

# Default rule: build the program
all: $(TARGET)

# Link object files into the final executable
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $(TARGET)

# Compile each .cpp file into a .o file
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Convenience rule to run the program after building
run: $(TARGET)
	./$(TARGET)

# Clean rule to delete compiled files
clean:
	rm -f $(TARGET) $(OBJS)
