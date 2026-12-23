#include "console.h"
#include "contracts.h"

int main(void) {
    for (;;) {
        float a, b;
        int op = command(&a, &b);
        if (op < 0)
            return op == -2;
        if (op == 1) {
            if (result(cos_derivative(a, b)))
                return 1;
        } else if (op == 2) {
            if (result(area(a, b)))
                return 1;
        } else if (print_text(2, "Use 1 a dx or 2 a b\n"))
            return 1;
    }
}
