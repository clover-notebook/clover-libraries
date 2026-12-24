/* Adds sounds. The page must be the same as test-page.html with every compiler.
   tests/run.py also reads the sounds. */
#include "sound.h"

static float samples[4000];

int main(int count, char **arguments) {
    volatile double large = 1e308;
    int i;
    if (count > 1) {
        const char *how = arguments[1];
        if (!strcmp(how, "channels")) play_sound("A", samples, 1, 3, 8000);
        if (!strcmp(how, "rate")) play_sound("A", samples, 1, 1, 100);
        if (!strcmp(how, "frames")) play_sound("A", samples, 0, 1, 8000);
        if (!strcmp(how, "null")) play_sound("A", NULL, 1, 1, 8000);
        if (!strcmp(how, "size")) play_sound("A", samples, 2147483647, 2, 8000);
        if (!strcmp(how, "sounds"))
            for (i = 0; i < 25; i++) play_sound("A", samples, 1, 1, 8000);
        return 0;
    }
    for (i = 0; i < 4000; i++) samples[i] = (float)(i % 64 - 32) / 32;
    /* Too loud, too low and NaN */
    samples[0] = 2;
    samples[1] = -2;
    large *= 10;
    samples[2] = (float)(large - large);
    play_sound("Saw", samples, 4000, 1, 8000);
    play_sound(NULL, samples, 2000, 2, 44100);
    return 0;
}
