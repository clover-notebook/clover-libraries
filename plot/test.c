/* Draws every kind of chart. The page must be the same as test-page.html with
   every compiler, so the data is exact and random numbers have their own
   generator. */
#include "plot.h"
#include <locale.h>

static void expect_text(double value, int precision, const char *expected) {
    char text[64];
    clover_format(value, precision, text);
    if (strcmp(text, expected)) {
        printf("%s should be %s\n", text, expected);
        exit(2);
    }
}
static void expect(int correct, const char *what) {
    if (!correct) {
        printf("Wrong: %s\n", what);
        exit(2);
    }
}
static double infinity(void) {
    volatile double large = 1e308;
    large *= 10;
    return large;
}

static void check_numbers(void) {
    double ticks[60];
    /* A variable, because some compilers give constants more digits. */
    volatile double large = 1e300;
    clover_range range = {0, 1};
    expect_text(0, 4, "0");
    expect_text(1, 4, "1");
    expect_text(-20, 4, "-20");
    expect_text(1234.56, 4, "1235");
    expect_text(0.5, 4, "0.5");
    expect_text(-0.00125, 4, "-0.00125");
    expect_text(100000, 3, "100000");
    expect_text(2.5e-9, 4, "2.5e-9");
    expect_text(-1e300, 4, "-1e+300");
    expect(clover_floor(2.5) == 2 && clover_floor(-2.5) == -3 && clover_floor(3) == 3 &&
           clover_floor(-0.25) == -1 && clover_floor(large) == large, "clover_floor");
    expect(clover_is_finite(1e308) && clover_is_finite(0) && clover_is_finite(-5e-324) &&
           !clover_is_finite(infinity()) && !clover_is_finite(-infinity()) &&
           !clover_is_finite(infinity() - infinity()), "clover_is_finite");
    expect(clover_ticks(range, 5, ticks) == 6 && ticks[0] == 0 && ticks[5] == 1, "clover_ticks");
    range.from = -DBL_MAX;
    range.to = DBL_MAX;
    expect(clover_ticks(range, 5, ticks) == 3 && ticks[1] == 0, "ticks of the largest range");
}

static void go_wrong(const char *how) {
    int i;
    char name[3] = {0, 0, 0};
    double cell = 0;
    if (!strcmp(how, "bins")) plot_bins(201);
    if (!strcmp(how, "heatmap")) plot_heatmap("A", &cell, 65536, 65536);
    if (!strcmp(how, "null")) plot_heatmap("A", NULL, 1, 1);
    if (!strcmp(how, "points")) for (i = 0; i <= 20000; i++) plot("A", i, i);
    if (!strcmp(how, "charts"))
        for (i = 0; i < 17; i++) {
            plot_chart(NULL, NULL, NULL);
            plot("A", 1, 1);
        }
    for (i = 0; i < 201; i++) {
        name[0] = (char)('a' + i / 26);
        name[1] = (char)('a' + i % 26);
        if (!strcmp(how, "series")) plot(name, 1, 1);
        if (!strcmp(how, "labels")) plot_bar("A", name, 1);
    }
}

int main(int count, char **arguments) {
    static double cells[6 * 8];
    unsigned long seed = 1;
    char long_name[200];
    int i;
    if (count > 1) {
        go_wrong(arguments[1]);
        return 0;
    }
    /* A decimal comma must not reach the page. */
    if (!setlocale(LC_ALL, "de_DE.UTF-8")) setlocale(LC_ALL, "German");
    check_numbers();

    plot_chart("Lines & <more>", "x", "y \xC3\xA9");
    for (i = 0; i <= 40; i++) {
        plot("Square", i / 8.0, i * i / 64.0);
        plot("Line", i / 8.0, -i / 4.0);
    }
    plot("Square", infinity(), 1);
    plot_bar("January", "Paris", 5);
    plot_bar("July", "Paris", 1);
    plot_bar("July", "Paris", 20);
    plot_bar("January", "Oslo", -3);
    plot_bar("July", "Cairo", 28);
    plot("Before every chart", 1, 2);
    plot(NULL, 3, 4);

    plot_chart("Automatic bins", NULL, "values");
    for (i = 0; i < 500; i++) {
        seed = (seed * 1103515245UL + 12345) & 0x7FFFFFFFUL;
        plot_histogram("Random", (double)(seed >> 16 & 63));
    }
    plot_chart("Four bins", NULL, NULL);
    plot_bins(4);
    for (i = 0; i < 16; i++) plot_histogram(i % 3 ? "A" : "B", i);

    for (i = 0; i < 48; i++) cells[i] = i - 16;
    cells[10] = infinity();
    plot_chart("Two colors", "column", "row");
    plot_heatmap("Height", cells, 6, 8);
    for (i = 0; i < 48; i++) cells[i] = i * i;
    plot_heatmap("One color", cells, 8, 6);

    plot_chart("One point", NULL, NULL);
    plot("A", 1, 1);
    /* Cut before the character that does not fit */
    memset(long_name, 'a', 127);
    memcpy(long_name + 127, "\xC3\xA9", 3);
    plot_chart("Large numbers", NULL, NULL);
    plot(long_name, -1e300, 1e12);
    plot(long_name, 1e300, -1e12);
    plot_chart("Not shown, because it has no data", NULL, NULL);
    return 0;
}
