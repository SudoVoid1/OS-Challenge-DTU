#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// Headers created by us
#include "include/handleClient.h"
#include "include/socketSetup.h"
#include "include/utils.h"
#include "include/modes.h" // added for mode enum
#include <pthread.h>
#include <time.h>
#include <inttypes.h>

// provided by Xefa
#include "messages.h"

static volatile sig_atomic_t should_exit = 0;

// Thread argument for per-connection thread
struct thread_arg
{
    int fd;
    struct sockaddr_in addr;
    FILE *perf_fp;
};

// Thread wrapper declaration
void *thread_wrapper(void *arg);

// Pool API (simple stubs)
int pool_init(int nthreads);
void pool_push(int fd, struct sockaddr_in addr, FILE *perf_fp);
void pool_shutdown(void);

// Pool internal structures
static pthread_mutex_t pool_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pool_cond = PTHREAD_COND_INITIALIZER;
struct work_item
{
    int fd;
    struct sockaddr_in addr;
    FILE *perf_fp;
    struct work_item *next;
};
static struct work_item *pool_head = NULL, *pool_tail = NULL;
static pthread_t *pool_threads = NULL;
static int pool_running = 0;
static int pool_thread_count = 0;

// Perf logging mutex
static pthread_mutex_t perf_mutex = PTHREAD_MUTEX_INITIALIZER;

// Helper to get current time in nanoseconds
static inline uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

// Read priority byte using MSG_PEEK without consuming data
static uint8_t peek_priority(int fd)
{
    uint8_t buf[PACKET_REQUEST_SIZE];
    ssize_t got = recv(fd, buf, PACKET_REQUEST_SIZE, MSG_PEEK);
    if (got == PACKET_REQUEST_SIZE)
    {
        return buf[PACKET_REQUEST_PRIO_OFFSET];
    }
    return 0;
}

// Process a single client with timing and logging
static void process_and_log(int fd, struct sockaddr_in addr, FILE *perf_fp, const char *mode_str)
{
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, client_ip, sizeof(client_ip));
    int client_port = ntohs(addr.sin_port);

    uint8_t prio = peek_priority(fd);

    uint64_t start = now_ns();
    // actual work
    handle_client(fd, addr);
    uint64_t end = now_ns();
    uint64_t duration = end - start;

    // log to CSV protected by mutex
    if (perf_fp)
    {
        pthread_mutex_lock(&perf_mutex);
        fprintf(perf_fp, "%s,%" PRIu64 ",%" PRIu64 ",%s,%d,%u\n",
                mode_str, start, duration, client_ip, client_port, prio);
        fflush(perf_fp);
        pthread_mutex_unlock(&perf_mutex);
    }
}

/**
 * @brief Handle SIGINT (CTRL-C) and SIGTERM (kill) signals
 *
 * This function sets the should_exit flag to 1 when a SIGINT or SIGTERM signal is received.
 *
 * @param signum The signal number (not used)
 */
static void handle_exit(int signum)
{
    (void)signum;    // voids the original signal, preventing it from killing the server immediately
    should_exit = 1; // instead changes the flag and allows the server to clean up
}

/**
 * @brief   Handle the parsing of the port argument.
 *
 * If the argument is NULL or invalid (too small or too large), returns the default port.
 *
 * @param   arg                 The port number as a string
 * @param   default_port        The default port to return if the argument is invalid
 * @return  uint16_t            The parsed port number or the default port
 */
uint16_t parse_port(const char *arg, int default_port)
{

    if (arg == NULL)
        return default_port;

    // end_ptr will point to the first invalid character in arg
    char *end_ptr = NULL;
    // strtol converts a string to a long integer.
    // ->   the second argument is a pointer that will be set to point
    //      to the first invalid character in the string
    long value = strtol(arg, &end_ptr, 10);

    // valid parsed port?
    if (
        end_ptr == arg      // no characters were converted
        || *end_ptr != '\0' // there are invalid characters in the string
        || value <= 0       // port is too small
        || value > 65535    // port is too large
    )
    {
        // invalid port, return default
        return default_port;
    }

    // convert port from long to uint16_t
    return (uint16_t)value;
}

/**
 * @brief   Main function of the server program.
 *
 * @param   argc    The number of command-line arguments
 * @param   argv    Array of command-line arguments (pointer to first argument)
 * @return  int     Exit status
 */
