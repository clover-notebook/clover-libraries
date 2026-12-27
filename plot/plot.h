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

   With #define CLOVER_OPEN_PAGE before the include, the page then opens in the
   browser. Only this uses a function that starts another program.

   Everything is in the header, so there is nothing to compile or to link. It is
   written in C89 without any other system function, and is valid C++ as well. */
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
    /* Set if any file of the program defines CLOVER_OPEN_PAGE */
    void (*open)(const char *path);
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

/* Writes a list of lines that ends with NULL. */
CLOVER_FUNCTION void clover_write_lines(FILE *file, const char *const *lines) {
    for (; *lines; lines++) {
        fputs(*lines, file);
        fputc('\n', file);
    }
}
/* ---- shared/page.css and page.js: change them there, not here ---- */
CLOVER_FUNCTION void clover_write_page_style(FILE *file) {
    static const char *const lines[] = {
        ":root { color-scheme: light dark; --bg: #fcfdfe; --cell: #ffffff; --pop: #ffffff;",
        "--edge: #dfe5ec; --line: #d0d8e2; --fg: #0e111a; --soft: #343f50; --muted: #566275;",
        "--pick: #0e254a14; --hover: #0e254a0b; --accent: #00835d;",
        "--shadow: 0 10px 38px #0e111a21, 0 2px 6px #0001; } @media (prefers-color-scheme: dark) {",
        ":root { --bg: #222222; --cell: #282828; --pop: #323232; --edge: #373737; --line: #454545;",
        "--fg: #ebebeb; --soft: #cfcfcf; --muted: #a8a8a8; --pick: #ffffff17; --hover: #ffffff0d;",
        "--accent: #2fdcaa; --shadow: 0 12px 42px #0005, 0 2px 6px #0002; } } * {",
        "box-sizing: border-box; } body { max-width: 900px; margin: 0 auto; padding: 20px 16px;",
        "background: var(--bg); color: var(--fg); font: 13px/1.5 Inter, system-ui, sans-serif; }",
        "h1 { margin: 0 0 12px 4px; color: var(--accent); font-size: 13px; font-weight: 600; }",
        "figure { position: relative; min-width: 0; margin: 0 0 14px; padding: 10px 16px 16px;",
        "border: 1px solid var(--edge); border-radius: 8px; background: var(--cell); } figcaption {",
        "display: flex; align-items: center; gap: 10px; min-height: 28px; margin-bottom: 4px;",
        "color: var(--soft); font-size: 12px; font-weight: 500; } figcaption span {",
        "overflow-wrap: anywhere; } figcaption small { color: var(--muted); font-size: 12px;",
        "font-weight: 400; white-space: nowrap; } figcaption .icon { margin-left: auto; } button {",
        "display: inline-flex; flex: none; align-items: center; justify-content: center; gap: 8px;",
        "padding: 6px 9px; border: 0; border-radius: 5px; background: none; color: var(--soft);",
        "font: 500 12px/1.3 Inter, system-ui, sans-serif; cursor: pointer; } button:hover,",
        "button:focus-visible { background: var(--hover); color: var(--fg); }",
        "button:focus-visible { outline: 2px solid var(--accent); } .icon { width: 28px;",
        "height: 28px; padding: 0; color: var(--muted); } .icon svg { width: 15px; height: 15px;",
        "fill: none; stroke: currentColor; stroke-width: 1.8; stroke-linecap: round;",
        "stroke-linejoin: round; } img { display: block; max-width: 100%; height: auto;",
        "border-radius: 6px; } img.small { width: 192px; image-rendering: pixelated; } audio {",
        "display: block; width: 100%; max-width: 460px; height: 40px; } @media print {",
        "button.icon { display: none; } figure { break-inside: avoid; } }",
        NULL};
    clover_write_lines(file, lines);
}
CLOVER_FUNCTION void clover_write_page_script(FILE *file) {
    static const char *const lines[] = {
        "const cloverPage = { icons: { save: \"M12 3v12M7 10l5 5 5-5M4 15v5h16v-5\",",
        "expand: \"M15 4h5v5M9 20H4v-5M20 4l-6 6M4 20l6-6\",",
        "reset: \"M4 4v5h5M4 9a8.5 8.5 0 1 1-.4 5\", close: \"M6 6l12 12M18 6L6 18\", },",
        "button(icon, label, press) { const button = document.createElement(\"button\");",
        "button.className = \"icon\"; button.title = label;",
        "button.setAttribute(\"aria-label\", label); button.innerHTML =",
        "'<svg viewBox=\"0 0 24 24\"><path d=\"' + this.icons[icon] + '\"/></svg>';",
        "button.onclick = press; return button; }, save(blob, name) {",
        "const link = document.createElement(\"a\"); link.download = name;",
        "link.href = URL.createObjectURL(blob); link.click();",
        "setTimeout(() => URL.revokeObjectURL(link.href), 60000); },",
        "media(script, name, extension) { const figure = script.parentElement;",
        "const caption = figure.querySelector(\"figcaption\");",
        "const title = caption.querySelector(\"span\").textContent;",
        "const file = title.replace(/[^\\p{L}\\p{N} _-]+/gu, \" \").trim() || name;",
        "const save = async () => { const source = figure.querySelector(\"img, audio\").src;",
        "this.save(await (await fetch(source)).blob(), file + extension); };",
        "caption.append(this.button(\"save\", \"Download \" + title, save)); script.remove(); }, };",
        NULL};
    clover_write_lines(file, lines);
}
/* ---- end of shared/page.css and page.js ---- */

