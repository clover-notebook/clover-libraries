/* Build it with a C or C++ compiler, for example: cc example.c -lm */
#include <math.h>
#include "sound.h"

#define RATE 44100

int main(void) {
    static float samples[RATE];
    int i;
    for (i = 0; i < RATE; i++) {
        double t = i / (double)RATE;
        samples[i] = (float)(0.4 * sin(2 * 3.14159265 * 440 * t) * exp(-3 * t));
    }
    play_sound("A4", samples, RATE, 1, RATE);
    return 0;
}
