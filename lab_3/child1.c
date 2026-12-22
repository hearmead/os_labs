#include "ipc3.h"

static int run(void) {
    if (connect_box(0) || sem_post(turn[2]) < 0)
        return 1;
    for (;;) {
        while (sem_wait(turn[0]) < 0)
            if (errno != EINTR)
                return 1;

        ssize_t n = box->size;
        for (ssize_t i = 0; i < n; i++) {
            char c = box->data[i];
            if (c >= 'A' && c <= 'Z')
                box->data[i] = c + ('a' - 'A');
        }
        if (sem_post(turn[1]) < 0)
            return 1;
        if (n == 0)
            return 0;
    }
}

int main(void) {
    int bad = run();
    if (cleanup())
        return 1;
    return bad;
}