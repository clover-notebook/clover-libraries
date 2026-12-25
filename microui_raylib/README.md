# microui_raylib.h: buttons and sliders in a raylib window

This header connects [microui](https://github.com/rxi/microui) to a [raylib](https://www.raylib.com) window. It draws the interface and passes it the mouse, wheel and keyboard.

```c
#include "microui_raylib.h"   /* also includes microui.h and raylib.h */
```

## Import it

Clover Notebook already includes all of it. Elsewhere, you need raylib and three files:

1. Install raylib 5.5 as its [guides](https://github.com/raysan5/raylib/wiki) explain for your system and editor.
2. Download [microui_raylib.h](https://raw.githubusercontent.com/clover-notebook/clover-libraries/main/microui_raylib/microui_raylib.h), and from microui [microui.h](https://raw.githubusercontent.com/rxi/microui/master/src/microui.h) and [microui.c](https://raw.githubusercontent.com/rxi/microui/master/src/microui.c) (right-click, then save).
3. Put them in the folder of your program and add `microui.c` to it, as the table shows.

| Where | How to add `microui.c` |
| --- | --- |
| Clover Notebook | Nothing to do. |
| Code::Blocks | **Project > Add files**, then choose the three files. |
| CLion | Add it to `add_executable(your_program main.c microui.c)`. |
| VS Code, terminal | `gcc main.c microui.c -o main -lraylib -lm`, and what raylib needs on your system |
| Visual Studio | **Project > Add Existing Item**, then choose the three files. |

It works in C from C99 to C23 and in C++ from C++11 to C++26. The [checks](../.github/workflows/check.yml) compile it with the real raylib 5.5 on Windows, macOS and Linux, but do not open a window.

## All functions

| Function | What it does |
| --- | --- |
| [`mu_raylib_init`](#mu_raylib_init) | Prepares microui. Call it once. |
| [`mu_raylib_input`](#mu_raylib_input) | Passes the mouse and keyboard to microui. Call it before `mu_begin`. |
| [`mu_raylib_draw`](#mu_raylib_draw) | Draws the interface. Call it after `mu_end`. |

The windows, buttons, sliders and text boxes themselves come from microui. Its [usage guide](https://github.com/rxi/microui/blob/master/doc/usage.md) explains them.

## Example

```c
#include "microui_raylib.h"

int main(void) {
    static mu_Context ui;
    float size = 40;
    int widths[] = {-1};
    Color night = {22, 24, 33, 255};
    InitWindow(480, 240, "Circle");
    mu_raylib_init(&ui);
    while (!WindowShouldClose()) {
        mu_raylib_input(&ui);
        mu_begin(&ui);
        if (mu_begin_window(&ui, "Size", mu_rect(20, 20, 200, 100))) {
            mu_layout_row(&ui, 1, widths, 0);
            mu_slider(&ui, &size, 10, 100);
            if (mu_button(&ui, "Reset")) size = 40;
            mu_end_window(&ui);
        }
        mu_end(&ui);

        BeginDrawing();
        ClearBackground(night);
        DrawCircle(350, 120, size, GREEN);
        mu_raylib_draw(&ui);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
```

<img src="images/microui.webp" width="480" alt="A window with a slider and a Reset button beside a green circle">

## mu_raylib_init

```c
void mu_raylib_init(mu_Context *ctx);
```

Call it once, instead of `mu_init`. It also sets the functions microui needs to measure text. `mu_Context` is large, so make it `static` or allocate it.

## mu_raylib_input

```c
void mu_raylib_input(mu_Context *ctx);
```

Call it once in each frame, before `mu_begin`. It passes on the mouse position, the left and right buttons, the wheel, typed text, Shift, Control, Alt, Backspace and Enter. A press reaches microui two frames late, so that a tap on a touch screen works like a click.

## mu_raylib_draw

```c
void mu_raylib_draw(mu_Context *ctx);
```

Call it after `mu_end`, between `BeginDrawing` and `EndDrawing`. What you draw before it appears behind the interface.

## Text size

`MU_RAYLIB_TEXT_SIZE` is the text height in pixels, 14.

## Header

[microui_raylib.h](microui_raylib.h), MIT license. microui has the MIT license and raylib the zlib license.
