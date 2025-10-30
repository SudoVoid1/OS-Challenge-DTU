###############################################
###### A SHORT INTRODUCTION TO MAKEFILES ######
###############################################

# A Makefile is a special file that defines a set of tasks to be executed.
# It is used by the 'make' build automation tool to compile and link programs.
# This Makefile compiles a simple C program that uses OpenSSL for cryptographic functions.
# 
# Basic structure of a Makefile:
#   target: prerequisites
#       recipe
#
# - 'target' is the file to be created/updated (e.g., an executable or object file).
# - 'prerequisites' are files that the target depends on (e.g., source files).
# - 'recipe' is the command(s) to create/update the target
#
# Makefiles make use of time stamps to determine if a target needs to be rebuilt.
# If any prerequisite is newer than the target, the target is considered out-of-date and will
# be rebuilt using the specified recipe.

#################################
###### THE ACTUAL MAKEFILE ######
#################################

# C compiler
CC      = gcc 
# flags: Warn-All, optimization O2, ...
CFLAGS  = -Wall -Wno-implicit-function-declaration -O3
# Project headers
CFLAGS  += -Iinclude

# Use pkg-config to get OpenSSL flags
# -> $(shell...) executes a command in the system's shell and captures its standard output
# -> the standard error stream is sent to /dev/null (discarded) with '2>/dev/null'
CFLAGS  += $(shell pkg-config --cflags openssl 2>/dev/null)
LDFLAGS += $(shell pkg-config --libs openssl 2>/dev/null)
LDFLAGS += -lssl -lcrypto
# Enable pthreads in a portable way (macOS/Linux)
CFLAGS  += -pthread
LDFLAGS += -pthread


TARGET  = server
SRC_DIR = src
OBJ_DIR = obj

# Find all .c files in SRC_DIR
SRC     = $(wildcard $(SRC_DIR)/*.c)
# Map each .c file to an .o file in OBJ_DIR
OBJ     = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))

all: $(OBJ_DIR) $(TARGET)

# Create object directory if it doesn't exist
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Linking step: combine object files into the final executable
# -> this step happens after all individual source files are compiled into object files
$(TARGET): $(OBJ)
	@echo "Linking and producing the final executable: $(TARGET)"
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET) $(LDFLAGS)

# Compiling step: 
# -> compile individual source files (.c) into object files (.o)
# -> $@ is an automatic variable that represents the target name
# -> $< is an automatic variable that represents the first prerequisite
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "Compiling $< into $@"
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build artifacts
clean:
	@echo "Cleaning up..."
	rm -rf $(OBJ_DIR) $(TARGET)
