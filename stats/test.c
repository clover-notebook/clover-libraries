#include "stats.h"
#include <stdio.h>

static int near_to(double a, double b) { return a - b < 1e-12 && b - a < 1e-12; }

int main(void) {
    static const double values[8] = {2, 4, 4, 4, 5, 5, 7, 9};
    static Stats s, empty;
    double nothing = stats_mean(&empty);
    int i;
    for (i = 0; i < 8; i++) stats_push(&s, values[i]);
    if (s.count != 8 || s.min != 2 || s.max != 9 || !near_to(stats_mean(&s), 5) ||
        !near_to(stats_variance(&s), 4) || !near_to(stats_stddev(&s), 2) || nothing == nothing) {
        puts("Wrong result");
        return 1;
    }
    return 0;
}
