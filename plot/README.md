# plot.h: charts

Clover Plot draws line plots, bar charts, histograms and heatmaps from a C or C++ program.

```c
#include "plot.h"
```

## Import it

`plot.h` is one file with everything inside. There is nothing to install or to link.

1. Download [plot.h](https://raw.githubusercontent.com/clover-notebook/clover-libraries/main/plot/plot.h) (right-click, then save).
2. Put it in the folder of your program, next to your `.c` or `.cpp` file.
3. Write `#include "plot.h"` and build as usual.

| Where | What to do |
| --- | --- |
| Clover Notebook | Nothing. The same file is already included. |
| Code::Blocks | **Project > Add files**, then choose `plot.h`. |
| CLion | Put it beside `main.c`. Your `CMakeLists.txt` stays as it is. |
| VS Code | Put it beside your file. |
| Visual Studio | **Project > Add Existing Item**, then choose `plot.h`. |
| Terminal | `gcc main.c -o main -lm` |

On Linux, programs that use `<math.h>` need `-lm` at the end of the command. In Code::Blocks, add `m` under **Project > Build options > Linker settings**. In CLion, add `target_link_libraries(your_program m)`.

It works in every version of C, from C89 to C23, and of C++, from C++98 to C++26, on Windows, macOS and Linux, with GCC, Clang and Visual Studio. The [checks](../.github/workflows/check.yml) try all these systems and compilers after every change.

## All functions

| Function | What it does |
| --- | --- |
| [`plot`](#plot) | Adds a point to a line |
| [`plot_bar`](#plot_bar) | Sets one bar of a bar chart |
| [`plot_histogram`](#plot_histogram) | Adds a value to a histogram |
| [`plot_bins`](#plot_bins) | Chooses the number of histogram bins |
| [`plot_heatmap`](#plot_heatmap) | Shows a table of numbers as colors |
| [`plot_chart`](#plot_chart) | Starts a new chart with a title and axis names |

No function returns a value or needs cleaning up. Text is UTF-8.

## Example

```c
#include <math.h>
#include "plot.h"

int main(void) {
    plot_chart("Damped wave", "seconds", "height");
    for (int i = 0; i <= 200; ++i) {
        double x = i / 20.0;
        plot("Wave", x, exp(-x / 4) * cos(4 * x));
        plot("Limit", x, exp(-x / 4));
    }
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-wave-dark.webp">
  <img src="images/plot-wave-light.webp" width="650" alt="Line plot with a damped wave that stays below a falling limit">
</picture>

## Where the charts appear

In Clover Notebook, charts appear beside the terminal, or below the notebook cell that made them. Point at a chart to read its values, enlarge it or save it as a PNG file.

In every other program, charts are saved as a web page when the program ends: `clover-output.html`, in the folder where the program runs. The terminal says so. Open the page in any browser, also offline. Charts look and work there as in Clover Notebook: point at one to read its values, click a name to hide its data, enlarge the chart or save it as a PNG file. Dark computers get a dark page. `plot.h`, `picture.h` and `sound.h` share one page. The next run replaces it.

- To open the page in your browser at the end of every run, write `#define CLOVER_OPEN_PAGE` above the includes. Clover Notebook ignores this line.
- To save it elsewhere, set the environment variable `CLOVER_OUTPUT` to a path.
- A program that crashes or calls `abort` saves no page. `exit` and the end of `main` do.
- Call the functions from one thread only.

## How charts are chosen

Data goes to the latest chart. Another kind of data starts another chart, so a `plot_bar` after a `plot_histogram` makes a second chart. To start another chart of the same kind, call `plot_chart`.

Points drawn with `plot` before any chart was started share one line plot without a title. In a notebook, every cell starts with no chart.

## plot

```c
void plot(const char *series, double x, double y);
```

Adds the point (`x`, `y`) to the line named `series`. The first point of a new name starts a line. Points are joined in the order you add them. A point with an infinite value or NaN is skipped.

| Argument | Meaning |
| --- | --- |
| `series` | The name of the line, shown above the chart |
| `x`, `y` | The position of the point |

```c
#include "plot.h"

int main(void) {
    for (int x = 0; x <= 10; x++) {
        plot("Squares", x, x * x);
        plot("Triangular numbers", x, x * (x + 1) / 2);
    }
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-dark.webp">
  <img src="images/plot-light.webp" width="650" alt="Two rising lines, one for each series">
</picture>

## plot_bar

```c
void plot_bar(const char *series, const char *label, double value);
```

Sets the bar of `series` above `label`. Each series has its own color, and the bars of one label stand together. Setting the same bar again replaces its value.

| Argument | Meaning |
| --- | --- |
| `series` | The name of the series, shown above the chart |
| `label` | The text below the bar |
| `value` | The height, which can be negative. An infinite value or NaN is skipped. |

```c
#include "plot.h"

int main(void) {
    plot_bar("January", "Paris", 5);
    plot_bar("July", "Paris", 20);
    plot_bar("January", "Oslo", -3);
    plot_bar("July", "Oslo", 18);
    plot_bar("January", "Cairo", 14);
    plot_bar("July", "Cairo", 28);
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-bar-dark.webp">
  <img src="images/plot-bar-light.webp" width="650" alt="Bar chart with a bar for January and one for July above Paris, Oslo and Cairo">
</picture>

## plot_histogram

```c
void plot_histogram(const char *series, double value);
```

Adds one value to a histogram, which counts how many values fall into each interval, called a bin. Call it once for each value. All series of a histogram share the same bins.

| Argument | Meaning |
| --- | --- |
| `series` | The name of the series, shown above the chart |
| `value` | The value to count. An infinite value or NaN is skipped. |

```c
#include <stdlib.h>
#include "plot.h"

int main(void) {
    plot_chart("Sum of ten dice", "sum", "rolls");
    for (int i = 0; i < 2000; i++) {
        int sum = 0;
        for (int die = 0; die < 10; die++) sum += rand() % 6 + 1;
        plot_histogram("Rolls", sum);
    }
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-histogram-dark.webp">
  <img src="images/plot-histogram-light.webp" width="650" alt="Histogram of dice sums, highest in the middle">
</picture>

## plot_bins

```c
void plot_bins(int count);
```

Sets the number of bins. It applies to the current histogram, or to the next one if there is none yet. `plot_chart` sets it back to 0, so call `plot_bins` after it. More bins show more detail, but also more chance.

| Argument | Meaning |
| --- | --- |
| `count` | From 1 to 200, or 0 for an automatic number |

```c
#include <stdlib.h>
#include "plot.h"

int main(void) {
    int counts[] = {6, 60};
    for (int chart = 0; chart < 2; chart++) {
        plot_chart(chart ? "60 bins" : "6 bins", NULL, NULL);
        plot_bins(counts[chart]);
        srand(1);
        for (int i = 0; i < 1500; i++)
            plot_histogram("Values", (double)rand() / RAND_MAX + (double)rand() / RAND_MAX);
    }
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-bins-dark.webp">
  <img src="images/plot-bins-light.webp" width="650" alt="The same values with 6 wide bins, then with 60 narrow bins">
</picture>

## plot_heatmap

```c
void plot_heatmap(const char *name, const double *values, int rows, int columns);
```

Shows `rows` × `columns` numbers as colors, row by row from the top. The values are copied, so you can reuse the array. An infinite value or NaN has no color. Every call makes a new chart.

| Argument | Meaning |
| --- | --- |
| `name` | The name of the numbers, shown above the chart |
| `values` | All the numbers, one row after the other |
| `rows`, `columns` | The size of the table |

```c
#include <math.h>
#include "plot.h"

int main(void) {
    double hills[24][48];
    for (int row = 0; row < 24; row++)
        for (int column = 0; column < 48; column++)
            hills[row][column] = sin(column / 6.0) * cos(row / 4.0);
    plot_chart("Hills", "column", "row");
    plot_heatmap("Height", &hills[0][0], 24, 48);
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-heatmap-dark.webp">
  <img src="images/plot-heatmap-light.webp" width="650" alt="Heatmap with round hills and valleys, and a color scale">
</picture>

## plot_chart

```c
void plot_chart(const char *title, const char *x_axis, const char *y_axis);
```

Starts a new chart. The next data decides its kind. A chart without data is not shown.

| Argument | Meaning |
| --- | --- |
| `title` | The text above the chart, or `NULL` |
| `x_axis`, `y_axis` | The names of the axes, or `NULL` |

```c
#include <math.h>
#include "plot.h"

int main(void) {
    plot_chart("Cooling coffee", "minutes", "°C");
    for (int minute = 0; minute <= 60; minute++)
        plot("Coffee", minute, 20 + 65 * exp(-minute / 18.0));
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/plot-chart-dark.webp">
  <img src="images/plot-chart-light.webp" width="650" alt="Falling line with a title above it and a name on each axis">
</picture>

In Visual Studio, add `/utf-8` to the compiler options for characters such as °.

## Limits

They are the same everywhere, so that a program that works in one place also works in the others.

| Limit | Value |
| --- | --- |
| Charts in one program or notebook cell | 16 |
| Series in one chart | 16 |
| Points, bars and histogram values in one run | 20,000 |
| Heatmap values in one run | 65,536 |
| Labels in one bar chart | 200 |
| Length of a series name, label or heatmap name | 128 bytes, the rest is cut |
| Length of a title or axis name | 512 bytes, the rest is cut |

Going over a limit stops the program with a message that names it, except where the text is cut.

## Header

[plot.h](plot.h), MIT license.