CLOVER_FUNCTION void clover_write_page(FILE *file, const clover_output *output) {
    const clover_item *item;
    fputs("<!DOCTYPE html>\n<html lang=\"en\">\n<meta charset=\"utf-8\">\n"
          "<meta name=\"viewport\" content=\"width=device-width\">\n"
          "<title>Output - Clover Notebook</title>\n<style>\n", file);
    clover_write_page_style(file);
    fputs("</style>\n<script>\n", file);
    clover_write_page_script(file);
    fputs("</script>\n<h1>Clover Notebook</h1>\n", file);
    for (item = output->first; item; item = item->next) item->write(file, item);
    fputs("</html>\n", file);
}
#ifdef CLOVER_OPEN_PAGE
CLOVER_FUNCTION void clover_open_page(const char *path) {
    clover_bytes command = {NULL, 0, 0};
#if defined(_WIN32)
    /* A path can't have quotes there, and % would name a variable. */
    if (strchr(path, '"') || strchr(path, '%')) return;
    clover_put_text(&command, "start \"\" \"");
    clover_put_text(&command, path);
    clover_put_text(&command, "\"");
#else
#if defined(__APPLE__)
    clover_put_text(&command, "open '");
#else
    /* Without a screen, xdg-open could start a browser in the terminal. */
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) return;
    clover_put_text(&command, "xdg-open '");
#endif
    /* Not an option, and nothing in it means something to the shell */
    if (*path == '-') clover_put_text(&command, "./");
    for (; *path; path++) {
        if (*path == '\'') clover_put_text(&command, "'\\''");
        else clover_put(&command, (unsigned char)*path);
    }
    clover_put_text(&command, "' </dev/null >/dev/null 2>&1 &");
#endif
    clover_put(&command, 0);
    if (system((const char *)command.data))
        fputs("Clover Notebook: the browser did not open by itself.\n", stderr);
    free(command.data);
}
#endif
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
    if (saved) {
        fprintf(stderr, "Clover Notebook: the charts, pictures and sounds are in %s. "
                        "Open it in a browser.\n", path);
        if (output->open) output->open(path);
    } else {
        fprintf(stderr, "Clover Notebook: could not save %s. Set the environment variable "
                        "CLOVER_OUTPUT to a path that can be written.\n", path);
    }
}

