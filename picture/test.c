/* Shows a picture of each kind. The page must be the same as test-page.html
   with every compiler. tests/run.py also decodes the pictures. */
#include "picture.h"

static unsigned char pixels[4097 * 4];

int main(int count, char **arguments) {
    int channels, i;
    unsigned long seed = 1;
    if (count > 1) {
        const char *how = arguments[1];
        if (!strcmp(how, "size")) show_picture("A", pixels, 4097, 1, 1);
        if (!strcmp(how, "channels")) show_picture("A", pixels, 1, 1, 5);
        if (!strcmp(how, "null")) show_picture("A", NULL, 1, 1, 1);
        if (!strcmp(how, "pictures"))
            for (i = 0; i < 25; i++) show_picture("A", pixels, 1, 1, 1);
        return 0;
    }
    /* A smooth picture tests long matches. */
    for (channels = 1; channels <= 4; channels++) {
        for (i = 0; i < 64 * 32 * channels; i++)
            pixels[i] = (unsigned char)(i / channels % 64 * 4 + i % channels * 20);
        show_picture("Smooth", pixels, 64, 32, channels);
    }
    /* Noise tests every literal. */
    for (i = 0; i < 80 * 50 * 3; i++) {
        seed = (seed * 1103515245UL + 12345) & 0x7FFFFFFFUL;
        pixels[i] = (unsigned char)(seed >> 16 & 255);
    }
    show_picture("Noise \"&\" <quotes>", pixels, 80, 50, 3);
    show_picture(NULL, pixels, 1, 1, 1);
    return 0;
}
