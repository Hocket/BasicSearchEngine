# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Iinclude -O2

# Directories
SRC_DIR = src
INCLUDE_DIR = include
TEST_DIR = tests

# Source files
LIB_SRCS = $(wildcard $(SRC_DIR)/*.cpp)
LIB_OBJS = $(LIB_SRCS:.cpp=.o)

APP_SRCS = main.cpp
APP_OBJS = $(APP_SRCS:.cpp=.o)

TEST_SRCS = $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS = $(TEST_SRCS:.cpp=.o)

# Output binary
TARGET = search
TEST_TARGET = run_test

# Default target
all: $(TARGET)

# Link object files into executable
$(TARGET): $(LIB_OBJS) $(APP_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Link test object files into executable
$(TEST_TARGET): $(LIB_OBJS) $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

test: $(TEST_TARGET)
	./$(TEST_TARGET)

# Compile .cpp to .o
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(LIB_OBJS) $(APP_OBJS) $(TEST_OBJS) $(TARGET) $(TEST_TARGET)

# Phony targets
.PHONY: all clean test