#include "ipc3.h"
#include <signal.h>
#include <sys/wait.h>
#include <time.h>

static pid_t start(const char *path) {
    pid_t pid = fork();
    if (pid == 0) {
        execl(path, path, (char *)NULL);
        _exit(127);
    }
    return pid;
}

static int wait_reply(void) {
    struct timespec limit;
    if (clock_gettime(CLOCK_REALTIME, &limit) < 0)
        return 1;
    limit.tv_sec += 5;
    while (sem_timedwait(turn[2], &limit) < 0)
        if (errno != EINTR)
            return 1;
    return 0;
}

static int transfer(void) {
    if (wait_reply() || wait_reply() || remove_names())
        return 1;

    for (;;) {
        char input[4096];
        ssize_t n = read(0, input, sizeof input);
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return 1;
        for (ssize_t i = 0; i < n; i++)
            box->data[i] = input[i];
        box->size = n;
        if (sem_post(turn[0]) < 0 || wait_reply())
            return 1;
        if (n == 0)
            return 0;

        for (ssize_t i = 0; i < n; i++)
            if (input[i] == '\n')
                box->data[i] = '\n';

        ssize_t sent = 0;
        while (sent < n) {
            ssize_t k = write(1, box->data + sent, n - sent);
            if (k < 0 && errno == EINTR)
                continue;
            if (k <= 0)
                return 1;
            sent += k;
        }
    }
}

static int failed(pid_t pid) {
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR)
            return 1;
    return !WIFEXITED(status) || WEXITSTATUS(status) != 0;
}

int main(void) {
    pid_t a = -1, b = -1;
    if (signal(SIGPIPE, SIG_IGN) != SIG_ERR && !connect_box(1)) {
        a = start("./child1");
        if (a > 0)
            b = start("./child2");
    }
    int bad = b < 0 || transfer();
    if (bad) {
        if (a > 0)
            kill(a, SIGTERM);
        if (b > 0)
            kill(b, SIGTERM);
    }
    if (a > 0 && failed(a))
        bad = 1;
    if (b > 0 && failed(b))
        bad = 1;
    if (cleanup())
        bad = 1;
    if (bad)
        write(2, "Lab 3 error\n", 12);
    return bad;
}