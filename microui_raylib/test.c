/* Only compiled, because running it needs a window. */
#include "microui_raylib.h"

int main(void) {
    static mu_Context ctx;
    mu_raylib_init(&ctx);
    mu_raylib_input(&ctx);
    mu_raylib_draw(&ctx);
    return 0;
}
