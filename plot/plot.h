#ifndef CLOVER_PLOT_H
#define CLOVER_PLOT_H
/* Charts for the program's output, or for the current notebook cell. Data goes
   to the latest chart. A different kind of data starts another chart.

   plot(series, x, y)                 Appends a point to a line.
   plot_chart(title, x_axis, y_axis)  Starts a chart. Any text can be NULL.
   plot_bar(series, label, value)     Sets the bar of a series above a label.
   plot_histogram(series, value)      Adds one value to a histogram, which
                                      counts how often values occur.
   plot_bins(count)                   Chooses the number of histogram bins.
                                      0 lets Clover Notebook choose.
   plot_heatmap(name, values, rows, columns)
                                      Shows a table of numbers as colors, row by
                                      row from the top. */
/* The same in every program, so that one that builds in Clover Notebook also
   builds elsewhere, and the other way around. */
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef CLOVER_NOTEBOOK
#ifdef __cplusplus
extern "C" {
#endif
#define CL_IMPORT(name) __attribute__((import_module("clover"), import_name(#name)))
CL_IMPORT(plot) void plot(const char *series, double x, double y);
CL_IMPORT(plot_chart) void plot_chart(const char *title, const char *x_axis, const char *y_axis);
CL_IMPORT(plot_bar) void plot_bar(const char *series, const char *label, double value);
CL_IMPORT(plot_histogram) void plot_histogram(const char *series, double value);
CL_IMPORT(plot_bins) void plot_bins(int count);
CL_IMPORT(plot_heatmap) void plot_heatmap(const char *name, const double *values, int rows, int columns);
#undef CL_IMPORT
#ifdef __cplusplus
}
#endif
#else
/* Elsewhere, charts go into a web page, as described below. They are
   drawn as SVG, by the same rules as in Clover Notebook. Nothing here needs the
   math library, which some systems link only on request. */
/* ---- shared/clover_output.h: change it there, not here ---- */
#ifndef CLOVER_OUTPUT_H
#define CLOVER_OUTPUT_H
/* What plot.h, picture.h and sound.h share outside Clover Notebook. Programs
   include those headers, not this one.

   There is no window to draw in on every computer, but there is a browser. So
   everything a program shows is collected here, and saved as one web page when
   the program ends: clover-output.html, or the path in the environment variable
   CLOVER_OUTPUT.

   Everything is in the header, so there is nothing to compile or to link. It is
   written in C89 without any system function, and is valid C++ as well. */
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_MSC_VER)
#pragma warning(push)
/* Visual Studio turns the standard fopen, getenv and sprintf into errors. */
#pragma warning(disable : 4996)
#endif

#if defined(__cplusplus) || (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L)
#define CLOVER_FUNCTION static inline
#elif defined(__GNUC__)
#define CLOVER_FUNCTION static __inline__
#elif defined(_MSC_VER)
#define CLOVER_FUNCTION static __inline
#else
#define CLOVER_FUNCTION static
#endif

/* All files of a program must add to the same page. These keep one copy of a
   variable that several files define. With another compiler, include the
   headers in one file of the program only. */
#if defined(_MSC_VER) || (defined(_WIN32) && defined(__GNUC__))
#define CLOVER_ONE_COPY __declspec(selectany)
#elif defined(__GNUC__) || defined(__clang__) || defined(__TINYC__)
#define CLOVER_ONE_COPY __attribute__((weak))
#else
#define CLOVER_ONE_COPY static
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* One chart, picture or sound. */
typedef struct clover_item {
    struct clover_item *next;
    void (*write)(FILE *file, const struct clover_item *item);
    void *data;
} clover_item;

typedef struct clover_output {
    clover_item *first, *last;
    int pictures, sounds;
    size_t picture_bytes, sound_bytes;
    /* Belongs to plot.h */
    void *plot;
} clover_output;

CLOVER_ONE_COPY clover_output *clover_shared_output = NULL;

/* Clover Notebook stops a program at a wrong call, so this does the same. */
CLOVER_FUNCTION void clover_fail(const char *message) {
    fflush(stdout);
    fprintf(stderr, "Clover Notebook: %s\n", message);
    exit(EXIT_FAILURE);
}
CLOVER_FUNCTION void *clover_allocate(size_t size) {
    void *memory = calloc(1, size ? size : 1);
    if (!memory) clover_fail("There is not enough memory for the output.");
    return memory;
}
/* Makes room for one more element. The room doubles, so adding stays fast. */
CLOVER_FUNCTION void *clover_grow(void *list, size_t count, size_t size) {
    void *grown;
    if (count && (count & (count - 1))) return list;
    grown = realloc(list, (count ? count * 2 : 1) * size);
    if (!grown) clover_fail("There is not enough memory for the output.");
    return grown;
}

/* Copies at most limit bytes and never cuts through a UTF-8 character. */
CLOVER_FUNCTION char *clover_copy_text(const char *text, size_t limit) {
    size_t length = 0;
    char *copy;
    if (!text) text = "";
    while (length < limit && text[length]) length++;
    if (text[length])
        while (length && ((unsigned char)text[length] & 0xC0) == 0x80) length--;
    copy = (char *)clover_allocate(length + 1);
    memcpy(copy, text, length);
    return copy;
}
CLOVER_FUNCTION void clover_write_text(FILE *file, const char *text) {
    for (; *text; text++) {
        switch (*text) {
        case '&': fputs("&amp;", file); break;
        case '<': fputs("&lt;", file); break;
        case '>': fputs("&gt;", file); break;
        case '"': fputs("&quot;", file); break;
        default:
            /* Control characters are not allowed in a web page. */
            fputc((unsigned char)*text < 32 ? ' ' : *text, file);
        }
    }
}

