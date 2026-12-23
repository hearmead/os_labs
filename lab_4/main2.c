#include "console.h"
#include <dlfcn.h>

typedef float (*Function)(float, float);

static void *library;
static Function derivative, calculate_area;

static int load(const char *path) {
    void *next = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!next)
        return 1;

    dlerror();
    Function d = (Function)dlsym(next, "cos_derivative");
    if (dlerror() || !d) {
        dlclose(next);
        return 1;
    }
    Function s = (Function)dlsym(next, "area");
    if (dlerror() || !s) {
        dlclose(next);
        return 1;
    }

    if (library && dlclose(library) != 0) {
        dlclose(next);
        return 1;
    }
    library = next;
    derivative = d;
    calculate_area = s;
    return 0;
}

int main(void) {
    const char *paths[] = {"./lib1.so", "./lib2.so"};
    int current = 0;
    if (load(paths[0])) {
        print_text(2, "Cannot load lib1.so or its functions\n");
        return 1;
    }

    int bad = 0;
    while (!bad) {
        float a, b;
        int op = command(&a, &b);
        if (op < 0) {
            bad = op == -2;
            break;
        }
        if (op == 0) {
            int next = 1 - current;
            if (load(paths[next]))
                bad = print_text(2, "Cannot switch library\n");
            else {
                current = next;
                bad = print_text(1, current == 0 ? "lib1.so\n" : "lib2.so\n");
            }
        } else if (op == 1)
            bad = result(derivative(a, b));
        else if (op == 2)
            bad = result(calculate_area(a, b));
        else
            bad = print_text(2, "Use 0, 1 a dx or 2 a b\n");
    }
    if (dlclose(library) != 0)
        return 1;
    return bad;
}