/* Build it with a C or C++ compiler, for example: cc example.c */
#include "picture.h"

int main(void) {
    static unsigned char pixels[128 * 256 * 3];
    unsigned char *p = pixels;
    int x, y;
    for (y = 0; y < 128; y++)
        for (x = 0; x < 256; x++) {
            *p++ = (unsigned char)x;       /* red */
            *p++ = (unsigned char)(y * 2); /* green */
            *p++ = 160;                    /* blue */
        }
    show_picture("Gradient", pixels, 256, 128, 3);
    return 0;
}
