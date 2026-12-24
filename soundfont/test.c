#define TSF_IMPLEMENTATION
#include "tsf.h"
#include "soundfont.h"
#include <stdio.h>

int main(void) {
    static float samples[2 * 22050];
    tsf *instruments = tsf_load_clover();
    float loudest = 0;
    int i;
    /* 128 programs and the drums */
    if (!instruments || tsf_get_presetcount(instruments) != 129) {
        puts("Missing instruments");
        return 1;
    }
    tsf_set_output(instruments, TSF_STEREO_INTERLEAVED, 44100, 0);
    tsf_note_on(instruments, tsf_get_presetindex(instruments, 0, 40), 60, 1);
    tsf_note_on(instruments, tsf_get_presetindex(instruments, 128, 0), 38, 1);
    tsf_render_float(instruments, samples, 22050, 0);
    for (i = 0; i < 2 * 22050; i++)
        if (samples[i] > loudest) loudest = samples[i];
    tsf_close(instruments);
    if (loudest < 0.05f || loudest > 2) {
        puts("Wrong volume");
        return 1;
    }
    return 0;
}