int main(int argc, char *argv[])
{

    // There must be exactly 2 user arguments
    //  -> port number
    //  -> threads/processes
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <port> <threads/processes>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Determine whether to use threads, processes, or a pool
    enum mode server_mode;
    int pool_size = 4; // default pool size
    if (strcmp(argv[2], "threads") == 0)
    {
        server_mode = MODE_THREADS;
    }
    else if (strcmp(argv[2], "processes") == 0)
    {
        server_mode = MODE_PROCESSES;
    }
    else if (strcmp(argv[2], "pool") == 0)
    {
        server_mode = MODE_POOL;
    }
    else if (strncmp(argv[2], "pool:", 5) == 0)
    {
        server_mode = MODE_POOL;
        long v = strtol(argv[2] + 5, NULL, 10);
        if (v > 0)
            pool_size = (int)v;
    }
    else
    {
        fprintf(stderr, "Invalid mode: %s\nUse 'threads', 'processes', 'pool' or 'pool:N'\n", argv[2]);
        exit(EXIT_FAILURE);
    }

    // Parse the port number from the command line argument
    uint16_t port = parse_port(argv[1], -1);

    // If the port is invalid, exit the program
    if (port <= 0)
        exit(EXIT_FAILURE);

    // Handle SIGINT (CTRL-C) and SIGTERM (kill) signals
    // This allows the server to clean up and exit gracefully
    // instead of being killed immediately
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Create the listening socket and
    // bind it to the argument (or default) port.
    int server_socket_fd = create_listening_socket(port);

    // If the socket creation fails, exit the program
    if (server_socket_fd < 0)
        exit(EXIT_FAILURE);

    // Debug
    // printf("Server listening on port %d\n", port);

    // Open perf log
    FILE *perf_fp = fopen("experiments/exp1_threads-vs-processes/perf.csv", "a");
    if (perf_fp)
    {
        fprintf(perf_fp, "mode,start_ns,duration_ns,client_ip,client_port,priority\n");
        fflush(perf_fp);
    }

    // If using worker pool, initialize it
    if (server_mode == MODE_POOL)
    {
        if (pool_init(pool_size) != 0)
        {
            fprintf(stderr, "Failed to initialize pool with %d threads\n", pool_size);
            if (perf_fp)
                fclose(perf_fp);
            exit(EXIT_FAILURE);
        }
    }

    // Main server loop
    while (!should_exit)
    {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address); // _t stands for "type"

        // Accept connection from client
        int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len);
        // 1. server_socket_fd:                     the listening socket file descriptor (returned by create_listening_socket in socketSetup.c)
        // 2. (struct sockaddr *)&client_address:   pointer to a sockaddr_in struct that will be filled with the client's address information
        // 3. &client_len:                          pointer to a socklen_t variable that initially contains the size of the client_address struct, and will be updated

        if (client_fd < 0)
        {
            // If the signal is interrupted and we should exit, break the loop
            if (errno == EINTR && should_exit)
                break;
            // If the accept call was interrupted by a signal, retry
            if (errno == EINTR)
                continue;
            // If the accept fails (but was not interrupted), print the error and continue
            perror("accept");
            continue;
        }

        if (client_fd < 0)
        {
            if (errno == EINTR && should_exit)
                break;
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        // Dispatch based on server_mode
        if (server_mode == MODE_THREADS)
        {
            // spawn a detached thread to handle client
            pthread_t tid;
            struct thread_arg *targ = malloc(sizeof(*targ));
            targ->fd = client_fd;
            targ->addr = client_address;
            targ->perf_fp = perf_fp;
            pthread_create(&tid, NULL, thread_wrapper, targ);
            pthread_detach(tid);
        }
        else if (server_mode == MODE_PROCESSES)
        {
            pid_t pid = fork();
            if (pid == 0)
            {
                // child
                close(server_socket_fd);
                handle_client(client_fd, client_address);
                close(client_fd);
                if (perf_fp)
                    fclose(perf_fp);
                _exit(0);
            }
            else if (pid > 0)
            {
                // parent
                close(client_fd);
                // reap children non-blocking
                while (waitpid(-1, NULL, WNOHANG) > 0)
                {
                }
            }
            else
            {
                perror("fork");
                close(client_fd);
            }
        }
        else if (server_mode == MODE_POOL)
        {
            // push to pool queue
            pool_push(client_fd, client_address, perf_fp);
        }
    }

    // Should_EXIT is true
    //      --> a signal to kill the server was made
    //      --> clean up
    if (server_mode == MODE_POOL)
        pool_shutdown();
    close(server_socket_fd);

    // Debug
    // printf("\nServer shutting down.\n");

    // Clean up resources and exit
    return EXIT_SUCCESS;
}

// Minimal thread wrapper implementation
void *thread_wrapper(void *arg)
{
    struct thread_arg *t = (struct thread_arg *)arg;
    process_and_log(t->fd, t->addr, t->perf_fp, "threads");
    close(t->fd);
    free(t);
    return NULL;
}

// Pool stubs (synchronous fallback)
static void *pool_worker(void *arg)
{
    (void)arg;
    while (1)
    {
        pthread_mutex_lock(&pool_mutex);
        while (pool_head == NULL && pool_running)
            pthread_cond_wait(&pool_cond, &pool_mutex);
        if (!pool_running && pool_head == NULL)
        {
            pthread_mutex_unlock(&pool_mutex);
            break;
        }
        struct work_item *it = pool_head;
        if (it)
        {
            pool_head = it->next;
            if (pool_tail == it)
                pool_tail = NULL;
        }
        pthread_mutex_unlock(&pool_mutex);
        if (it)
        {
            process_and_log(it->fd, it->addr, it->perf_fp, "pool");
            close(it->fd);
            free(it);
        }
    }
    return NULL;
}

int pool_init(int nthreads)
{
    pool_threads = calloc(nthreads, sizeof(pthread_t));
    if (!pool_threads)
        return -1;
    pool_running = 1;
    pool_thread_count = nthreads;
    for (int i = 0; i < nthreads; i++)
    {
        pthread_create(&pool_threads[i], NULL, pool_worker, NULL);
    }
    return 0;
}
void pool_push(int fd, struct sockaddr_in addr, FILE *perf_fp)
{
    struct work_item *it = malloc(sizeof(*it));
    it->fd = fd;
    it->addr = addr;
    it->perf_fp = perf_fp;
    it->next = NULL;
    pthread_mutex_lock(&pool_mutex);
    if (pool_tail)
        pool_tail->next = it;
    else
        pool_head = it;
    pool_tail = it;
    pthread_cond_signal(&pool_cond);
    pthread_mutex_unlock(&pool_mutex);
}
void pool_shutdown(void)
{
    pthread_mutex_lock(&pool_mutex);
    pool_running = 0;
    pthread_cond_broadcast(&pool_cond);
    pthread_mutex_unlock(&pool_mutex);
    // join threads
    if (pool_threads)
    {
        for (int i = 0; i < pool_thread_count; i++)
            pthread_join(pool_threads[i], NULL);
        free(pool_threads);
        pool_threads = NULL;
        pool_thread_count = 0;
    }
