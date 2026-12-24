/* Build it with a C or C++ compiler, for example: cc example.c -lm */
#include <math.h>
#include "plot.h"

int main(void) {
    int i;
    plot_chart("Damped wave", "seconds", "height");
    for (i = 0; i <= 200; i++) {
        double x = i / 20.0;
        plot("Wave", x, exp(-x / 4) * cos(4 * x));
        plot("Limit", x, exp(-x / 4));
    }
    return 0;
}
