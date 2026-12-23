#ifndef CONSOLE_H
#define CONSOLE_H
#define __STDC_WANT_IEC_60559_BFP_EXT__ 1
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int print_text(int fd, const char *s) {
    while (*s) {
        ssize_t n = write(fd, s, strlen(s));
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return 1;
        s += n;
    }
    return 0;
}

static int number(char **s, float *value) {
    char *end;
    errno = 0;
    *value = strtof(*s, &end);
    if (end == *s || errno == ERANGE || !isfinite(*value))
        return 0;
    *s = end;
    return 1;
}

static int command(float *a, float *b) {
    char line[256], c;
    int n = 0, bad = 0;
    for (;;) {
        ssize_t k = read(0, &c, 1);
        if (k < 0 && errno == EINTR)
            continue;
        if (k < 0)
            return -2;
        if (k == 0 && n == 0 && !bad)
            return -1;
        if (k == 0 || c == '\n')
            break;
        if (c == 0 || n == 255)
            bad = 1;
        else
            line[n++] = c;
    }
    if (bad)
        return 3;
    line[n] = 0;
    char *s = line + strspn(line, " \t\r");
    if (*s < '0' || *s > '2')
        return 3;
    int op = *s - '0';
    s++;
    if (op == 0) {
        s += strspn(s, " \t\r");
        return *s == 0 ? 0 : 3;
    }
    if (!strspn(s, " \t") || !number(&s, a))
        return 3;
    if (!strspn(s, " \t") || !number(&s, b))
        return 3;
    if (s[strspn(s, " \t\r")] != 0)
        return 3;
    if ((op == 1 && *b == 0) || (op == 2 && (*a <= 0 || *b <= 0)))
        return 3;
    return op;
}

static int result(float value) {
    if (!isfinite(value))
        return print_text(2, "Result out of range\n");
    char text[64];
    int n = strfromf(text, sizeof text, "%.8g", value);
    if (n < 0 || n >= (int)sizeof text)
        return 1;
    return print_text(1, text) || print_text(1, "\n");
}
#endif