#define __STDC_WANT_IEC_60559_BFP_EXT__ 1
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define MAX 2048
#define LIMIT 256

int rows, cols, window, repeats;
int current, next;
double matrix[2][MAX][MAX];
double reference[MAX][MAX];
typedef struct {
    int first;
    int end;
} Rows;

void error(void) {
    write(2, "Error\n", 6);
    _exit(1);
}

void print(const char *text) {
    int length = strlen(text);
    int sent = 0;
    while (sent < length) {
        int n = write(1, text + sent, length - sent);
        if (n <= 0)
            error();
        sent += n;
    }
}

void print_number(double x) {
    char text[64];
    strfromd(text, sizeof text, "%.3f", x);
    print(text);
}

int number(const char *text, int max) {
    int value = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] < '0' || text[i] > '9')
            error();
        int digit = text[i] - '0';
        value = value * 10 + digit;
        if (value > max)
            error();
    }
    if (value == 0)
        error();
    return value;
}

double time_ms(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0)
        error();
    return t.tv_sec * 1000.0 + t.tv_nsec / 1000000.0;
}

double average(int row, int col) {
    int radius = window / 2;
    double sum = 0;
    for (int i = row - radius; i <= row + radius; i++) {
        for (int j = col - radius; j <= col + radius; j++) {
            if (i >= 0 && i < rows && j >= 0 && j < cols)
                sum += matrix[current][i][j];
        }
    }
    return sum / (window * window);
}

void *filter(void *arg) {
    Rows *part = arg;
    for (int i = part->first; i < part->end; i++) {
        for (int j = 0; j < cols; j++)
            matrix[next][i][j] = average(i, j);
    }
    return NULL;
}

double run(int count) {
    pthread_t threads[LIMIT];
    Rows parts[LIMIT];
    current = 0;
    next = 1;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int index = i * cols + j;
            matrix[0][i][j] = (index % 100 + 1) / 2.0;
        }
    }
    for (int t = 0; t < count; t++) {
        parts[t].first = rows * t / count;
        parts[t].end = rows * (t + 1) / count;
    }
    double start = time_ms();
    for (int k = 0; k < repeats; k++) {
        for (int t = 1; t < count; t++) {
            if (pthread_create(&threads[t], NULL, filter, &parts[t]) != 0)
                error();
        }
        filter(&parts[0]);
        for (int t = 1; t < count; t++) {
            if (pthread_join(threads[t], NULL) != 0)
                error();
        }

        int temp = current;
        current = next;
        next = temp;
    }
    return time_ms() - start;
}

int main(int argc, char *argv[]) {
    if (argc != 7 || strcmp(argv[1], "-t") != 0)
        error();
    int count = number(argv[2], LIMIT);
    rows = number(argv[3], MAX);
    cols = number(argv[4], MAX);
    window = number(argv[5], 63);
    repeats = number(argv[6], 10000);
    if (window % 2 == 0)
        error();
    if (count > rows)
        count = rows;
    double seq = run(1);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++)
            reference[i][j] = matrix[current][i][j];
    }
    double par = run(count);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (reference[i][j] != matrix[current][i][j])
                error();
        }
    }
    print("seq_ms ");
    print_number(seq);
    print(" par_ms ");
    print_number(par);
    print(" OK\n");
    if (rows * cols <= 100) {
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                print_number(matrix[current][i][j]);
                print(" ");
            }
            print("\n");
        }
    }
    return 0;
}
