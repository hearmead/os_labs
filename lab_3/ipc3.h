#ifndef IPC3_H
#define IPC3_H
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <unistd.h>

typedef struct {
    ssize_t size;
    char data[4096];
} Message;

static Message *box = MAP_FAILED;
static sem_t *turn[3] = {SEM_FAILED, SEM_FAILED, SEM_FAILED};
static char names[4][32] = {"/os3_a_", "/os3_b_", "/os3_c_", "/os3_m_"};
static int owned[4];

static int connect_box(int create) {
    pid_t pid = create ? getpid() : getppid();
    for (int i = 0; i < 4; i++) {
        int pos = 7;
        for (pid_t p = pid; p > 0; p /= 10)
            names[i][pos++] = '0' + p % 10;
    }

    int flags = create ? O_CREAT | O_EXCL : 0;
    int fd = shm_open(names[3], O_RDWR | flags, 0600);
    if (fd < 0)
        return 1;
    owned[3] = create;
    if (create && ftruncate(fd, sizeof(Message)) < 0) {
        close(fd);
        return 1;
    }
    box = mmap(NULL, sizeof(Message), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (close(fd) < 0 || box == MAP_FAILED)
        return 1;

    for (int i = 0; i < 3; i++) {
        turn[i] = sem_open(names[i], flags, 0600, 0);
        if (turn[i] == SEM_FAILED)
            return 1;
        owned[i] = create;
    }
    return 0;
}

static int remove_names(void) {
    int bad = 0;
    for (int i = 0; i < 4; i++) {
        if (!owned[i])
            continue;
        int rc = i == 3 ? shm_unlink(names[i]) : sem_unlink(names[i]);
        if (rc < 0)
            bad = 1;
        else
            owned[i] = 0;
    }
    return bad;
}

static int cleanup(void) {
    int bad = remove_names();
    for (int i = 0; i < 3; i++)
        if (turn[i] != SEM_FAILED && sem_close(turn[i]) < 0)
            bad = 1;
    if (box != MAP_FAILED && munmap(box, sizeof(Message)) < 0)
        bad = 1;
    return bad;
}
#endif