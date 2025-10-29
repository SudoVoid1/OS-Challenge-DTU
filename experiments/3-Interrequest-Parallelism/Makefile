# Makefile for Hash Server Concurrency Experiment

# C compiler
CC      = gcc 
# flags: Warn-All, optimization O3, debug symbols, ...
CFLAGS  = -Wall -Wno-implicit-function-declaration -O3 -g
# Project headers
CFLAGS  += -Iinclude

# --- Concurrency & OpenSSL Flags (User's portable additions) ---

# Use pkg-config to get OpenSSL flags (for Homebrew, etc.)
# -> $(shell...) executes a command and captures its output
# -> 2>/dev/null discards error messages if pkg-config/openssl isn't found
CFLAGS  += $(shell pkg-config --cflags openssl 2>/dev/null)
LDFLAGS_BASE = $(shell pkg-config --libs openssl 2>/dev/null)

# Fallback/explicit linking for OpenSSL
# (This is redundant if pkg-config works, but harmless and good fallback)
LDFLAGS_BASE += -lssl -lcrypto

# --- Define different linker flags for threaded vs. non-threaded ---

# LDFLAGS for server_mp (NO pthreads)
LDFLAGS_MP = $(LDFLAGS_BASE)

# LDFLAGS for server_pool* (WITH pthreads)
LDFLAGS_POOL = $(LDFLAGS_BASE) -pthread
# CFLAGS for server_pool* (WITH pthreads)
CFLAGS_POOL = $(CFLAGS) -pthread

# --- Source Files ---
# Shared sources
SRCS_SHARED = src/socketSetup.c src/utils.c
OBJS_SHARED = $(SRCS_SHARED:.c=.o)

# Original handler and bruteforce
SRC_HANDLE_STD = src/handleClient.c
OBJ_HANDLE_STD = $(SRC_HANDLE_STD:.c=.o)
SRC_BRUTE_STD = src/bruteforce.c
OBJ_BRUTE_STD = $(SRC_BRUTE_STD:.c=.o)

# Thread pool sources
SRCS_POOL = src/threadpool.c
OBJS_POOL = $(SRCS_POOL:.c=.o)

# --- Server Executables ---

# Baseline Server
SERVER_BASELINE = server
SRC_SERVER_BASELINE = server.c
OBJ_SERVER_BASELINE = $(SRC_SERVER_BASELINE:.c=.o)

# Multiprocessing Server
SERVER_MP = server_mp
SRC_SERVER_MP = server_mp.c
OBJ_SERVER_MP = $(SRC_SERVER_MP:.c=.o)

# Thread Pool Server
SERVER_POOL = server_pool
SRC_SERVER_POOL = server_pool.c
OBJ_SERVER_POOL = $(SRC_SERVER_POOL:.c=.o)

# --- Targets ---

.PHONY: all clean

all: $(SERVER_MP) $(SERVER_POOL) $(SERVER_BASELINE)

# 0. server_baseline (Original Single-Threaded)
$(SERVER_BASELINE): $(OBJ_SERVER_BASELINE) $(OBJS_SHARED) $(OBJ_HANDLE_STD) $(OBJ_BRUTE_STD)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS_BASE)

# 1. server_mp (Multiprocessing)
#    Uses default CFLAGS and LDFLAGS_MP (no -pthread)
$(SERVER_MP): $(OBJ_SERVER_MP) $(OBJS_SHARED) $(OBJ_HANDLE_STD) $(OBJ_BRUTE_STD)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS_MP)

# 2. server_pool (Thread Pool)
#    Uses CFLAGS_POOL and LDFLAGS_POOL (with -pthread)
$(SERVER_POOL): $(OBJ_SERVER_POOL) $(OBJS_POOL) $(OBJS_SHARED) $(OBJ_HANDLE_STD) $(OBJ_BRUTE_STD)
	$(CC) $(CFLAGS_POOL) $^ -o $@ $(LDFLAGS_POOL)

# --- Compilation Rules ---

# Compile .c files in src/
src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Compile threaded files with -pthread
$(OBJ_SERVER_POOL): CFLAGS += -D_REENTRANT -pthread
$(OBJS_POOL): CFLAGS += -D_REENTRANT -pthread
$(OBJ_HANDLE_PAR): CFLAGS += -D_REENTRANT -pthread
$(OBJ_BRUTE_PAR): CFLAGS += -D_REENTRANT -pthread

# --- Cleanup ---
clean:
	rm -f src/*.o $(SERVER_MP) $(SERVER_POOL)
	rm -f *.o
	rm -f $(SERVER_BASELINE)