/* A C and a C++ file of one program must add to the same page. */
#include "../picture/picture.h"
#include "../plot/plot.h"

#ifdef __cplusplus
extern "C"
#endif
void draw_in_second_file(void);

int main(void) {
    static const unsigned char pixel[3] = {1, 2, 3};
    plot_chart("Shared", NULL, NULL);
    plot("First file", 0, 0);
    show_picture("Pixel", pixel, 1, 1, 3);
    draw_in_second_file();
    plot("First file", 1, 1);
    return 0;
}
