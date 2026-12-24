#include "../plot/plot.h"
#include "../sound/sound.h"

extern "C" void draw_in_second_file(void);
void draw_in_second_file(void) {
    const float samples[2] = {0, 1};
    plot("Second file", 0, 1);
    plot("Second file", 1, 0);
    play_sound("Short", samples, 2, 1, 8000);
}
