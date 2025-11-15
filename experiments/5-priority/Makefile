# Makefile for Experiment 5: Priority Scheduling

CC = gcc
CFLAGS = -Wall -Wno-implicit-function-declaration -O3
CFLAGS += -Iinclude
CFLAGS += $(shell pkg-config --cflags openssl 2>/dev/null)
CFLAGS += -pthread
LDFLAGS = $(shell pkg-config --libs openssl 2>/dev/null)
LDFLAGS += -lssl -lcrypto -pthread

# Shared source files (same for all servers)
# bruteforce.c provides bruteforce_hash() used by FIFO (simple) and chunking functions for priority servers
SRCS_SHARED = src/socketSetup.c src/utils.c src/bruteforce.c
OBJS_SHARED = $(SRCS_SHARED:.c=.o)

# Server-specific source files
# FIFO uses simple bruteforce (no chunking) - uses shared bruteforce.c via handleClient_fifo.c
SRCS_FIFO = src/queue_fifo.c src/handleRequest_fifo.c src/threadPool_fifo.c src/handleClient_fifo.c
OBJS_FIFO = $(SRCS_FIFO:.c=.o)

SRCS_PRIORITY = src/queue.c src/handleRequest.c src/threadPool_priority.c src/handleClient.c
OBJS_PRIORITY = $(SRCS_PRIORITY:.c=.o)

SRCS_PREEMPTIVE = src/queue.c src/handleRequest.c src/threadPool.c src/handleClient.c
OBJS_PREEMPTIVE = $(SRCS_PREEMPTIVE:.c=.o)

# Targets
SERVER_FIFO = server_fifo
SERVER_PRIORITY = server_priority
SERVER_PREEMPTIVE = server_preemptive

.PHONY: all clean setup

all: setup $(SERVER_FIFO) $(SERVER_PRIORITY) $(SERVER_PREEMPTIVE)

# Setup: Copy necessary files from main branch
setup:
	@echo "Setting up experiment files..."
	@if [ ! -f include/common.h ]; then \
		echo "Copying header files..."; \
		cp ../../include/*.h include/ 2>/dev/null || true; \
		cp ../../messages.h include/ 2>/dev/null || true; \
	fi
	@if [ ! -f src/socketSetup.c ]; then \
		echo "Copying source files..."; \
		cp ../../src/socketSetup.c src/; \
		cp ../../src/utils.c src/; \
		cp ../../src/bruteforce.c src/; \
		cp ../../src/handleClient.c src/; \
		cp ../../src/queue.c src/; \
		cp ../../src/handleRequest.c src/; \
		cp ../../src/threadPool.c src/; \
	fi
	@echo "Updating queue.c and threadPool.c (may have been modified)..."
	@cp ../../src/queue.c src/ 2>/dev/null || true
	@cp ../../src/threadPool.c src/ 2>/dev/null || true
	@echo "Note: FIFO version (handleClient_fifo.c) should already exist in src/"
	@echo "Setup complete."

# FIFO server
$(SERVER_FIFO): server_fifo.c $(OBJS_SHARED) $(OBJS_FIFO)
	@echo "Building FIFO server..."
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Priority queue server (no preemption)
$(SERVER_PRIORITY): server_priority.c $(OBJS_SHARED) $(OBJS_PRIORITY)
	@echo "Building Priority server..."
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Preemptive priority server
$(SERVER_PREEMPTIVE): server_preemptive.c $(OBJS_SHARED) $(OBJS_PREEMPTIVE)
	@echo "Building Preemptive server..."
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Compile .c files to .o files
src/%.o: src/%.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	@echo "Cleaning up..."
	rm -f src/*.o $(SERVER_FIFO) $(SERVER_PRIORITY) $(SERVER_PREEMPTIVE)
	rm -f *.log

