# Makefile for Hash Server Concurrency Experiment
# (FIXED to correctly compile handleClient.c for server_pool)
# C compiler
CC      = gcc 
# flags: Warn-All, optimization O3, debug symbols, ...
CFLAGS  = -Wall -Wno-implicit-function-declaration -Wno-deprecated-declarations -O3 -g
# Project headers
CFLAGS  += -Iinclude
# --- Concurrency & OpenSSL Flags (User's portable additions) ---
CFLAGS  += $(shell pkg-config --cflags openssl 2>/dev/null)
LDFLAGS_BASE = $(shell pkg-config --libs openssl 2>/dev/null)
LDFLAGS_BASE += -lssl -lcrypto
# --- Define different linker flags for threaded vs. non-threaded ---
LDFLAGS_MP = $(LDFLAGS_BASE)
LDFLAGS_POOL = $(LDFLAGS_BASE) -pthread
CFLAGS_POOL = $(CFLAGS) -pthread # This defines _REENTRANT
# --- Source Files ---
SRCS_SHARED = src/socketSetup.c src/utils.c
OBJS_SHARED = $(SRCS_SHARED:.c=.o)
SRC_BRUTE_STD = src/bruteforce.c
OBJ_BRUTE_STD = $(SRC_BRUTE_STD:.c=.o)
SRCS_POOL = src/threadpool.c
OBJS_POOL = $(SRCS_POOL:.c=.o)

# --- ADDED: timelog source/object ---
SRC_TIMELOG = src/timelog.c
OBJ_TIMELOG = $(SRC_TIMELOG:.c=.o)

# --- Server Executables ---
SERVER_BASELINE = server
SRC_SERVER_BASELINE = server.c
OBJ_SERVER_BASELINE = $(SRC_SERVER_BASELINE:.c=.o)
SERVER_MP = server_mp
SRC_SERVER_MP = server_mp.c
OBJ_SERVER_MP = $(SRC_SERVER_MP:.c=.o)
SERVER_POOL = server_pool
SRC_SERVER_POOL = server_pool.c
OBJ_SERVER_POOL = $(SRC_SERVER_POOL:.c=.o)
# --- Standard (non-threaded) handleClient object ---
# This gets built by the generic rule
OBJ_HANDLE_STD = src/handleClient.o
# --- Special Threaded handleClient object ---
# This is the key fix. A separate object file for the pool.
OBJ_HANDLE_POOL = handleClient_pool.o
# --- Targets ---
.PHONY: all clean
all: $(SERVER_MP) $(SERVER_POOL) $(SERVER_BASELINE)
# 0. server_baseline (Original Single-Threaded)
$(SERVER_BASELINE): $(OBJ_SERVER_BASELINE) $(OBJS_SHARED) $(OBJ_HANDLE_STD) $(OBJ_BRUTE_STD)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS_BASE)
# 1. server_mp (Multiprocessing)
#    Links against the *standard* handleClient.o
$(SERVER_MP): $(OBJ_SERVER_MP) $(OBJS_SHARED) $(OBJ_HANDLE_STD) $(OBJ_BRUTE_STD)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS_MP)
# 2. server_pool (Thread Pool)
#    Links against the *special threaded* handleClient_pool.o AND timelog.o
$(SERVER_POOL): $(OBJ_SERVER_POOL) $(OBJS_POOL) $(OBJS_SHARED) $(OBJ_HANDLE_POOL) $(OBJ_BRUTE_STD) $(OBJ_TIMELOG)
	$(CC) $(CFLAGS_POOL) $^ -o $@ $(LDFLAGS_POOL)
# --- Compilation Rules ---
# Generic rule for all .c files in src/
# This builds handleClient.o *without* -pthread
src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@
# --- Special rule for the threaded handleClient.o ---
# This builds handleClient_pool.o *with* -pthread
# FIXED: Removed the .h file as a prerequisite, which was confusing 'make'.
$(OBJ_HANDLE_POOL): src/handleClient.c
	$(CC) $(CFLAGS_POOL) -c src/handleClient.c -o $(OBJ_HANDLE_POOL)
# Specific rule for server_pool.c (to add CFLAGS_POOL)
$(OBJ_SERVER_POOL): $(SRC_SERVER_POOL)
	$(CC) $(CFLAGS_POOL) -c $(SRC_SERVER_POOL) -o $@
# Specific rule for threadpool.c (to add CFLAGS_POOL)
$(OBJS_POOL): src/threadpool.c
	$(CC) $(CFLAGS_POOL) -c src/threadpool.c -o $@

# ADDED: Specific rule for timelog.c (to add CFLAGS_POOL)
$(OBJ_TIMELOG): $(SRC_TIMELOG)
	$(CC) $(CFLAGS_POOL) -c $(SRC_TIMELOG) -o $@

# --- Cleanup ---
clean:
	rm -f src/*.o $(SERVER_MP) $(SERVER_POOL) $(SERVER_BASELINE)
	rm -f *.o # This will clean up handleClient_pool.o