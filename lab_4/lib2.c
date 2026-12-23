#include "contracts.h"
#include <math.h>

float cos_derivative(float a, float dx) {
    if (dx == 0)
        return NAN;
    double x = a;
    return (cos(x + dx) - cos(x - dx)) / (2.0 * dx);
}

float area(float a, float b) {
    if (a <= 0 || b <= 0)
        return NAN;
    return (double)a * b / 2;
}