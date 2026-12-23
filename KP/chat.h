#ifndef CHAT_H
#define CHAT_H

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define DIR ".simple28"
#define SERVER "requests"

typedef struct {
    char from[25];
    char to[25];
    char text[513];
    long long delay; 
} Message;

static int error(const char *text) {
    write(2, text, strlen(text));
    write(2, "\n", 1);
    return 1;
}

static int valid(const char *name) {
    const char *letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
    size_t n = strnlen(name, 25);
    return n > 0 && n <= 24 && strspn(name, letters) == n;
}

static int open_pipe(const char *path, int flags) {
    struct stat st;
    if (lstat(path, &st) < 0 || !S_ISFIFO(st.st_mode))
        return -1;
    return open(path, flags | O_NOFOLLOW);
}

static void path_for(char *path, const char *login) {
    strcpy(path, "in_");
    strcat(path, login);
}
#endif
