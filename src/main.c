#define _POSIX_C_SOURCE 200809L
#include "database.h"
#include "http.h"
#include <event2/event.h>
#include <event2/util.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t stopping = 0;
static void stop_parent(int signal_number) { (void)signal_number; stopping = 1; }
static void stop_worker(evutil_socket_t signal_number, short events, void *context)
{
    (void)signal_number;
    (void)events;
    struct timeval grace = {1, 0};
    event_base_loopexit(context, &grace);
}

static int positive_env(const char *name, int fallback, int maximum)
{
    const char *value = getenv(name);
    if (!value) return fallback;
    char *end;
    errno = 0;
    long number = strtol(value, &end, 10);
    if (errno || *end || end == value || number < 1 || number > maximum) {
        fprintf(stderr, "Invalid %s\n", name);
        exit(1);
    }
    return (int)number;
}

static int worker(int listener)
{
    /* Never share a PostgreSQL connection across fork(). */
    Database *database = database_connect();
    struct event_base *base = event_base_new();
    struct evhttp *http = base ? evhttp_new(base) : NULL;
    if (!database || !http) {
        if (http) evhttp_free(http);
        if (base) event_base_free(base);
        if (database) database_disconnect(database);
        close(listener);
        return 1;
    }
    database_use(database);
    route_reset();
    if (!register_api_routes()) {
        fprintf(stderr, "Cannot register API routes\n");
        evhttp_free(http);
        event_base_free(base);
        database_disconnect(database);
        close(listener);
        return 1;
    }
    evhttp_set_timeout(http, 5);
    evhttp_set_max_headers_size(http, 8192);
    evhttp_set_max_body_size(http, 1024);
    evhttp_set_allowed_methods(http, EVHTTP_REQ_GET | EVHTTP_REQ_POST | EVHTTP_REQ_HEAD |
        EVHTTP_REQ_PUT | EVHTTP_REQ_DELETE | EVHTTP_REQ_OPTIONS | EVHTTP_REQ_TRACE |
        EVHTTP_REQ_CONNECT | EVHTTP_REQ_PATCH);
    evhttp_set_gencb(http, dispatch_request, NULL);
    if (evhttp_accept_socket(http, listener) != 0) {
        fprintf(stderr, "Cannot attach HTTP listener\n");
        evhttp_free(http);
        event_base_free(base);
        database_disconnect(database);
        close(listener);
        return 1;
    }
    struct event *term = evsignal_new(base, SIGTERM, stop_worker, base);
    struct event *interrupt = evsignal_new(base, SIGINT, stop_worker, base);
    if (!term || !interrupt) {
        if (term) event_free(term);
        if (interrupt) event_free(interrupt);
        evhttp_free(http);
        event_base_free(base);
        database_disconnect(database);
        return 1;
    }
    event_add(term, NULL);
    event_add(interrupt, NULL);
    int result = event_base_dispatch(base);
    event_free(term);
    event_free(interrupt);
    evhttp_free(http);
    event_base_free(base);
    database_disconnect(database);
    return result < 0 ? 1 : 0;
}

static int serve(void)
{
    int count = positive_env("WORKERS", 4, 128);
    int port = positive_env("PORT", 8080, 65535);
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) { perror("socket"); return 1; }
    int reuse = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons((unsigned short)port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 ||
        listen(listener, 1024) != 0 || evutil_make_socket_nonblocking(listener) != 0) {
        perror("listen"); close(listener); return 1;
    }
    struct sigaction action = {0};
    action.sa_handler = stop_parent;
    sigemptyset(&action.sa_mask);
    sigaction(SIGTERM, &action, NULL);
    sigaction(SIGINT, &action, NULL);
    signal(SIGPIPE, SIG_IGN);
    pid_t children[128];
    int started = 0, failed = 0;
    for (int i = 0; i < count && !stopping; ++i) {
        pid_t child = fork();
        if (child == 0) {
            signal(SIGTERM, SIG_DFL);
            signal(SIGINT, SIG_DFL);
            return worker(listener);
        }
        if (child < 0) { perror("fork"); failed = 1; break; }
        children[started++] = child;
    }
    close(listener);
    fprintf(stderr, "Laravel C 0.0.1 listening on :%d with %d workers\n", port, started);
    while (!stopping && !failed) {
        int status;
        pid_t exited = waitpid(-1, &status, WNOHANG);
        if (exited > 0) {
            for (int i = 0; i < started; ++i) if (children[i] == exited) children[i] = 0;
            failed = 1;
            fprintf(stderr, "A worker exited; stopping the server\n");
        } else if (exited == 0) {
            const struct timespec pause = {0, 100000000};
            nanosleep(&pause, NULL);
        } else if (errno != EINTR) { failed = 1; break; }
    }
    for (int i = 0; i < started; ++i) if (children[i] > 0) kill(children[i], SIGTERM);
    for (int i = 0; i < started; ++i) {
        if (children[i] <= 0) continue;
        int status = 0;
        pid_t exited;
        do { exited = waitpid(children[i], &status, 0); } while (exited < 0 && errno == EINTR);
        if (exited < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) failed = 1;
    }
    return failed ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("Laravel C 0.0.1 — The PHP Framework. Without PHP.");
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "serve") == 0) return serve();
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "list") == 0)) {
        puts("Laravel C\n\n  serve       Start the API server\n  list        List commands\n  --version   Display version\n\nMemory ownership is the ultimate developer freedom.");
        return 0;
    }
    fprintf(stderr, "Unknown command. Run ./artisan list\n");
    return 1;
}
