# Clover Notebook libraries

The C libraries made for [Clover Notebook](https://clover-notebook.net), the C and C++ IDE for your browser and your desktop, which runs every version from C90 to C23 and from C++98 to C++26. They work the same in every other C and C++ program: Code::Blocks, CLion, VS Code, Visual Studio or a terminal, on Windows, macOS and Linux.

**[Read the documentation →](https://clover-notebook.net/docs/)** Every function, with examples that you can try in your browser.

| Library | What it does | Documentation | Files to copy |
| --- | --- | --- | --- |
| [plot.h](plot/README.md) | Line plots, bar charts, histograms and heatmaps | [plot.h](https://clover-notebook.net/docs/plot.html) | [plot.h](plot/plot.h) |
| [picture.h](picture/README.md) | Shows pixels as a picture | [picture.h](https://clover-notebook.net/docs/picture.html) | [picture.h](picture/picture.h) |
| [sound.h](sound/README.md) | Plays the samples a program computes | [sound.h](https://clover-notebook.net/docs/sound.html) | [sound.h](sound/sound.h) |
| [stats.h](stats/README.md) | Mean, range, variance and standard deviation of a stream of numbers | [stats.h](https://clover-notebook.net/docs/stats.html) | [stats.h](stats/stats.h) |
| [soundfont.h](soundfont/README.md) | Instruments and drums for TinySoundFont | [soundfont.h](https://clover-notebook.net/docs/soundfont.html) · [TinySoundFont](https://github.com/schellingb/TinySoundFont) | [soundfont.h](soundfont/soundfont.h), [soundfont.c](soundfont/soundfont.c) and TinySoundFont |
| [microui_raylib.h](microui_raylib/README.md) | Shows microui's buttons and sliders in a raylib window | [microui_raylib.h](https://clover-notebook.net/docs/microui_raylib.html) · [microui](https://github.com/rxi/microui/blob/master/doc/usage.md) · [raylib](https://www.raylib.com/cheatsheet/cheatsheet.html) | [microui_raylib.h](microui_raylib/microui_raylib.h), microui and raylib |

<a href="plot/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="plot/images/plot-wave-dark.webp"><img src="plot/images/plot-wave-light.webp" height="120" alt="A line plot made with plot.h"></picture></a>
<a href="plot/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="plot/images/plot-heatmap-dark.webp"><img src="plot/images/plot-heatmap-light.webp" height="120" alt="A heatmap made with plot.h"></picture></a>

## Use one

Copy the file of the library into the folder of your program, include it and build:

```c
#include "plot.h"

int main(void) {
    for (int x = 0; x <= 10; x++) plot("Squares", x, x * x);
    return 0;
}
```

In Clover Notebook, the chart appears beside the terminal. Elsewhere, the program saves it as `clover-output.html`, a page for any browser where everything looks the same as in Clover Notebook. The [documentation](https://clover-notebook.net/docs/) explains every function of each library and how to import it in your editor.

With CMake, you can also add this repository to your project:

```cmake
add_subdirectory(clover-libraries)
target_link_libraries(your_program clover::plot clover::stats)
```

For windows, animations and games, use the original [raylib](https://www.raylib.com) or [SDL](https://www.libsdl.org) outside Clover Notebook. It has its own small versions of both for the browser.

## What we promise

- **The same code everywhere.** A program that builds in Clover Notebook builds elsewhere without a change. Clover Notebook uses the files of this repository, not a version of its own.
- **Plain C.** `plot.h`, `picture.h`, `sound.h` and `stats.h` work in every version of C, from C89 to C23, and of C++, from C++98 to C++26. `soundfont.h` and `microui_raylib.h` need C99 or newer, like TinySoundFont and raylib. The first four need no other library and no system function. The only exception is one you ask for: `#define CLOVER_OPEN_PAGE` opens the saved page in your browser, and starts it through the system.
- **The same result.** The [checks](.github/workflows/check.yml) build everything with GCC, Clang, Visual Studio and MinGW, and compare what the programs save byte for byte.

## Change a library

Each folder has everything of one library: its code, its page, an example and its test. `plot.h`, `picture.h` and `sound.h` contain a copy of [shared/clover_output.h](shared/clover_output.h), which saves their page. The styles and scripts of that page are in `shared/page.css`, `shared/page.js`, `plot/page.css` and `plot/page.js`. [plot/chart.js](plot/chart.js) draws the charts, in Clover Notebook too, so they look the same everywhere.

1. Make your change. Change the shared part only in `shared/`, and scripts and styles only in their own files.
2. Run `node update.mjs`. It updates the copies in the headers and the checksums in `libraries.json`.
3. Run the tests: `cmake -S . -B build`, `cmake --build build --config Debug`, `ctest --test-dir build -C Debug`.
4. If the saved page changes on purpose, write the expected one again with `python tests/run.py PROGRAM plot/test-page.html --write`, and look at it in a browser. `node tests/browser.mjs` checks in Chrome that everything on the pages appears.

Complete programs in the documentation are built and run by `tests/examples.py`, and must print what the page says.

## License

[MIT](LICENSE)
