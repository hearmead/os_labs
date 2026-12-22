child2.c
#define _GNU_SOURCE
#include <errno.h>
#include <unistd.h>

int main(void) {
    char s[4096];

    for (;;) {
        ssize_t n = TEMP_FAILURE_RETRY(read(0, s, sizeof s));
        if (n <= 0)
            return n < 0;

        for (ssize_t i = 0; i < n; i++) {
            if (s[i] == ' ' || (s[i] >= '\t' && s[i] <= '\r'))
                s[i] = '_';
        }

        ssize_t sent = 0;
        while (sent < n) {
            ssize_t k = TEMP_FAILURE_RETRY(write(1, s + sent, n - sent));
            if (k <= 0)
                return 1;
            sent += k;
        }
    }
}
