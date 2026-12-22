#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

static int channel[3][2];

static pid_t start(int i, const char *path) {
    pid_t pid = fork();

    if (pid != 0)
        return pid;

    if (dup2(channel[i][0], 0) < 0)
        _exit(1);

    if (dup2(channel[i + 1][1], 1) < 0)
        _exit(1);

    for (int j = 0; j < 3; j++) {
        if (close(channel[j][0]) < 0)
            _exit(1);

        if (close(channel[j][1]) < 0)
            _exit(1);
    }

    execl(path, path, (char *)NULL);
    _exit(127);
}

static int write_all(int fd, const char *buf, ssize_t n) {
    while (n > 0) {
        ssize_t k = TEMP_FAILURE_RETRY(write(fd, buf, n));

        if (k <= 0)
            return 1;

        buf += k;
        n -= k;
    }
    return 0;
}
static int transfer(void) {
    char input[4096], result[4096];

    while (1) {
        ssize_t n = TEMP_FAILURE_RETRY(
            read(0, input, sizeof input));

        if (n < 0)
            return 1;

        if (n == 0)
            return 0;

        if (write_all(channel[0][1], input, n) == 1)
            return 1;

        ssize_t got = 0;

        while (got < n) {
            ssize_t k = TEMP_FAILURE_RETRY(
                read(channel[2][0], result + got, n - got));

            if (k <= 0)
                return 1;

            got += k;
        }

        for (ssize_t i = 0; i < n; i++) {
            if (input[i] == '\n')
                result[i] = '\n';
        }

        if (write_all(1, result, n) == 1)
            return 1;
    }
}

static int failed(pid_t pid) {
    int status;

    if (TEMP_FAILURE_RETRY(waitpid(pid, &status, 0)) < 0)
        return 1;

    if (WIFEXITED(status) == 0)
        return 1;

    if (WEXITSTATUS(status) != 0)
        return 1;

    return 0;
}

int main(void) {
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
        goto error;

    for (int i = 0; i < 3; i++) {
        if (pipe(channel[i]) < 0)
            goto error;
    }
    pid_t a = start(0, "./child1");

    if (a < 0)
        goto error;
    pid_t b = start(1, "./child2");
   

 
    int bad = 0;
    if (b < 0)
        bad = 1;

    if (close(channel[0][0]) < 0)
        bad = 1;

    if (close(channel[1][0]) < 0)
        bad = 1;

    if (close(channel[1][1]) < 0)
        bad = 1;

    if (close(channel[2][1]) < 0)
        bad = 1;

    if (bad == 0)
        bad = transfer();

    if (close(channel[0][1]) < 0)
        bad = 1;

    if (close(channel[2][0]) < 0)
        bad = 1;

    if (failed(a) == 1)
        bad = 1;

    if (b > 0) {
        if (failed(b) == 1)
            bad = 1;
    }

    
    if (bad == 0)
            return 0;
    error:
        write_all(2, "Pipeline error\n", 15);
        return 1;
}
