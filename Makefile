# Makefile for Job Scheduler C++ Project

# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
DEBUG_FLAGS = -g -O0 -DDEBUG
RELEASE_FLAGS = -O3 -DNDEBUG

# Directories
SRC_DIR = src
INCLUDE_DIR = include
BUILD_DIR = build
EXAMPLES_DIR = examples
TESTS_DIR = tests

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# Target library
LIBRARY = $(BUILD_DIR)/libjob_scheduler.a
SHARED_LIBRARY = $(BUILD_DIR)/libjob_scheduler.so

# Example executable
EXAMPLE = $(BUILD_DIR)/job_scheduler_example

# Demo executable
DEMO = $(BUILD_DIR)/job_scheduler_demo

# Test executable
TEST = $(BUILD_DIR)/job_scheduler_test

# Default target
all: $(BUILD_DIR) $(LIBRARY) $(EXAMPLE) $(DEMO)

# Debug build
debug: CXXFLAGS += $(DEBUG_FLAGS)
debug: all

# Release build
release: CXXFLAGS += $(RELEASE_FLAGS)
release: all

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Build library
$(LIBRARY): $(OBJECTS)
	ar rcs $@ $^
	@echo "Built static library: $@"

# Build shared library
$(SHARED_LIBRARY): $(OBJECTS)
	$(CXX) -shared -o $@ $^ -pthread
	@echo "Built shared library: $@"

# Build example executable
$(EXAMPLE): $(BUILD_DIR)/main.o $(LIBRARY)
	$(CXX) $(CXXFLAGS) -o $@ $^ -pthread
	@echo "Built example executable: $@"

# Build demo executable
$(DEMO): $(BUILD_DIR)/demo.o $(LIBRARY)
	$(CXX) $(CXXFLAGS) -o $@ $^ -pthread
	@echo "Built demo executable: $@"

# Build test executable
$(TEST): $(BUILD_DIR)/test_main.o $(LIBRARY)
	$(CXX) $(CXXFLAGS) -o $@ $^ -pthread
	@echo "Built test executable: $@"

# Compile source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Compile example
$(BUILD_DIR)/main.o: $(EXAMPLES_DIR)/main.cpp
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Compile demo
$(BUILD_DIR)/demo.o: demo.cpp
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Compile test
$(BUILD_DIR)/test_main.o: $(TESTS_DIR)/test_main.cpp
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Run example
run: $(EXAMPLE)
	@echo "Running job scheduler example..."
	./$(EXAMPLE)

# Run demo
demo: $(DEMO)
	@echo "Running job scheduler demo..."
	./$(DEMO)

# Run tests
test: $(TEST)
	@echo "Running tests..."
	./$(TEST)

# Clean build files
clean:
	rm -rf $(BUILD_DIR)
	@echo "Cleaned build directory"

# Install library and headers
install: $(LIBRARY)
	@echo "Installing library and headers..."
	sudo mkdir -p /usr/local/lib /usr/local/include/job_scheduler
	sudo cp $(LIBRARY) /usr/local/lib/
	sudo cp $(INCLUDE_DIR)/*.h /usr/local/include/job_scheduler/
	sudo ldconfig
	@echo "Installation complete"

# Uninstall
uninstall:
	@echo "Uninstalling library and headers..."
	sudo rm -f /usr/local/lib/libjob_scheduler.a
	sudo rm -rf /usr/local/include/job_scheduler
	sudo ldconfig
	@echo "Uninstallation complete"

# Show help
help:
	@echo "Available targets:"
	@echo "  all        - Build library and example (default)"
	@echo "  debug      - Build with debug flags"
	@echo "  release    - Build with release flags"
	@echo "  run        - Build and run example"
	@echo "  demo       - Build and run demo"
	@echo "  test       - Build and run tests"
	@echo "  clean      - Remove build files"
	@echo "  install    - Install library and headers"
	@echo "  uninstall  - Remove installed files"
	@echo "  help       - Show this help message"

# Phony targets
.PHONY: all debug release run test clean install uninstall help

# Dependencies
$(BUILD_DIR)/Job.o: $(INCLUDE_DIR)/Job.h
$(BUILD_DIR)/JobScheduler.o: $(INCLUDE_DIR)/JobScheduler.h $(INCLUDE_DIR)/Job.h
$(BUILD_DIR)/main.o: $(INCLUDE_DIR)/JobScheduler.h $(INCLUDE_DIR)/Job.h
