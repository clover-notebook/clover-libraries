# sound.h: play sounds

Clover Sound adds a player for a sound that a C or C++ program computed.

```c
#include "sound.h"
```

## Import it

`sound.h` is one file with everything inside. There is nothing to install or to link.

1. Download [sound.h](https://raw.githubusercontent.com/clover-notebook/clover-libraries/main/sound/sound.h) (right-click, then save).
2. Put it in the folder of your program, next to your `.c` or `.cpp` file.
3. Write `#include "sound.h"` and build as usual.

| Where | What to do |
| --- | --- |
| Clover Notebook | Nothing. The same file is already included. |
| Code::Blocks | **Project > Add files**, then choose `sound.h`. |
| CLion | Put it beside `main.c`. Your `CMakeLists.txt` stays as it is. |
| VS Code | Put it beside your file. |
| Visual Studio | **Project > Add Existing Item**, then choose `sound.h`. |
| Terminal | `gcc main.c -o main -lm` |

On Linux, programs that use `<math.h>` need `-lm` at the end of the command. In Code::Blocks, add `m` under **Project > Build options > Linker settings**. In CLion, add `target_link_libraries(your_program m)`.

It works in every version of C, from C89 to C23, and of C++, from C++98 to C++26, on Windows, macOS and Linux, with GCC, Clang and Visual Studio. The [checks](../.github/workflows/check.yml) try all these systems and compilers after every change.

## All functions

| Function | What it does |
| --- | --- |
| [`play_sound`](#play_sound) | Adds a sound with a player |

## Example

```c
#include <math.h>
#include "sound.h"

#define RATE 44100

int main(void) {
    static float samples[RATE];
    for (int i = 0; i < RATE; i++) {
        double t = i / (double)RATE;
        samples[i] = 0.4 * sin(2 * 3.14159265 * 440 * t) * exp(-3 * t);
    }
    play_sound("A4", samples, RATE, 1, RATE);
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/sound-dark.webp">
  <img src="images/sound-light.webp" width="394" alt="The sound in Clover Notebook: a player with its title and a button to save it">
</picture>

## Where the sounds appear

In Clover Notebook, a player appears beside the terminal, or below the notebook cell that made the sound. The sound can be saved as a WAV file. The first one starts by itself if the browser allows it.

In every other program, sounds are saved as a web page when the program ends: `clover-output.html`, in the folder where the program runs. The terminal says so. Open the page in any browser, also offline. Press play on the page to hear a sound. A button saves it as a WAV file. `plot.h`, `picture.h` and `sound.h` share one page. The next run replaces it.

- To open the page in your browser at the end of every run, write `#define CLOVER_OPEN_PAGE` above the includes. Clover Notebook ignores this line.
- To save it elsewhere, set the environment variable `CLOVER_OUTPUT` to a path.
- A program that crashes or calls `abort` saves no page. `exit` and the end of `main` do.
- Call the functions from one thread only.

## play_sound

```c
void play_sound(const char *title, const float *samples,
                int frames, int channels, int rate);
```

| Argument | Meaning |
| --- | --- |
| `title` | The name of the sound, or `NULL` |
| `samples` | `frames` × `channels` values from -1 to 1. Louder values are cut to that range, and NaN is silent. |
| `frames` | The length. One frame has one value for each channel. |
| `channels` | 1 for mono or 2 for stereo. In stereo, left and right values alternate. |
| `rate` | Frames per second, from 3,000 to 192,000. 44100 is usual. |

The program does not wait for the sound to finish. The samples are copied, so you can change or free them afterwards.

This example moves a tone from the left to the right:

```c
#include <math.h>
#include "sound.h"

#define RATE 44100

int main(void) {
    static float samples[2 * 2 * RATE];
    for (int i = 0; i < 2 * RATE; i++) {
        double right = i / (2.0 * RATE);
        double tone = 0.3 * sin(2 * 3.14159265 * 330 * i / RATE);
        samples[2 * i] = tone * (1 - right);
        samples[2 * i + 1] = tone * right;
    }
    play_sound("From left to right", samples, 2 * RATE, 2, RATE);
    return 0;
}
```

To see a sound, draw some of its samples with [plot.h](../plot/README.md). These are the first 20 milliseconds of the sound at the top of this page:

```c
#include <math.h>
#include "plot.h"

#define RATE 44100

int main(void) {
    plot_chart("A4", "milliseconds", NULL);
    for (int i = 0; i < RATE / 50; i++) {
        double t = i / (double)RATE;
        plot("Samples", 1000 * t, 0.4 * sin(2 * 3.14159265 * 440 * t) * exp(-3 * t));
    }
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/sound-samples-dark.webp">
  <img src="images/sound-samples-light.webp" width="650" alt="Even waves that slowly get smaller">
</picture>

To play instruments, see [soundfont.h](../soundfont/README.md).

## Limits

They are the same everywhere.

- 24 sounds in one program or notebook cell.
- 64 MiB for all sounds of one run, stored with 2 bytes per value. That is about 12 minutes of mono sound at 44,100 frames per second.
- A notebook does not save sounds. Run the cell again after a reload.

A wrong argument stops the program with a message.

## Header

[sound.h](sound.h), MIT license.
