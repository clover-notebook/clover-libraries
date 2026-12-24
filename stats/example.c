/* Build it with a C or C++ compiler, for example: cc example.c -lm */
#include <stdio.h>
#include "stats.h"

int main(void) {
    static const double seconds[5] = {12.1, 11.8, 12.4, 11.9, 12.3};
    Stats s = {0, 0, 0, 0, 0};
    int i;
    for (i = 0; i < 5; i++) stats_push(&s, seconds[i]);
    printf("%.2f s on average, from %.1f to %.1f\n", stats_mean(&s), s.min, s.max);
    printf("Standard deviation: %.3f\n", stats_stddev(&s));
    return 0;
}
