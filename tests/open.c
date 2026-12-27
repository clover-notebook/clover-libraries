/* Only this file asks for the page to open, and the other one draws first. */
#define CLOVER_OPEN_PAGE
#include "../picture/picture.h"

#ifdef __cplusplus
extern "C"
#endif
void draw_in_second_file(void);

int main(void) {
    static const unsigned char pixel[3] = {1, 2, 3};
    draw_in_second_file();
    show_picture("Pixel", pixel, 1, 1, 3);
    return 0;
}