/* A growing list of bytes */
typedef struct clover_bytes {
    unsigned char *data;
    size_t size, room;
} clover_bytes;
CLOVER_FUNCTION void clover_put(clover_bytes *bytes, unsigned long value) {
    if (bytes->size == bytes->room) {
        size_t room = bytes->room ? bytes->room * 2 : 256;
        unsigned char *grown = (unsigned char *)realloc(bytes->data, room);
        if (!grown) clover_fail("There is not enough memory for the output.");
        bytes->data = grown;
        bytes->room = room;
    }
    bytes->data[bytes->size++] = (unsigned char)(value & 255);
}
CLOVER_FUNCTION void clover_put_text(clover_bytes *bytes, const char *text) {
    for (; *text; text++) clover_put(bytes, (unsigned char)*text);
}
CLOVER_FUNCTION void clover_write_base64(FILE *file, const clover_bytes *bytes) {
    static const char digits[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i;
    for (i = 0; i < bytes->size; i += 3) {
        size_t left = bytes->size - i;
        unsigned long group = (unsigned long)bytes->data[i] << 16;
        if (left > 1) group |= (unsigned long)bytes->data[i + 1] << 8;
        if (left > 2) group |= bytes->data[i + 2];
        fputc(digits[group >> 18 & 63], file);
        fputc(digits[group >> 12 & 63], file);
        fputc(left > 1 ? digits[group >> 6 & 63] : '=', file);
        fputc(left > 2 ? digits[group & 63] : '=', file);
    }
}

/* PNG stores its data in the DEFLATE format (RFC 1951). This writes one block
   with the fixed codes, which is short to write and good enough. */
typedef struct clover_bits {
    clover_bytes *out;
    unsigned long waiting;
    int count;
} clover_bits;
CLOVER_FUNCTION void clover_put_bits(clover_bits *bits, unsigned long value, int count) {
    bits->waiting |= value << bits->count;
    bits->count += count;
    while (bits->count >= 8) {
        clover_put(bits->out, bits->waiting);
        bits->waiting >>= 8;
        bits->count -= 8;
    }
}
/* Huffman codes start with their highest bit. */
CLOVER_FUNCTION void clover_put_code(clover_bits *bits, unsigned long code, int count) {
    unsigned long turned = 0;
    int i;
    for (i = 0; i < count; i++) turned |= (code >> i & 1) << (count - 1 - i);
    clover_put_bits(bits, turned, count);
}
CLOVER_FUNCTION void clover_put_symbol(clover_bits *bits, unsigned long symbol) {
    if (symbol < 144) clover_put_code(bits, 48 + symbol, 8);
    else if (symbol < 256) clover_put_code(bits, 400 + symbol - 144, 9);
    else if (symbol < 280) clover_put_code(bits, symbol - 256, 7);
    else clover_put_code(bits, 192 + symbol - 280, 8);
}
CLOVER_FUNCTION void clover_put_match(clover_bits *bits, unsigned long length,
                                      unsigned long distance) {
    unsigned long code = 0, base = 3, extra = 0;
    if (length == 258) {
        clover_put_symbol(bits, 285);
    } else {
        /* The first 8 codes are one length each. Then every 4 double it. */
        while (length >= base + (1UL << extra)) {
            base += 1UL << extra;
            code++;
            if (code >= 8 && code % 4 == 0) extra++;
        }
        clover_put_symbol(bits, 257 + code);
        clover_put_bits(bits, length - base, (int)extra);
    }
    code = 0;
    base = 1;
    extra = 0;
    while (distance >= base + (1UL << extra)) {
        base += 1UL << extra;
        code++;
        if (code >= 4 && code % 2 == 0) extra++;
    }
    clover_put_code(bits, code, 5);
    clover_put_bits(bits, distance - base, (int)extra);
}
CLOVER_FUNCTION void clover_compress(clover_bytes *out, const unsigned char *data,
                                     size_t size) {
    /* Where each group of three bytes was seen last, plus one */
    size_t *seen = (size_t *)clover_allocate(32768 * sizeof *seen);
    size_t at = 0, i;
    unsigned long a = 1, b = 0;
    clover_bits bits;
    bits.out = out;
    bits.waiting = 0;
    bits.count = 0;
    clover_put(out, 0x78);
    clover_put(out, 0x01);
    clover_put_bits(&bits, 3, 3);
    while (at < size) {
        size_t length = 0, distance = 0, end;
        if (size - at >= 3) {
            unsigned long key = ((unsigned long)data[at] << 10 ^
                                 (unsigned long)data[at + 1] << 5 ^ data[at + 2]) & 32767;
            size_t before = seen[key];
            if (before && at + 1 - before <= 32768) {
                distance = at + 1 - before;
                while (length < 258 && at + length < size &&
                       data[at + length] == data[at + length - distance]) length++;
            }
        }
        if (length < 3) {
            clover_put_symbol(&bits, data[at]);
            length = 1;
        } else {
            clover_put_match(&bits, (unsigned long)length, (unsigned long)distance);
        }
        for (end = at + length; at < end; at++)
            if (size - at >= 3)
                seen[((unsigned long)data[at] << 10 ^ (unsigned long)data[at + 1] << 5 ^
                      data[at + 2]) & 32767] = at + 1;
    }
    clover_put_symbol(&bits, 256);
    if (bits.count) clover_put_bits(&bits, 0, 8 - bits.count);
    free(seen);
    for (i = 0; i < size; i++) {
        a = (a + data[i]) % 65521;
        b = (b + a) % 65521;
    }
    clover_put(out, b >> 8);
    clover_put(out, b);
    clover_put(out, a >> 8);
    clover_put(out, a);
}

CLOVER_FUNCTION void clover_put_big32(clover_bytes *out, unsigned long value) {
    clover_put(out, value >> 24);
    clover_put(out, value >> 16);
    clover_put(out, value >> 8);
    clover_put(out, value);
}
/* The length of a PNG chunk is known only at its end. */
CLOVER_FUNCTION size_t clover_open_chunk(clover_bytes *out, const char *type) {
    clover_put_big32(out, 0);
    clover_put_text(out, type);
    return out->size;
}
CLOVER_FUNCTION void clover_close_chunk(clover_bytes *out, size_t start) {
    unsigned long table[256], crc = 0xFFFFFFFFUL, size = (unsigned long)(out->size - start);
    size_t i;
    for (i = 0; i < 256; i++) {
        int k;
        table[i] = (unsigned long)i;
        for (k = 0; k < 8; k++)
            table[i] = table[i] & 1 ? 0xEDB88320UL ^ table[i] >> 1 : table[i] >> 1;
    }
    for (i = 0; i < 4; i++) out->data[start - 8 + i] = (unsigned char)(size >> (24 - 8 * i) & 255);
    for (i = start - 4; i < out->size; i++)
        crc = table[(crc ^ out->data[i]) & 255] ^ crc >> 8;
    clover_put_big32(out, crc ^ 0xFFFFFFFFUL);
}
/* Pixels have 1 (gray), 2 (gray, alpha), 3 (RGB) or 4 (RGBA) bytes. */
CLOVER_FUNCTION clover_bytes clover_encode_png(const unsigned char *pixels, int width,
                                               int height, int channels) {
    static const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    static const unsigned char color_types[4] = {0, 4, 2, 6};
    size_t step = (size_t)channels, stride = (size_t)width * step, start, i;
    size_t size = (stride + 1) * (size_t)height;
    unsigned char *rows = (unsigned char *)clover_allocate(size), *to = rows;
    clover_bytes out = {NULL, 0, 0};
    int y;
    for (y = 0; y < height; y++) {
        const unsigned char *row = pixels + (size_t)y * stride;
        /* Each row stores its difference to the pixel on the left, which
           makes photos and gradients much smaller. */
        *to++ = 1;
        for (i = 0; i < stride; i++)
            *to++ = (unsigned char)((row[i] - (i < step ? 0 : row[i - step])) & 255);
    }
    for (i = 0; i < 8; i++) clover_put(&out, signature[i]);
    start = clover_open_chunk(&out, "IHDR");
    clover_put_big32(&out, (unsigned long)width);
    clover_put_big32(&out, (unsigned long)height);
    clover_put(&out, 8);
    clover_put(&out, color_types[channels - 1]);
    for (i = 0; i < 3; i++) clover_put(&out, 0);
    clover_close_chunk(&out, start);
    start = clover_open_chunk(&out, "IDAT");
    clover_compress(&out, rows, size);
    clover_close_chunk(&out, start);
    start = clover_open_chunk(&out, "IEND");
    clover_close_chunk(&out, start);
    free(rows);
    return out;
}

CLOVER_FUNCTION void clover_write_page(FILE *file, const clover_output *output) {
    const clover_item *item;
    fputs("<!DOCTYPE html>\n<html lang=\"en\">\n<meta charset=\"utf-8\">\n"
          "<meta name=\"viewport\" content=\"width=device-width\">\n"
          "<title>Output - Clover Notebook</title>\n<style>\n"
          ":root{color-scheme:light dark;--page:#f4f7f5;--card:#fff;--text:#17211d;"
          "--soft:#5c6b65;--edge:#dfe7e3;--accent:#00835d}\n"
          "@media(prefers-color-scheme:dark){:root{--page:#111514;--card:#1a201e;"
          "--text:#e8efec;--soft:#97a59f;--edge:#2c3532;--accent:#0ae2a2}}\n", file);
    fputs("body{margin:0 auto;padding:24px 16px;max-width:880px;background:var(--page);"
          "color:var(--text);font:14px system-ui,sans-serif}\n"
          "h1{margin:0 0 16px;font-size:15px;color:var(--accent)}\n"
          "figure{margin:0 0 16px;padding:16px;border:1px solid var(--edge);"
          "border-radius:12px;background:var(--card);overflow-wrap:anywhere}\n"
          "figcaption{margin-bottom:10px;font-weight:600}\n"
          "figcaption span{margin-left:8px;font-weight:400;color:var(--soft)}\n"
          "svg,audio{display:block;width:100%}\n"
          "img{display:block;max-width:100%;height:auto}\n", file);
    fputs(".legend{display:flex;flex-wrap:wrap;gap:4px 16px;margin-bottom:8px;color:var(--soft)}\n"
          ".legend i{display:inline-block;width:10px;height:10px;margin-right:6px;"
          "border-radius:3px}\n"
          "svg text{fill:var(--soft);font:11px ui-monospace,Consolas,Menlo,monospace}\n"
          "svg .title{fill:var(--text);font:600 13px system-ui,sans-serif}\n"
          "svg .grid{stroke:var(--edge)}svg .zero{stroke:var(--soft);stroke-opacity:.5}\n"
          "</style>\n<h1>Clover Notebook</h1>\n", file);
    for (item = output->first; item; item = item->next) item->write(file, item);
    fputs("</html>\n", file);
}
CLOVER_FUNCTION void clover_save_output(void) {
    const clover_output *output = clover_shared_output;
    const char *path = getenv("CLOVER_OUTPUT");
    FILE *file;
    int saved;
    if (!output || !output->first) return;
    if (!path || !*path) path = "clover-output.html";
    fflush(stdout);
    file = fopen(path, "wb");
    saved = file != NULL;
    if (file) {
        clover_write_page(file, output);
        saved = !ferror(file);
        if (fclose(file)) saved = 0;
    }
    if (saved)
        fprintf(stderr, "Clover Notebook: the charts, pictures and sounds are in %s. "
                        "Open it in a browser.\n", path);
    else
        fprintf(stderr, "Clover Notebook: could not save %s. Set the environment variable "
                        "CLOVER_OUTPUT to a path that can be written.\n", path);
}

CLOVER_FUNCTION clover_output *clover_get_output(void) {
    if (!clover_shared_output) {
        clover_shared_output = (clover_output *)clover_allocate(sizeof(clover_output));
        if (atexit(clover_save_output))
            clover_fail("The output can't be saved when the program ends.");
    }
    return clover_shared_output;
}
CLOVER_FUNCTION clover_item *clover_new_item(
    void (*write)(FILE *file, const clover_item *item), void *data) {
    clover_item *item = (clover_item *)clover_allocate(sizeof *item);
    item->write = write;
    item->data = data;
    return item;
}
CLOVER_FUNCTION void clover_add_item(
    void (*write)(FILE *file, const clover_item *item), void *data) {
    clover_output *output = clover_get_output();
    clover_item *item = clover_new_item(write, data);
    if (output->last) output->last->next = item;
    else output->first = item;
    output->last = item;
}

#ifdef __cplusplus
}
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#endif
/* ---- end of shared/clover_output.h ---- */
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
#ifdef __cplusplus
extern "C" {
#endif

enum { CLOVER_EMPTY, CLOVER_LINES, CLOVER_BARS, CLOVER_HISTOGRAM, CLOVER_HEATMAP };

/* Lines store x and y in turn. Bars store one value for each label. */
typedef struct clover_series {
    char *name;
    double *values;
    /* Whether a bar was set, by label */
    unsigned char *set;
    size_t count;
} clover_series;

typedef struct clover_chart {
    int kind;
    char *title, *x, *y;
    clover_series series[16];
    int series_count;
    char *labels[200];
    int label_count;
    /* 0 for an automatic number */
    int bins;
    /* Of a heatmap, whose values are in the first series */
    int rows, columns;
} clover_chart;

typedef struct clover_plot_state {
    /* Has titles but no data yet */
    clover_chart *started;
    clover_chart *current;
    /* For points that belong to no chart */
    clover_chart *loose;
    int bins, charts;
    long points, cells;
} clover_plot_state;

/* True for every number but infinity and NaN. It reads the bits, because
   comparisons are left out by options such as -ffast-math. */
CLOVER_FUNCTION int clover_is_finite(double value) {
    unsigned char bytes[sizeof(double)];
    const double one = 1;
    int high, low;
    memcpy(bytes, &one, sizeof bytes);
    high = bytes[0] ? 0 : (int)sizeof bytes - 1;
    low = bytes[0] ? 1 : high - 1;
    memcpy(bytes, &value, sizeof bytes);
    return !((bytes[high] & 0x7F) == 0x7F && (bytes[low] & 0xF0) == 0xF0);
}
CLOVER_FUNCTION double clover_floor(double value) {
    /* From here on, every double is a whole number. */
    const double whole = 4503599627370496.0;
    volatile double rounded;
    if (!(value > -whole && value < whole)) return value;
    if (value >= 0) {
        rounded = value + whole;
        rounded -= whole;
    } else {
        rounded = value - whole;
        rounded += whole;
    }
    return rounded > value ? rounded - 1 : rounded;
}
CLOVER_FUNCTION double clover_power_of_ten(int exponent) {
    double power = 1;
    int i;
    for (i = exponent < 0 ? -exponent : exponent; i > 0; i--) power *= 10;
    return exponent < 0 ? 1 / power : power;
}

/* Finds the digits of a number and the exponent of the first one. printf writes
   a decimal comma in some languages, so only digits are taken from it. */
CLOVER_FUNCTION int clover_digits(double value, int count, char *digits) {
    char text[64];
    const char *from = text;
    int exponent;
    if (value < 0) value = -value;
    /* macOS warns about sprintf, and the oldest versions of C have no snprintf. */
#if defined(__APPLE__)
    snprintf(text, sizeof text, "%.*e", count - 1, value);
#else
    sprintf(text, "%.*e", count - 1, value);
#endif
    for (; *from && *from != 'e'; from++)
        if (*from >= '0' && *from <= '9' && count-- > 0) *digits++ = *from;
    *digits = 0;
    exponent = *from ? atoi(from + 1) : 0;
    return exponent;
}
/* Writes a number for people, without the zeros at its end. */
CLOVER_FUNCTION void clover_format(double value, int precision, char *out) {
    char digits[32];
    int exponent = clover_digits(value, precision, digits), length, i;
    if (value == 0) {
        strcpy(out, "0");
        return;
    }
    for (length = precision; length > 1 && digits[length - 1] == '0'; length--) {}
    if (value < 0) *out++ = '-';
    if (exponent >= 7 || exponent < -6) {
        *out++ = digits[0];
        if (length > 1) *out++ = '.';
        for (i = 1; i < length; i++) *out++ = digits[i];
        *out++ = 'e';
        *out++ = exponent < 0 ? '-' : '+';
        if (exponent < 0) exponent = -exponent;
        if (exponent >= 100) *out++ = (char)('0' + exponent / 100);
        if (exponent >= 10) *out++ = (char)('0' + exponent / 10 % 10);
        *out++ = (char)('0' + exponent % 10);
        *out = 0;
        return;
    }
    if (exponent < 0) {
        *out++ = '0';
        *out++ = '.';
        for (i = -1; i > exponent; i--) *out++ = '0';
    }
    for (i = 0; i < length || i <= exponent; i++) {
        if (i && i == exponent + 1) *out++ = '.';
        *out++ = i < length ? digits[i] : '0';
    }
    *out = 0;
}
/* Writes a position in the chart. */
CLOVER_FUNCTION void clover_write_position(FILE *file, double value) {
    long hundredths;
    if (!clover_is_finite(value)) value = 0;
    if (value > 1e6) value = 1e6;
    if (value < -1e6) value = -1e6;
    hundredths = (long)(value * 100 + (value < 0 ? -0.5 : 0.5));
    if (hundredths < 0) {
        fputc('-', file);
        hundredths = -hundredths;
    }
    fprintf(file, "%ld.%02ld", hundredths / 100, hundredths % 100);
}
/* Writes text where each # stands for the next of up to 4 positions. */
CLOVER_FUNCTION void clover_write_shape(FILE *file, const char *text, double a, double b,
                                        double c, double d) {
    double values[4];
    int next = 0;
    values[0] = a;
    values[1] = b;
    values[2] = c;
    values[3] = d;
    for (; *text; text++) {
        if (*text == '#') clover_write_position(file, values[next++ & 3]);
        else fputc(*text, file);
    }
}

typedef struct clover_range { double from, to; } clover_range;
CLOVER_FUNCTION void clover_include(clover_range *range, int *empty, double value) {
    if (*empty || value < range->from) range->from = value;
    if (*empty || value > range->to) range->to = value;
    *empty = 0;
}
CLOVER_FUNCTION clover_range clover_finish_range(clover_range range, int empty) {
    if (empty) {
        range.from = 0;
        range.to = 1;
    } else if (range.from == range.to) {
        range.from -= 1;
        range.to += 1;
    }
    return range;
}
/* Finds round numbers in a range and returns how many, 60 at most. */
CLOVER_FUNCTION int clover_ticks(clover_range range, double count, double *values) {
    static const double steps[5] = {1, 2, 2.5, 5, 10};
    char digits[32];
    /* Halves, because the whole range can be more than a double holds */
    double raw = (range.to / 2 - range.from / 2) / count * 2, unit, step, first;
    int found = 0, i = 0;
    if (!clover_is_finite(raw) || raw <= 0) return 0;
    unit = clover_power_of_ten(clover_digits(raw, 17, digits));
    while (i < 4 && steps[i] * unit < raw) i++;
    step = steps[i] * unit;
    first = -clover_floor(-(range.from / step - 0.002));
    for (; found < 60; found++) {
        double value = (first + found) * step;
        if (value - range.to > step * 0.002) break;
        values[found] = value;
    }
    return found;
}

typedef struct clover_frame {
    double left, right, top, bottom, width, height;
    clover_range x, y;
    /* The first row of a heatmap is at the top, like a table. */
    int down;
} clover_frame;
CLOVER_FUNCTION double clover_x(const clover_frame *at, double value) {
    return at->left + (value / 2 - at->x.from / 2) / (at->x.to / 2 - at->x.from / 2) * (at->right - at->left);
}
CLOVER_FUNCTION double clover_y(const clover_frame *at, double value) {
    double share = (value / 2 - at->y.from / 2) / (at->y.to / 2 - at->y.from / 2);
    return at->top + (at->down ? share : 1 - share) * (at->bottom - at->top);
}

/* Text that is wider than its room is squeezed. */
CLOVER_FUNCTION void clover_write_label(FILE *file, const char *text, double x, double y,
                                        const char *anchor, const char *more, double room) {
    double width = 0;
    const char *c;
    for (c = text; *c; c++)
        if (((unsigned char)*c & 0xC0) != 0x80) width += 6.7;
    clover_write_shape(file, "<text x=\"#\" y=\"#\"", x, y, 0, 0);
    fprintf(file, " text-anchor=\"%s\" dominant-baseline=\"central\"%s", anchor, more);
    if (width > room)
        clover_write_shape(file, " textLength=\"#\" lengthAdjust=\"spacingAndGlyphs\"", room, 0,
                           0, 0);
    fputc('>', file);
    clover_write_text(file, text);
    fputs("</text>\n", file);
}
CLOVER_FUNCTION const char *clover_series_color(int index) {
    static const char *const colors[8] = {"#5bdeb0", "#ab94ff", "#f9af68", "#66bdfa",
                                          "#f57fa2", "#e6d764", "#6cdfeb", "#fd886d"};
    return colors[index & 7];
}

CLOVER_FUNCTION void clover_write_axes(FILE *file, const clover_chart *chart,
                                       const clover_frame *at) {
    double ticks[60];
    char text[64];
    int count, i, heat = chart->kind == CLOVER_HEATMAP;
    if (chart->kind == CLOVER_BARS) {
        double room = (at->right - at->left) / chart->label_count;
        /* Leave labels out rather than squeezing them until nobody can read them. */
        int step = -(int)clover_floor(-26 / room);
        double width = room * step - 6;
        for (i = 0; i < chart->label_count; i += step)
            clover_write_label(file, chart->labels[i], clover_x(at, i + 0.5), at->bottom + 19,
                               "middle", "", width < 12 ? 12 : width);
    } else {
        count = clover_ticks(at->x, 9, ticks);
        for (i = 0; i < count; i++) {
            double x = clover_x(at, heat ? ticks[i] + 0.5 : ticks[i]);
            if (heat && (clover_floor(ticks[i]) != ticks[i] || ticks[i] >= at->x.to)) continue;
            if (!heat)
                clover_write_shape(file, "<path class=\"grid\" d=\"M# #V#\"/>\n", x, at->top,
                                   at->bottom, 0);
            clover_format(ticks[i], 4, text);
            clover_write_label(file, text, x, at->bottom + 19, "middle", "", 52);
        }
    }
    count = clover_ticks(at->y, 6, ticks);
    for (i = 0; i < count; i++) {
        double y = clover_y(at, heat ? ticks[i] + 0.5 : ticks[i]);
        if ((heat || chart->kind == CLOVER_HISTOGRAM) && clover_floor(ticks[i]) != ticks[i])
            continue;
        if (heat && ticks[i] >= at->y.to) continue;
        if (!heat)
            clover_write_shape(file, ticks[i] == 0 ? "<path class=\"zero\" d=\"M# #H#\"/>\n"
                                                   : "<path class=\"grid\" d=\"M# #H#\"/>\n",
                               at->left, y, at->right, 0);
        clover_format(ticks[i], 4, text);
        clover_write_label(file, text, at->left - 11, y, "end", "", 40);
    }
}

CLOVER_FUNCTION void clover_write_lines(FILE *file, const clover_chart *chart,
                                        const clover_frame *at) {
    int s;
    for (s = 0; s < chart->series_count; s++) {
        const clover_series *series = &chart->series[s];
        const char *color = clover_series_color(s);
        size_t i;
        if (series->count == 1) {
            clover_write_shape(file, "<circle cx=\"#\" cy=\"#\" r=\"4\"",
                               clover_x(at, series->values[0]), clover_y(at, series->values[1]),
                               0, 0);
            fprintf(file, " fill=\"%s\"/>\n", color);
            continue;
        }
        fprintf(file, "<path fill=\"none\" stroke=\"%s\" stroke-width=\"2.35\" "
                      "stroke-linejoin=\"round\" stroke-linecap=\"round\" d=\"", color);
        for (i = 0; i < series->count; i++)
            clover_write_shape(file, i ? "L# #" : "M# #", clover_x(at, series->values[2 * i]),
                               clover_y(at, series->values[2 * i + 1]), 0, 0);
        fputs("\"/>\n", file);
    }
}

/* One bar of a group between two positions, with round corners at its end */
CLOVER_FUNCTION void clover_write_bar(FILE *file, const clover_chart *chart,
                                      const clover_frame *at, double from, double to, int s,
                                      double value, const char *label) {
    double room = (to - from) / chart->series_count;
    double gap = room > 6 ? 2 : room > 3 ? 1 : 0;
    double left = from + s * room + gap / 2, width = room - gap;
    double zero = clover_y(at, 0), end = clover_y(at, value);
    double height = end < zero ? zero - end : end - zero;
    double radius = width / 2 < 4 ? width / 2 : 4;
    char text[64];
    if (value == 0) return;
    if (width < 0.5) width = 0.5;
    if (radius > height) radius = height;
    clover_write_shape(file, "<path d=\"M# #V#", left, zero, end < zero ? end + radius : end - radius, 0);
    clover_write_shape(file, "Q# # # #", left, end, left + radius, end);
    clover_write_shape(file, "H#", left + width - radius, 0, 0, 0);
    clover_write_shape(file, "Q# # # #", left + width, end, left + width,
                       end < zero ? end + radius : end - radius);
    clover_write_shape(file, "V#Z\"", zero, 0, 0, 0);
    fprintf(file, " fill=\"%s\"><title>", clover_series_color(s));
    clover_write_text(file, label);
    fputs(", ", file);
    clover_write_text(file, chart->series[s].name);
    clover_format(value, 4, text);
    fprintf(file, ": %s</title></path>\n", text);
}
CLOVER_FUNCTION void clover_write_bars(FILE *file, const clover_chart *chart,
                                       const clover_frame *at) {
    int i, s;
    for (i = 0; i < chart->label_count; i++) {
        double from = clover_x(at, i), to = clover_x(at, i + 1), margin = (to - from) * 0.14;
        for (s = 0; s < chart->series_count; s++)
            if (chart->series[s].set[i])
                clover_write_bar(file, chart, at, from + margin, to - margin, s,
                                 chart->series[s].values[i], chart->labels[i]);
    }
}

/* The bins of a histogram. All series share them, so their counts can be
   compared. */
typedef struct clover_histogram {
    double from, width;
    int count;
    long counts[200][16];
} clover_histogram;
CLOVER_FUNCTION clover_histogram *clover_count_values(const clover_chart *chart) {
    clover_histogram *bins = (clover_histogram *)clover_allocate(sizeof *bins);
    clover_range range = {0, 0};
    double ticks[60], share, last;
    size_t longest = 0, i;
    int empty = 1, found = 0, s;
    for (s = 0; s < chart->series_count; s++) {
        const clover_series *series = &chart->series[s];
        if (series->count > longest) longest = series->count;
        for (i = 0; i < series->count; i++) clover_include(&range, &empty, series->values[i]);
    }
    range = clover_finish_range(range, empty);
    bins->count = chart->bins;
    if (!bins->count) {
        /* Round limits near the square root of the sample size, found by
           Newton's method. 20,000 values need fewer than 20 steps. */
        double root = (double)longest;
        for (s = 0; s < 20 && root > 0; s++) root = (root + (double)longest / root) / 2;
        found = clover_ticks(range, root < 5 ? 5 : root > 40 ? 40 : root, ticks);
        if (found < 2) bins->count = 10;
    }
    if (bins->count) {
        bins->from = range.from;
        bins->width = range.to / bins->count - range.from / bins->count;
    } else {
        bins->width = ticks[1] - ticks[0];
        bins->from = ticks[0];
        last = ticks[found - 1];
        bins->count = found - 1;
        if (bins->from > range.from) {
            bins->from -= bins->width;
            bins->count++;
        }
        if (last < range.to) bins->count++;
    }
    for (s = 0; s < chart->series_count; s++)
        for (i = 0; i < chart->series[s].count; i++) {
            int bin = 0;
            share = (chart->series[s].values[i] - bins->from) / bins->width;
            if (share >= bins->count) bin = bins->count - 1;
            else if (share > 0) bin = (int)share;
            bins->counts[bin][s]++;
        }
    return bins;
}
CLOVER_FUNCTION void clover_write_histogram(FILE *file, const clover_chart *chart,
                                            const clover_frame *at,
                                            const clover_histogram *bins) {
    int i, s;
    for (i = 0; i < bins->count; i++) {
        double from = bins->from + i * bins->width, to = from + bins->width;
        char label[160];
        clover_format(from, 4, label);
        strcat(label, " to ");
        clover_format(to, 4, label + strlen(label));
        for (s = 0; s < chart->series_count; s++)
            clover_write_bar(file, chart, at, clover_x(at, from), clover_x(at, to), s,
                             (double)bins->counts[i][s], label);
    }
}

/* Draws the cells as a small picture, one pixel each. Its opacity shows the
   value, so it suits light and dark pages. Values below zero have a second
   color. NaN and infinity stay empty. */
CLOVER_FUNCTION void clover_write_heatmap(FILE *file, const clover_chart *chart,
                                          const clover_frame *at) {
    static const unsigned char colors[2][3] = {{10, 184, 131}, {253, 136, 109}};
    const clover_series *cells = &chart->series[0];
    unsigned char *pixels = (unsigned char *)clover_allocate(cells->count * 4);
    clover_range range = {0, 0};
    clover_bytes png;
    int empty = 1, two, i;
    char text[64];
    size_t cell;
    for (cell = 0; cell < cells->count; cell++)
        if (clover_is_finite(cells->values[cell]))
            clover_include(&range, &empty, cells->values[cell]);
    range = clover_finish_range(range, empty);
    two = range.from < 0 && range.to > 0;
    if (two) {
        if (-range.from > range.to) range.to = -range.from;
        range.from = -range.to;
    }
    for (cell = 0; cell < cells->count; cell++) {
        double value = cells->values[cell], strength;
        const unsigned char *color = colors[two && value < 0];
        if (!clover_is_finite(value)) continue;
        if (two) strength = (value < 0 ? -value : value) / range.to;
        else strength = (value / 2 - range.from / 2) / (range.to / 2 - range.from / 2);
        memcpy(pixels + 4 * cell, color, 3);
        if (strength >= 0 && strength <= 1)
            pixels[4 * cell + 3] = (unsigned char)(20 + strength * 235);
    }
    png = clover_encode_png(pixels, chart->columns, chart->rows, 4);
    clover_write_shape(file, "<image x=\"#\" y=\"#\" width=\"#\" height=\"#\"", at->left, at->top,
                       at->right - at->left, at->bottom - at->top);
    fputs(" preserveAspectRatio=\"none\" style=\"image-rendering:pixelated\" "
          "href=\"data:image/png;base64,", file);
    clover_write_base64(file, &png);
    fputs("\"/>\n", file);
    free(png.data);
    free(pixels);
    /* The scale beside it, in steps from the lowest color to the highest */
    for (i = 0; i < 32; i++) {
        double share = (i + 0.5) / 32, step = (at->bottom - at->top) / 32;
        const unsigned char *color = colors[two && share < 0.5];
        if (two) share = share < 0.5 ? 1 - 2 * share : 2 * share - 1;
        clover_write_shape(file, "<path d=\"M# #h8v#h-8z\"", at->right + 12,
                           at->bottom - (i + 1) * step, step, 0);
        fprintf(file, " fill=\"#%02x%02x%02x\" fill-opacity=\"", color[0], color[1], color[2]);
        clover_write_position(file, (20 + share * 235) / 255);
        fputs("\"/>\n", file);
    }
    clover_format(range.to, 3, text);
    clover_write_label(file, text, at->right + 25, at->top + 5, "start", "", 38);
    clover_format(range.from, 3, text);
    clover_write_label(file, text, at->right + 25, at->bottom - 5, "start", "", 38);
}

CLOVER_FUNCTION void clover_write_chart(FILE *file, const clover_item *item) {
    static const char *const kinds[5] = {"Chart", "Line plot", "Bar chart", "Histogram",
                                         "Heatmap"};
    const clover_chart *chart = (const clover_chart *)item->data;
    clover_histogram *bins = NULL;
    clover_frame at;
    clover_range x = {0, 0}, y = {0, 0};
    int empty_x = 1, empty_y = 1, heat = chart->kind == CLOVER_HEATMAP, s, i;
    double middle, room;
    size_t p;
    at.width = 800;
    at.height = heat || chart->kind == CLOVER_BARS ? 300 : 280;
    at.left = 54 + (*chart->y ? 20 : 0);
    at.right = at.width - (heat ? 66 : 22);
    at.top = 14 + (*chart->title ? 22 : 0);
    at.bottom = at.height - 29 - (*chart->x ? 18 : 0);
    at.down = heat;
    if (chart->kind == CLOVER_LINES) {
        for (s = 0; s < chart->series_count; s++)
            for (p = 0; p < chart->series[s].count; p++) {
                clover_include(&x, &empty_x, chart->series[s].values[2 * p]);
                clover_include(&y, &empty_y, chart->series[s].values[2 * p + 1]);
            }
        x = clover_finish_range(x, empty_x);
        y = clover_finish_range(y, empty_y);
    } else if (heat) {
        x.to = chart->columns;
        y.to = chart->rows;
    } else if (chart->kind == CLOVER_BARS) {
        x.to = chart->label_count;
        /* Bars compare lengths, so they always start at zero. */
        for (s = 0; s < chart->series_count; s++)
            for (i = 0; i < chart->label_count; i++) {
                double value = chart->series[s].values[i];
                if (value < y.from) y.from = value;
                if (value > y.to) y.to = value;
            }
        if (y.from == y.to) y.to = 1;
        /* Keeps the longest bar away from the edge of the chart */
        y.from *= 1.06;
        y.to *= 1.06;
    } else {
        bins = clover_count_values(chart);
        x.from = bins->from;
        x.to = bins->from + bins->count * bins->width;
        y.to = 1;
        for (i = 0; i < bins->count; i++)
            for (s = 0; s < chart->series_count; s++)
                if ((double)bins->counts[i][s] > y.to) y.to = (double)bins->counts[i][s];
        y.to *= 1.06;
    }
    at.x = x;
    at.y = y;

    fputs("<figure>\n<div class=\"legend\">", file);
    for (s = 0; s < chart->series_count; s++) {
        fputs("<span>", file);
        if (!heat) fprintf(file, "<i style=\"background:%s\"></i>", clover_series_color(s));
        clover_write_text(file, chart->series[s].name);
        fputs("</span>", file);
    }
    clover_write_shape(file, "</div>\n<svg viewBox=\"0 0 # #\" role=\"img\" aria-label=\"",
                       at.width, at.height, 0, 0);
    if (*chart->title) {
        clover_write_text(file, chart->title);
        fputs(". ", file);
    }
    fprintf(file, "%s\">\n", kinds[chart->kind]);
    middle = (at.left + at.right) / 2;
    room = at.right - at.left;
    if (*chart->title)
        clover_write_label(file, chart->title, middle, 14, "middle", " class=\"title\"", room);
    if (*chart->x) clover_write_label(file, chart->x, middle, at.height - 9, "middle", "", room);
    if (*chart->y) {
        clover_write_shape(file, "<g transform=\"translate(# #) rotate(-90)\">", 10,
                           (at.top + at.bottom) / 2, 0, 0);
        clover_write_label(file, chart->y, 0, 0, "middle", "", at.bottom - at.top);
        fputs("</g>\n", file);
    }
    clover_write_axes(file, chart, &at);
    if (chart->kind == CLOVER_LINES) clover_write_lines(file, chart, &at);
    if (chart->kind == CLOVER_BARS) clover_write_bars(file, chart, &at);
    if (bins) clover_write_histogram(file, chart, &at, bins);
    if (heat) clover_write_heatmap(file, chart, &at);
    fputs("</svg>\n</figure>\n", file);
    free(bins);
}

CLOVER_FUNCTION clover_plot_state *clover_get_plot(void) {
    clover_output *output = clover_get_output();
    if (!output->plot) output->plot = clover_allocate(sizeof(clover_plot_state));
    return (clover_plot_state *)output->plot;
}
CLOVER_FUNCTION clover_chart *clover_new_chart(const char *title, const char *x, const char *y) {
    clover_chart *chart = (clover_chart *)clover_allocate(sizeof *chart);
    chart->title = clover_copy_text(title, 512);
    chart->x = clover_copy_text(x, 512);
    chart->y = clover_copy_text(y, 512);
    return chart;
}
/* The chart for new data. A chart gets its kind from its first data. */
CLOVER_FUNCTION clover_chart *clover_chart_for(int kind) {
    clover_plot_state *plots = clover_get_plot();
    if (!plots->started && plots->current && plots->current->kind == kind &&
        kind != CLOVER_HEATMAP) return plots->current;
    if (plots->charts >= 16) clover_fail("A program can show up to 16 charts.");
    plots->charts++;
    plots->current = plots->started ? plots->started : clover_new_chart(NULL, NULL, NULL);
    plots->started = NULL;
    plots->current->kind = kind;
    clover_add_item(clover_write_chart, plots->current);
    return plots->current;
}
CLOVER_FUNCTION clover_series *clover_find_series(clover_chart *chart, const char *name,
                                                  const char *otherwise) {
    char *copy = clover_copy_text(name && *name ? name : otherwise, 128);
    clover_series *series;
    int i;
    for (i = 0; i < chart->series_count; i++)
        if (!strcmp(chart->series[i].name, copy)) {
            free(copy);
            return &chart->series[i];
        }
    if (chart->series_count >= 16) clover_fail("A plot can contain up to 16 series.");
    series = &chart->series[chart->series_count++];
    series->name = copy;
    return series;
}
CLOVER_FUNCTION void clover_count_point(void) {
    if (++clover_get_plot()->points > 20000)
        clover_fail("Plot limit reached (20,000 points per run).");
}

CLOVER_FUNCTION void plot_chart(const char *title, const char *x_axis, const char *y_axis) {
    clover_plot_state *plots = clover_get_plot();
    clover_chart *unused = plots->started;
    if (unused) {
        free(unused->title);
        free(unused->x);
        free(unused->y);
        free(unused);
    }
    plots->started = clover_new_chart(title, x_axis, y_axis);
    plots->current = NULL;
    plots->bins = 0;
}
CLOVER_FUNCTION void plot(const char *series, double x, double y) {
    clover_plot_state *plots = clover_get_plot();
    clover_chart *chart;
    clover_series *line;
    if (!clover_is_finite(x) || !clover_is_finite(y)) return;
    clover_count_point();
    if (plots->started || (plots->current && plots->current->kind == CLOVER_LINES)) {
        chart = clover_chart_for(CLOVER_LINES);
    } else {
        if (!plots->loose) {
            /* These points come before every chart. */
            clover_output *output = clover_get_output();
            clover_item *item;
            plots->loose = clover_new_chart(NULL, NULL, NULL);
            plots->loose->kind = CLOVER_LINES;
            item = clover_new_item(clover_write_chart, plots->loose);
            item->next = output->first;
            output->first = item;
            if (!output->last) output->last = item;
        }
        chart = plots->loose;
    }
    line = clover_find_series(chart, series, "Series");
    line->values = (double *)clover_grow(line->values, line->count, 2 * sizeof(double));
    line->values[2 * line->count] = x;
    line->values[2 * line->count + 1] = y;
    line->count++;
}
CLOVER_FUNCTION void plot_bar(const char *series, const char *label, double value) {
    clover_chart *chart;
    clover_series *bars;
    char *name;
    int i;
    if (!clover_is_finite(value)) return;
    clover_count_point();
    chart = clover_chart_for(CLOVER_BARS);
    bars = clover_find_series(chart, series, "Series");
    if (!bars->values) {
        bars->values = (double *)clover_allocate(200 * sizeof(double));
        bars->set = (unsigned char *)clover_allocate(200);
    }
    name = clover_copy_text(label, 128);
    for (i = 0; i < chart->label_count && strcmp(chart->labels[i], name); i++) {}
    if (i < chart->label_count) {
        free(name);
    } else {
        if (i >= 200) clover_fail("A bar chart can contain up to 200 labels.");
        chart->labels[chart->label_count++] = name;
    }
    bars->values[i] = value;
    bars->set[i] = 1;
}
CLOVER_FUNCTION void plot_histogram(const char *series, double value) {
    clover_chart *chart;
    clover_series *sample;
    if (!clover_is_finite(value)) return;
    clover_count_point();
    chart = clover_chart_for(CLOVER_HISTOGRAM);
    if (!chart->series_count) chart->bins = clover_get_plot()->bins;
    sample = clover_find_series(chart, series, "Series");
    sample->values = (double *)clover_grow(sample->values, sample->count, sizeof(double));
    sample->values[sample->count++] = value;
}
CLOVER_FUNCTION void plot_bins(int count) {
    clover_plot_state *plots = clover_get_plot();
    if (count < 0 || count > 200)
        clover_fail("Choose 1 to 200 histogram bins, or 0 for automatic.");
    plots->bins = count;
    if (plots->current && plots->current->kind == CLOVER_HISTOGRAM) plots->current->bins = count;
}
CLOVER_FUNCTION void plot_heatmap(const char *name, const double *values, int rows,
                                  int columns) {
    clover_plot_state *plots = clover_get_plot();
    clover_chart *chart;
    clover_series *cells;
    if (rows < 1 || columns < 1 || rows > 65536 / columns)
        clover_fail("plot_heatmap needs at least one row and column, and up to 65,536 values.");
    if (!values) clover_fail("plot_heatmap needs a pointer to its double values.");
    plots->cells += (long)rows * columns;
    if (plots->cells > 65536) clover_fail("Heatmap limit reached (65,536 values per run).");
    chart = clover_chart_for(CLOVER_HEATMAP);
    chart->rows = rows;
    chart->columns = columns;
    cells = clover_find_series(chart, name, "Heatmap");
    cells->count = (size_t)rows * (size_t)columns;
    cells->values = (double *)clover_allocate(cells->count * sizeof(double));
    memcpy(cells->values, values, cells->count * sizeof(double));
}

#ifdef __cplusplus
}
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#endif
#endif