CLOVER_FUNCTION clover_output *clover_get_output(void) {
    if (!clover_shared_output) {
        clover_shared_output = (clover_output *)clover_allocate(sizeof(clover_output));
        if (atexit(clover_save_output))
            clover_fail("The output can't be saved when the program ends.");
    }
#ifdef CLOVER_OPEN_PAGE
    clover_shared_output->open = clover_open_page;
#endif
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
    /* Whether the page has the script that draws charts */
    int drawn;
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
/* Writes a number as JavaScript does, without the zeros at its end. */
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
CLOVER_FUNCTION clover_plot_state *clover_get_plot(void) {
    clover_output *output = clover_get_output();
    if (!output->plot) output->plot = clover_allocate(sizeof(clover_plot_state));
    return (clover_plot_state *)output->plot;
}

/* ---- plot/page.css, chart.js and page.js: change them there, not here ---- */
CLOVER_FUNCTION void clover_write_plot_style(FILE *file) {
    static const char *const lines[] = {
        ".plot { padding: 6px 14px 14px; } .plot-header { display: flex; align-items: center;",
        "gap: 3px; min-height: 35px; margin: 2px 0 1px 3px; } .legend { display: flex; flex: 1;",
        "flex-wrap: wrap; gap: 4px; min-width: 0; } .legend button { justify-content: flex-start;",
        "max-width: 100%; overflow: hidden; } .legend span { color: var(--soft); font-size: 12px;",
        "font-weight: 500; overflow-wrap: anywhere; } .legend .off { text-decoration: line-through;",
        "opacity: 0.5; } .legend i { flex: none; width: 9px; height: 9px; border-radius: 50%; }",
        ".plot canvas { display: block; width: 100%; height: clamp(172px, 24vh, 285px);",
        "cursor: crosshair; } .probe { position: absolute; top: 52px; max-width: 75%;",
        "padding: 9px 13px; border: 1px solid var(--line); border-radius: 6px;",
        "background: var(--pop); box-shadow: var(--shadow); font: 12px/1.65 \"JetBrains Mono\",",
        "ui-monospace, Consolas, Menlo, monospace; overflow-wrap: anywhere; pointer-events: none; }",
        ".probe div { white-space: pre-wrap; } dialog { width: min(1100px, 94vw); max-width: none;",
        "padding: 0; border: 1px solid var(--line); border-radius: 8px; background: var(--cell);",
        "color: var(--fg); box-shadow: var(--shadow); } dialog::backdrop { background: #0008; }",
        "dialog header { display: flex; align-items: center; justify-content: space-between;",
        "padding: 10px 14px 0 18px; } dialog h2 { margin: 0; font-size: 14px; font-weight: 600;",
        "overflow-wrap: anywhere; } dialog .plot { position: relative; } dialog .plot canvas {",
        "height: 55vh; } @media print { .probe { display: none; } }",
        NULL};
    clover_write_lines(file, lines);
}
CLOVER_FUNCTION void clover_write_plot_script(FILE *file) {
    static const char *const lines[] = {
        "const cloverChart = (() => { const seriesColors = [ \"#5bdeb0\", \"#ab94ff\", \"#f9af68\",",
        "\"#66bdfa\", \"#f57fa2\", \"#e6d764\", \"#6cdfeb\", \"#fd886d\", ];",
        "const seriesColor = (index) => seriesColors[index % seriesColors.length];",
        "function rangeOf(values) { let from = Infinity, to = -Infinity;",
        "for (const value of values) { if (value < from) from = value; if (value > to) to = value;",
        "} if (from > to) return [0, 1]; return from === to ? [from - 1, to + 1] : [from, to]; }",
        "function ticks([from, to], count) { const raw = ((to / 2 - from / 2) / count) * 2,",
        "unit = 10 ** Math.floor(Math.log10(raw));",
        "const step = ([1, 2, 2.5, 5, 10].find((n) => n * unit >= raw) || 10) * unit;",
        "const values = []; for (let i = 0; i < 60; i++) {",
        "const n = (Math.ceil(from / step - 0.002) + i) * step;",
        "if (!(n - to <= step * 0.002)) break; values.push(n); } return values; }",
        "function pretty(n) { const short = Number(n.toPrecision(4));",
        "return Math.abs(short) < 1e7 ? String(short) : short.toExponential(); }",
        "function histogram(series, count) { const values = series.flatMap((s) => s.values);",
        "if (!values.length) return []; const range = rangeOf(values); let edges; if (!count) {",
        "const longest = Math.max(...series.map((s) => s.values.length));",
        "edges = ticks(range, Math.min(40, Math.max(5, Math.sqrt(longest))));",
        "if (edges.length < 2 || edges[0] === edges[1]) count = 10; } if (count) {",
        "edges = Array.from( { length: count + 1 },",
        "(_, i) => range[0] * (1 - i / count) + range[1] * (i / count), ); } else {",
        "const step = edges[1] - edges[0]; const largest = Number.MAX_VALUE;",
        "if (edges[0] > range[0]) edges.unshift(Math.max(-largest, edges[0] - step));",
        "if (edges[edges.length - 1] < range[1])",
        "edges.push(Math.min(largest, edges[edges.length - 1] + step)); }",
        "const bins = edges.slice(0, -1).map((from, i) => ({ from, to: edges[i + 1],",
        "counts: series.map(() => 0), })); const last = edges[edges.length - 1];",
        "const half = last / 2 - edges[0] / 2; series.forEach((s, index) => {",
        "for (const value of s.values) { const share = (value / 2 - edges[0] / 2) / half;",
        "const bin = Math.floor(share * bins.length);",
        "bins[Math.max(0, Math.min(bin, bins.length - 1))].counts[index]++; } }); return bins; }",
        "const headroom = 1.06; function measure(chart, hidden) { if (chart.kind === \"heatmap\") {",
        "const rows = chart.values.length / chart.columns;",
        "return { chart, active: [], x: [0, chart.columns], y: [0, rows], bins: [] }; }",
        "const active = chart.series.flatMap((s, i) => hidden.includes(s.name) ? [] : [i], );",
        "if (chart.kind === \"lines\") {",
        "const points = active.flatMap((i) => chart.series[i].points); return { chart,",
        "active: active.filter((i) => chart.series[i].points.length),",
        "x: rangeOf(points.map((p) => p[0])), y: rangeOf(points.map((p) => p[1])), bins: [], }; }",
        "if (chart.kind === \"bars\") {",
        "const values = active.flatMap((i) => chart.series[i].values);",
        "const heights = values.filter((n) => n !== null); const y = rangeOf([0, ...heights]);",
        "if (heights.every((n) => n === 0)) y[0] = 0; return { chart, active,",
        "x: [0, chart.labels.length], y: [y[0] * headroom, y[1] * headroom], bins: [], }; }",
        "const bins = histogram( active.map((i) => chart.series[i]), chart.bins, ); return { chart,",
        "active, x: bins.length ? [bins[0].from, bins[bins.length - 1].to] : [0, 1],",
        "y: [0, Math.max(1, ...bins.flatMap((bin) => bin.counts)) * headroom], bins, }; }",
        "function frame({ chart, x, y }, { width, height }) { const left = 44 + (chart.y ? 20 : 0),",
        "right = width - (chart.kind === \"heatmap\" ? 66 : 22), top = 14 + (chart.title ? 22 : 0),",
        "bottom = height - 29 - (chart.x ? 18 : 0);",
        "const down = chart.kind === \"heatmap\" ? y : [y[1], y[0]];",
        "const share = (n, [from, to]) => (n / 2 - from / 2) / (to / 2 - from / 2);",
        "const value = (part, [from, to]) => from * (1 - part) + to * part; return { left, right,",
        "top, bottom, toX: (n) => left + share(n, x) * (right - left),",
        "toY: (n) => top + share(n, down) * (bottom - top),",
        "fromX: (n) => value((n - left) / (right - left), x),",
        "fromY: (n) => value((n - top) / (bottom - top), down), }; }",
        "function mix(from, to, amount) {",
        "const part = (color, i) => parseInt(color.slice(i, i + 2), 16);",
        "const parts = [1, 3, 5].map((i) => {",
        "const n = part(from, i) + (part(to, i) - part(from, i)) * amount;",
        "return Math.round(n).toString(16).padStart(2, \"0\"); }); return \"#\" + parts.join(\"\");",
        "} function heatScale(values, colors) {",
        "const [low, high] = rangeOf(values.filter((n) => n !== null));",
        "const strong = colors.accent; if (low < 0 && high > 0) {",
        "const limit = Math.max(-low, high); return { range: [-limit, limit], color: (n) =>",
        "mix(colors.edge, n < 0 ? \"#fd886d\" : strong, Math.abs(n) / limit), }; } return {",
        "range: [low, high], color: (n) =>",
        "mix(colors.edge, strong, (n / 2 - low / 2) / (high / 2 - low / 2)), }; } const english = {",
        "cell: (row, column) => \"row \" + row + \", column \" + column,",
        "between: (from, to) => from + \" to \" + to, nothing: \"no value\", };",
        "function readAt(view, size, pointer, words = english) {",
        "const { chart, active, bins } = view; const at = frame(view, size);",
        "const shown = (value) => (value === null ? words.nothing : pretty(value)); if (",
        "pointer.x < at.left || pointer.x > at.right || pointer.y < 0 || pointer.y > size.height )",
        "return; const x = at.fromX(pointer.x); if (chart.kind === \"heatmap\") {",
        "const rows = chart.values.length / chart.columns;",
        "const column = Math.min(chart.columns - 1, Math.floor(x)),",
        "row = Math.max(0, Math.min(rows - 1, Math.floor(at.fromY(pointer.y))));",
        "const slot = row * chart.columns + column; return { title: words.cell(row, column),",
        "rows: [{ name: chart.name, value: shown(chart.values[slot]) }], marks: [], slot, }; }",
        "if (!active.length) return; if (chart.kind === \"lines\") {",
        "const marks = active.map((series) => {",
        "const [nearestX, y] = chart.series[series].points.reduce((a, b) =>",
        "Math.abs(a[0] - x) < Math.abs(b[0] - x) ? a : b, ); return { series, x: nearestX, y }; });",
        "return { title: \"x = \" + pretty(marks[0].x), rows: marks.map(({ series, y }) => ({",
        "name: chart.series[series].name, value: pretty(y), })), marks, }; }",
        "if (chart.kind === \"bars\") {",
        "const slot = Math.min(chart.labels.length - 1, Math.floor(x)); return {",
        "title: chart.labels[slot], rows: active.map((series) => {",
        "const { name, values } = chart.series[series];",
        "return { name, value: shown(values[slot]) }; }), marks: [], slot, }; }",
        "if (!bins.length) return; const width = bins[0].to - bins[0].from; const slot = Math.max(",
        "0, Math.min(bins.length - 1, Math.floor((x - bins[0].from) / width)), ); return {",
        "title: words.between(pretty(bins[slot].from), pretty(bins[slot].to)),",
        "rows: active.map((series, i) => ({ name: chart.series[series].name,",
        "value: String(bins[slot].counts[i]), })), marks: [], slot, }; }",
        "function axes(c, view, size, at, colors) { const { chart } = view;",
        "const { width, height } = size; c.textAlign = \"center\";",
        "const xLabel = (text, x, room) => { c.fillStyle = colors.muted;",
        "c.fillText(text, x, at.bottom + 19, room); }; if (chart.kind === \"bars\") {",
        "const room = (at.right - at.left) / chart.labels.length;",
        "const step = Math.ceil(26 / room); chart.labels.forEach((label, i) => {",
        "if (i % step === 0) xLabel(label, at.toX(i + 0.5), Math.max(12, room * step - 6)); });",
        "} else { const count = Math.max(2, Math.min(10, Math.floor(width / 82)));",
        "const whole = chart.kind === \"heatmap\"; for (const n of ticks(view.x, count)) {",
        "if (whole && (!Number.isInteger(n) || n >= view.x[1])) continue;",
        "const x = Math.round(at.toX(whole ? n + 0.5 : n)) + 0.5; if (!whole) {",
        "c.strokeStyle = colors.edge; c.beginPath(); c.moveTo(x, at.top); c.lineTo(x, at.bottom);",
        "c.stroke(); } xLabel(pretty(n), x, 52); } } c.textAlign = \"right\";",
        "for (const n of ticks(view.y, Math.max(4, Math.floor(height / 42)))) {",
        "const heat = chart.kind === \"heatmap\";",
        "if ((heat || chart.kind === \"histogram\") && !Number.isInteger(n)) continue;",
        "if (heat && n >= view.y[1]) continue;",
        "const y = Math.round(at.toY(heat ? n + 0.5 : n)) + 0.5; if (!heat) { c.strokeStyle =",
        "n === 0 ? mix(colors.line, colors.muted, 0.3) : colors.edge; c.beginPath();",
        "c.moveTo(at.left, y); c.lineTo(at.right, y); c.stroke(); } c.fillStyle = colors.muted;",
        "c.fillText(pretty(n), at.left - 11, y, 32); } }",
        "function titles(c, { chart }, { height }, at, colors) {",
        "const middle = (at.left + at.right) / 2, room = at.right - at.left;",
        "c.textAlign = \"center\"; if (chart.title) { c.save();",
        "c.font = \"600 13px Inter, system-ui, sans-serif\"; c.fillStyle = colors.fg;",
        "c.fillText(chart.title, middle, 14, room); c.restore(); } c.fillStyle = colors.soft;",
        "if (chart.x) c.fillText(chart.x, middle, height - 9, room); if (chart.y) { c.save();",
        "c.translate(10, (at.top + at.bottom) / 2); c.rotate(-Math.PI / 2);",
        "c.fillText(chart.y, 0, 0, at.bottom - at.top); c.restore(); } }",
        "function columns(c, at, active, from, to, heights) {",
        "const width = (to - from) / active.length, gap = width > 6 ? 2 : width > 3 ? 1 : 0,",
        "zero = at.toY(0); heights.forEach((height, i) => { if (!height) return;",
        "const x = from + i * width + gap / 2, end = at.toY(height),",
        "radius = Math.min(4, (width - gap) / 2, Math.abs(end - zero));",
        "c.fillStyle = seriesColor(active[i]); c.beginPath(); c.roundRect( x, Math.min(end, zero),",
        "Math.max(0.5, width - gap), Math.abs(end - zero),",
        "height > 0 ? [radius, radius, 0, 0] : [0, 0, radius, radius], ); c.fill(); }); }",
        "function heatmap(c, chart, at, slot, colors) {",
        "const { range, color } = heatScale(chart.values, colors);",
        "const width = (at.right - at.left) / chart.columns,",
        "height = ((at.bottom - at.top) * chart.columns) / chart.values.length;",
        "const gap = Math.min(width, height) > 12 ? 1 : 0; const place = (i) => [",
        "at.left + (i % chart.columns) * width, at.top + Math.floor(i / chart.columns) * height, ];",
        "chart.values.forEach((value, i) => { if (value === null) return; const [x, y] = place(i);",
        "c.fillStyle = color(value); c.fillRect( x, y, width - gap + (gap ? 0 : 0.6),",
        "height - gap + (gap ? 0 : 0.6), ); }); if (slot !== undefined) {",
        "c.strokeStyle = colors.fg; c.lineWidth = 1.5;",
        "c.strokeRect(...place(slot), width - gap, height - gap); }",
        "const scale = c.createLinearGradient(0, at.bottom, 0, at.top);",
        "for (let i = 0; i <= 8; i++) scale.addColorStop( i / 8,",
        "color(range[0] * (1 - i / 8) + range[1] * (i / 8)), ); c.fillStyle = scale;",
        "c.fillRect(at.right + 12, at.top, 8, at.bottom - at.top); c.fillStyle = colors.muted;",
        "c.textAlign = \"left\"; const short = (n) => String(Number(n.toPrecision(3)));",
        "c.fillText(short(range[1]), at.right + 25, at.top + 5, 38);",
        "c.fillText(short(range[0]), at.right + 25, at.bottom - 5, 38); }",
        "function paint(c, view, size, colors, pointer) { const { chart, active, bins } = view;",
        "const at = frame(view, size); const reading = pointer && readAt(view, size, pointer);",
        "c.font = '11px \"JetBrains Mono\", ui-monospace, Consolas, Menlo, monospace';",
        "c.textBaseline = \"middle\"; titles(c, view, size, at, colors);",
        "if (!active.length && chart.kind !== \"heatmap\") return; axes(c, view, size, at, colors);",
        "const slot = reading ? reading.slot : undefined;",
        "if (chart.kind === \"heatmap\") return heatmap(c, chart, at, slot, colors);",
        "if (chart.kind === \"bars\" || chart.kind === \"histogram\") {",
        "const slots = chart.kind === \"bars\" ? chart.labels.length : bins.length;",
        "for (let i = 0; i < slots; i++) { const bin = bins[i];",
        "const from = at.toX(bin ? bin.from : i), to = at.toX(bin ? bin.to : i + 1);",
        "if (i === slot) { c.fillStyle = colors.pick;",
        "c.fillRect(from, at.top, to - from, at.bottom - at.top); }",
        "const margin = bin ? 0 : (to - from) * 0.14; columns( c, at, active, from + margin,",
        "to - margin, bin ? bin.counts : active.map((s) => chart.series[s].values[i]), ); } return;",
        "} if (reading) { c.strokeStyle = colors.muted; c.setLineDash([3, 3]); c.beginPath();",
        "c.moveTo(pointer.x, at.top); c.lineTo(pointer.x, at.bottom); c.stroke();",
        "c.setLineDash([]); } for (const index of active) { const { points } = chart.series[index];",
        "const color = seriesColor(index); c.beginPath(); c.lineWidth = 2.35;",
        "c.lineJoin = \"round\"; c.lineCap = \"round\";",
        "for (const [x, y] of points) c.lineTo(at.toX(x), at.toY(y)); c.strokeStyle = color;",
        "c.stroke(); const mark = reading ? reading.marks.find((m) => m.series === index)",
        ": points.length === 1 && { x: points[0][0], y: points[0][1] }; if (mark) { c.beginPath();",
        "c.arc(at.toX(mark.x), at.toY(mark.y), 4, 0, Math.PI * 2); c.fillStyle = color; c.fill();",
        "c.strokeStyle = colors.cell; c.stroke(); } } }",
        "function element(type, className, ...children) {",
        "const node = document.createElement(type); if (className) node.className = className;",
        "node.append(...children); return node; } function describe(chart) { const kinds = {",
        "lines: \"Line plot\", bars: \"Bar chart\", histogram: \"Histogram\", heatmap: \"Heatmap\",",
        "}; const names = chart.series ? chart.series.map((s) => s.name) : [chart.name];",
        "const title = chart.title ? chart.title + \". \" : \"\";",
        "return title + kinds[chart.kind] + \" of \" + names.join(\", \"); } function palette() {",
        "const style = getComputedStyle(document.documentElement);",
        "const names = \"edge line muted soft fg cell pick accent\".split(\" \");",
        "return Object.fromEntries(",
        "names.map((name) => [name, style.getPropertyValue(\"--\" + name).trim()]), ); }",
        "function show(plot, chart, large) { const canvas = element(\"canvas\"),",
        "legend = element(\"div\", \"legend\"), header = element(\"div\", \"plot-header\", legend),",
        "probe = element(\"div\", \"probe\"); let hidden = [], view, pointer;",
        "canvas.setAttribute(\"role\", \"img\");",
        "canvas.setAttribute(\"aria-label\", describe(chart)); const size = () => ({",
        "width: canvas.clientWidth, height: canvas.clientHeight, });",
        "function draw(target, scale, at) { const { width, height } = size();",
        "target.width = width * scale; target.height = height * scale;",
        "const c = target.getContext(\"2d\"); c.scale(scale, scale);",
        "paint(c, view, { width, height }, palette(), at); return c; } function refresh() {",
        "draw(canvas, devicePixelRatio || 1, pointer);",
        "const reading = pointer && readAt(view, size(), pointer); probe.hidden = !reading;",
        "if (!reading) return; const rows = reading.rows.map((row) =>",
        "element(\"div\", \"\", row.name + \"  \" + row.value), );",
        "probe.replaceChildren(reading.title, ...rows); const { width } = size(),",
        "x = pointer.x + canvas.offsetLeft, left = pointer.x <= width / 2;",
        "probe.style.left = left ? x + 14 + \"px\" : \"\";",
        "probe.style.right = left ? \"\" : plot.clientWidth - x + 14 + \"px\"; }",
        "function hide(names) { hidden = names; view = measure(chart, hidden);",
        "const items = (chart.series || []).map(({ name }, i) => { const dot = element(\"i\"),",
        "off = hidden.includes(name); dot.style.background = seriesColor(i);",
        "const button = element(\"button\", off ? \"off\" : \"\", dot, name);",
        "button.title = \"Toggle \" + name; button.setAttribute(\"aria-pressed\", String(!off));",
        "button.onclick = () => { hide(off ? hidden.filter((n) => n !== name) : [...hidden, name]);",
        "legend.children[i].focus(); }; return button; });",
        "if (!chart.series) items.push(element(\"span\", \"\", chart.name)); if (hidden.length)",
        "items.push(cloverPage.button(\"reset\", \"Reset series\", () => hide([])));",
        "legend.replaceChildren(...items); if (canvas.clientWidth) refresh(); } header.append(",
        "cloverPage.button(\"save\", \"Download plot as PNG\", () => {",
        "const file = element(\"canvas\"), c = draw(file, 2);",
        "c.globalCompositeOperation = \"destination-over\"; c.fillStyle = palette().cell;",
        "c.fillRect(0, 0, file.width, file.height);",
        "file.toBlob((blob) => cloverPage.save(blob, \"plot.png\")); }), ); if (!large)",
        "header.append( cloverPage.button(\"expand\", \"Expand plot\", () => expand(chart)), );",
        "canvas.onpointermove = (event) => { pointer = { x: event.offsetX, y: event.offsetY };",
        "refresh(); }; canvas.onpointerleave = () => { pointer = undefined; refresh(); };",
        "probe.hidden = true; plot.classList.add(\"plot\"); plot.append(header, canvas, probe);",
        "hide([]); const observer = new ResizeObserver(() => canvas.clientWidth && refresh());",
        "observer.observe(canvas); matchMedia(\"(prefers-color-scheme: dark)\").addEventListener(",
        "\"change\", () => canvas.isConnected && refresh(), ); } function expand(chart) {",
        "const plot = element(\"div\"),",
        "close = cloverPage.button(\"close\", \"Close\", () => dialog.close()),",
        "title = element(\"h2\", \"\", chart.title || \"Plot\"),",
        "dialog = element(\"dialog\", \"\", element(\"header\", \"\", title, close), plot);",
        "dialog.setAttribute(\"aria-label\", chart.title || \"Plot\");",
        "dialog.onclose = () => dialog.remove();",
        "dialog.onclick = (event) => event.target === dialog && dialog.close();",
        "document.body.append(dialog); dialog.showModal(); show(plot, chart, true); }",
        "function cloverChart(script, chart) { const figure = script.parentElement;",
        "script.remove(); show(figure, chart, false); } return cloverChart; })();",
        NULL};
    clover_write_lines(file, lines);
}
/* ---- end of plot/page.css, chart.js and page.js ---- */

CLOVER_FUNCTION void clover_write_number(FILE *file, double value) {
    char text[64];
    if (!clover_is_finite(value)) {
        fputs("null", file);
        return;
    }
    /* 15 digits are the same with every compiler. The largest numbers need all
       17, or rounding could make them infinite. */
    clover_format(value, value > 1e307 || value < -1e307 ? 17 : 15, text);
    fputs(text, file);
}
/* Writes a text between quotes for JavaScript. A < could end the script. */
CLOVER_FUNCTION void clover_write_quoted(FILE *file, const char *text) {
    fputc('"', file);
    for (; *text; text++) {
        unsigned char c = (unsigned char)*text;
        if (c < 32 || c == '"' || c == '\\' || c == '<') fprintf(file, "\\u%04x", (unsigned)c);
        else fputc(c, file);
    }
    fputc('"', file);
}
CLOVER_FUNCTION void clover_write_field(FILE *file, const char *name, const char *text) {
    if (!*text) return;
    fprintf(file, ",%s:", name);
    clover_write_quoted(file, text);
}

/* The data of a chart, as chart.js describes it */
CLOVER_FUNCTION void clover_write_chart(FILE *file, const clover_item *item) {
    static const char *const kinds[5] = {"", "lines", "bars", "histogram", "heatmap"};
    const clover_chart *chart = (const clover_chart *)item->data;
    int s, i;
    size_t p;
    if (!clover_get_plot()->drawn) {
        clover_get_plot()->drawn = 1;
        fputs("<style>\n", file);
        clover_write_plot_style(file);
        fputs("</style>\n<script>\n", file);
        clover_write_plot_script(file);
        fputs("</script>\n<noscript>Charts need a browser with JavaScript.</noscript>\n", file);
    }
    fprintf(file, "<figure><script>cloverChart(document.currentScript,{kind:\"%s\"",
            kinds[chart->kind]);
    clover_write_field(file, "title", chart->title);
    clover_write_field(file, "x", chart->x);
    clover_write_field(file, "y", chart->y);
    if (chart->kind == CLOVER_HEATMAP) {
        clover_write_field(file, "name", chart->series[0].name);
        fprintf(file, ",columns:%d,values:[", chart->columns);
        for (p = 0; p < chart->series[0].count; p++) {
            if (p) fputc(',', file);
            clover_write_number(file, chart->series[0].values[p]);
        }
        fputs("]})</script></figure>\n", file);
        return;
    }
    if (chart->kind == CLOVER_HISTOGRAM && chart->bins) fprintf(file, ",bins:%d", chart->bins);
    if (chart->kind == CLOVER_BARS) {
        fputs(",labels:[", file);
        for (i = 0; i < chart->label_count; i++) {
            if (i) fputc(',', file);
            clover_write_quoted(file, chart->labels[i]);
        }
        fputc(']', file);
    }
    fputs(",series:[", file);
    for (s = 0; s < chart->series_count; s++) {
        const clover_series *series = &chart->series[s];
        size_t count = chart->kind == CLOVER_BARS ? (size_t)chart->label_count : series->count;
        fputs(s ? ",\n{name:" : "\n{name:", file);
        clover_write_quoted(file, series->name);
        fputs(chart->kind == CLOVER_LINES ? ",points:[" : ",values:[", file);
        for (p = 0; p < count; p++) {
            if (p) fputc(',', file);
            if (chart->kind == CLOVER_LINES) {
                fputc('[', file);
                clover_write_number(file, series->values[2 * p]);
                fputc(',', file);
                clover_write_number(file, series->values[2 * p + 1]);
                fputc(']', file);
            } else if (chart->kind == CLOVER_BARS && !series->set[p]) {
                fputs("null", file);
            } else {
                clover_write_number(file, series->values[p]);
            }
        }
        fputs("]}", file);
    }
    fputs("]})</script></figure>\n", file);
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
