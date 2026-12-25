# stats.h: streaming statistics

Clover Stats computes the count, mean, minimum, maximum, variance and standard deviation of numbers as they arrive. It does not store the numbers, so it uses the same small amount of memory for ten values or ten million.

```c
#include "stats.h"
```

## Import it

`stats.h` is one file with everything inside. There is nothing to install or to link.

1. Download [stats.h](https://raw.githubusercontent.com/clover-notebook/clover-libraries/main/stats/stats.h) (right-click, then save).
2. Put it in the folder of your program, next to your `.c` or `.cpp` file.
3. Write `#include "stats.h"` and build as usual.

| Where | What to do |
| --- | --- |
| Clover Notebook | Nothing. The same file is already included. |
| Code::Blocks | **Project > Add files**, then choose `stats.h`. |
| CLion | Put it beside `main.c`. Your `CMakeLists.txt` stays as it is. |
| VS Code | Put it beside your file. |
| Visual Studio | **Project > Add Existing Item**, then choose `stats.h`. |
| Terminal | `gcc main.c -o main -lm` |

`stats.h` uses the math library. On Linux, add `-lm` at the end of the command. In Code::Blocks, add `m` under **Project > Build options > Linker settings**. In CLion, add `target_link_libraries(your_program m)`. Windows and macOS need nothing.

It works in every version of C, from C89 to C23, and of C++, from C++98 to C++26, on Windows, macOS and Linux, with GCC, Clang and Visual Studio. The [checks](../.github/workflows/check.yml) try all these systems and compilers after every change.

## All functions

| Name | What it does |
| --- | --- |
| [`Stats`](#stats) | The structure that holds the running results |
| [`stats_push`](#stats_push) | Adds a value |
| [`stats_mean`](#stats_mean) | Returns the mean |
| [`stats_variance`](#stats_variance) | Returns the population variance |
| [`stats_stddev`](#stats_stddev) | Returns the population standard deviation |

## Example

```c
#include <stdio.h>
#include "stats.h"

int main(void) {
    Stats s = {0};
    double scores[] = {2, 4, 4, 4, 5, 5, 7, 9};
    for (int i = 0; i < 8; i++) stats_push(&s, scores[i]);
    printf("%d values from %g to %g\n", (int)s.count, s.min, s.max);
    printf("Mean %.2f, SD %.2f\n", stats_mean(&s), stats_stddev(&s));
    return 0;
}
```

It prints:

```text
8 values from 2 to 9
Mean 5.00, SD 2.00
```

The results are up to date after every value. With [plot.h](../plot/README.md), you can watch the mean settle:

```c
#include <stdlib.h>
#include "plot.h"
#include "stats.h"

int main(void) {
    Stats s = {0};
    plot_chart("Mean of dice rolls", "rolls", NULL);
    for (int roll = 1; roll <= 400; roll++) {
        stats_push(&s, rand() % 6 + 1);
        plot("Mean so far", roll, stats_mean(&s));
        plot("Expected", roll, 3.5);
    }
    return 0;
}
```

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/stats-mean-dark.webp">
  <img src="images/stats-mean-light.webp" width="650" alt="The mean jumps at first and then settles near the expected 3.5">
</picture>

## Stats

```c
typedef struct Stats {
    size_t count;
    double mean, m2, min, max;
} Stats;
```

Always start with `Stats s = {0};`. To start again, assign a new one that is `{0}`.

| Field | Meaning |
| --- | --- |
| `count` | How many values were added |
| `min`, `max` | The smallest and largest value. Only meaningful when `count` is not 0. |
| `mean` | The mean so far. Prefer `stats_mean`, which also handles an empty `Stats`. |
| `m2` | The sum of squared distances from the mean, used for the variance |

Read the fields, but let `stats_push` change them.

## stats_push

```c
void stats_push(Stats *s, double value);
```

Adds one value. It uses Welford's method, which stays accurate when the values are large and close together. A NaN makes the mean and the variance NaN.

```c
#include <stdio.h>
#include "stats.h"

int main(void) {
    Stats temperature = {0};
    stats_push(&temperature, 18.5);
    stats_push(&temperature, 21);
    stats_push(&temperature, 16.25);
    printf("From %.2f to %.2f\n", temperature.min, temperature.max);
    return 0;
}
```

```text
From 16.25 to 21.00
```

## stats_mean

```c
double stats_mean(const Stats *s);
```

Returns the mean, or NaN if no value was added.

```c
#include <stdio.h>
#include "stats.h"

int main(void) {
    Stats s = {0};
    for (int i = 1; i <= 100; i++) stats_push(&s, i);
    printf("%.1f\n", stats_mean(&s));
    return 0;
}
```

```text
50.5
```

## stats_variance

```c
double stats_variance(const Stats *s);
```

Returns the population variance, which divides by `count`, or NaN if no value was added. For the sample variance of at least two values, use `s.m2 / (s.count - 1)`:

```c
#include <stdio.h>
#include "stats.h"

int main(void) {
    Stats s = {0};
    for (int i = 1; i <= 4; i++) stats_push(&s, i);
    printf("Population %.4f, sample %.4f\n", stats_variance(&s), s.m2 / (s.count - 1));
    return 0;
}
```

```text
Population 1.2500, sample 1.6667
```

## stats_stddev

```c
double stats_stddev(const Stats *s);
```

Returns the population standard deviation, the square root of `stats_variance`, or NaN if no value was added.

```c
#include <stdio.h>
#include "stats.h"

int main(void) {
    Stats s = {0};
    for (int i = 0; i < 10; i++) stats_push(&s, i % 2 ? 10 : 20);
    printf("%.1f around %.1f\n", stats_stddev(&s), stats_mean(&s));
    return 0;
}
```

```text
5.0 around 15.0
```

## Header

[stats.h](stats.h), MIT license.
