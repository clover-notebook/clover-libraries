# picture.h: show pictures

Clover Picture shows pixels from the memory of a C or C++ program as a picture.

```c
#include "picture.h"
```

## Import it

`picture.h` is one file with everything inside. There is nothing to install or to link.

1. Download [picture.h](https://raw.githubusercontent.com/clover-notebook/clover-libraries/main/picture/picture.h) (right-click, then save).
2. Put it in the folder of your program, next to your `.c` or `.cpp` file.
3. Write `#include "picture.h"` and build as usual.

| Where | What to do |
| --- | --- |
| Clover Notebook | Nothing. The same file is already included. |
| Code::Blocks | **Project > Add files**, then choose `picture.h`. |
| CLion | Put it beside `main.c`. Your `CMakeLists.txt` stays as it is. |
| VS Code | Put it beside your file. |
| Visual Studio | **Project > Add Existing Item**, then choose `picture.h`. |
| Terminal | `gcc main.c -o main` |

It works in every version of C, from C89 to C23, and of C++, from C++98 to C++26, on Windows, macOS and Linux, with GCC, Clang and Visual Studio. The [checks](../.github/workflows/check.yml) try all these systems and compilers after every change.

## All functions

| Function | What it does |
| --- | --- |
| [`show_picture`](#show_picture) | Shows a picture |

## Example

```c
#include "picture.h"

int main(void) {
    static unsigned char pixels[128 * 256 * 3];
    unsigned char *p = pixels;
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 256; x++) {
            *p++ = x;        /* red */
            *p++ = y * 2;    /* green */
            *p++ = 160;      /* blue */
        }
    show_picture("Gradient", pixels, 256, 128, 3);
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/picture-dark.webp">
  <img src="images/picture-light.webp" width="394" alt="The gradient in Clover Notebook, with its title, its size and a button to save it">
</picture>

## Where the pictures appear

In Clover Notebook, pictures appear beside the terminal, or below the notebook cell that made them, and can be saved as PNG files.

In every other program, pictures are saved as a web page when the program ends: `clover-output.html`, in the folder where the program runs. The terminal says so. Open the page in any browser, also offline. Pictures look there as in Clover Notebook, and a button saves each one as a PNG file. `plot.h`, `picture.h` and `sound.h` share one page. The next run replaces it.

- To open the page in your browser at the end of every run, write `#define CLOVER_OPEN_PAGE` above the includes. Clover Notebook ignores this line.
- To save it elsewhere, set the environment variable `CLOVER_OUTPUT` to a path.
- A program that crashes or calls `abort` saves no page. `exit` and the end of `main` do.
- Call the functions from one thread only.

## show_picture

```c
void show_picture(const char *title, const unsigned char *pixels,
                  int width, int height, int channels);
```

| Argument | Meaning |
| --- | --- |
| `title` | The name of the picture, or `NULL` |
| `pixels` | `width` × `height` × `channels` bytes, row by row from the top left, with no gap between rows |
| `width`, `height` | The size in pixels, from 1 to 4096 each |
| `channels` | How many bytes each pixel has |

| `channels` | Bytes of a pixel |
| --- | --- |
| 1 | gray |
| 2 | gray, alpha |
| 3 | red, green, blue |
| 4 | red, green, blue, alpha |

Alpha is the opacity: 0 is transparent and 255 is solid.

The pixels are copied, so you can change or free them afterwards. The layout is the one that `stbi_load` from [stb_image.h](https://github.com/nothings/stb/blob/master/stb_image.h) returns, so a loaded photo can be shown directly.

This example shows one gray byte for each pixel:

```c
#include "picture.h"

int main(void) {
    static unsigned char board[160 * 160];
    for (int y = 0; y < 160; y++)
        for (int x = 0; x < 160; x++)
            board[y * 160 + x] = (x / 20 + y / 20) % 2 ? 40 : 220;
    show_picture("Chessboard", board, 160, 160, 1);
    return 0;
}
```

## Limits

They are the same everywhere.

- 24 pictures in one program or notebook cell. For an animation, use [raylib](https://www.raylib.com) or [SDL](https://www.libsdl.org).
- 32 MiB for all pictures of one run, measured after PNG compression.

A wrong size, a wrong number of channels or a `NULL` pointer stops the program with a message.

## Header

[picture.h](picture.h), MIT license.
