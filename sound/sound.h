#ifndef CLOVER_SOUND_H
#define CLOVER_SOUND_H
/* Adds a sound with a player next to the program's output. Samples go from -1
   to 1. With 2 channels, left and right alternate and a frame is one of each.
   The rate is the number of frames per second, such as 44100. The title can be
   NULL. */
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
__attribute__((import_module("clover"), import_name("sound")))
void play_sound(const char *title, const float *samples, int frames, int channels, int rate);
#ifdef __cplusplus
}
#endif
#else
/* Elsewhere, sounds go into a web page, as described below. */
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
#ifdef __cplusplus
extern "C" {
#endif

typedef struct clover_sound {
    char *title;
    double seconds;
    clover_bytes wav;
} clover_sound;

CLOVER_FUNCTION void clover_write_sound(FILE *file, const clover_item *item) {
    const clover_sound *sound = (const clover_sound *)item->data;
    long tenths = (long)(sound->seconds * 10 + 0.5);
    fputs("<figure><figcaption>", file);
    clover_write_text(file, sound->title);
    fprintf(file, "<span>%ld.%ld s</span></figcaption>"
                  "<audio controls src=\"data:audio/wav;base64,", tenths / 10, tenths % 10);
    clover_write_base64(file, &sound->wav);
    fputs("\"></audio></figure>\n", file);
}
CLOVER_FUNCTION void clover_put_little(clover_bytes *out, unsigned long value, int bytes) {
    for (; bytes > 0; bytes--) {
        clover_put(out, value);
        value >>= 8;
    }
}

CLOVER_FUNCTION void play_sound(const char *title, const float *samples, int frames,
                                int channels, int rate) {
    clover_output *output = clover_get_output();
    clover_sound *sound;
    size_t count, i;
    unsigned long bytes;
    if (channels < 1 || channels > 2) clover_fail("play_sound needs 1 or 2 channels.");
    if (rate < 3000 || rate > 192000)
        clover_fail("play_sound needs a rate from 3,000 to 192,000.");
    if (frames < 1) clover_fail("play_sound needs at least one frame.");
    if (!samples)
        clover_fail("play_sound does not point to enough data. Check the pointer and the sizes.");
    if (++output->sounds > 24) clover_fail("A program can add up to 24 sounds.");
    /* Checked before the multiplication, which could overflow */
    if ((size_t)frames > (size_t)32 * 1024 * 1024 / (size_t)channels ||
        (output->sound_bytes += (size_t)frames * (size_t)channels * 2) >
            (size_t)64 * 1024 * 1024)
        clover_fail("The sounds of one run can take up to 64 MiB.");
    count = (size_t)frames * (size_t)channels;
    bytes = (unsigned long)count * 2;
    sound = (clover_sound *)clover_allocate(sizeof *sound);
    sound->title = clover_copy_text(title, 512);
    sound->seconds = (double)frames / rate;
    /* 16-bit WAV, which every browser can play */
    clover_put_text(&sound->wav, "RIFF");
    clover_put_little(&sound->wav, bytes + 36, 4);
    clover_put_text(&sound->wav, "WAVEfmt ");
    clover_put_little(&sound->wav, 16, 4);
    clover_put_little(&sound->wav, 1, 2);
    clover_put_little(&sound->wav, (unsigned long)channels, 2);
    clover_put_little(&sound->wav, (unsigned long)rate, 4);
    clover_put_little(&sound->wav, (unsigned long)rate * (unsigned long)channels * 2, 4);
    clover_put_little(&sound->wav, (unsigned long)channels * 2, 2);
    clover_put_little(&sound->wav, 16, 2);
    clover_put_text(&sound->wav, "data");
    clover_put_little(&sound->wav, bytes, 4);
    for (i = 0; i < count; i++) {
        double level = samples[i];
        long value;
        /* NaN fails every comparison and becomes silence. */
        if (!(level >= -1 && level <= 1)) level = level > 1 ? 1 : level < -1 ? -1 : 0;
        value = (long)(level * 32767 + 32768.5) - 32768;
        clover_put_little(&sound->wav, (unsigned long)value, 2);
    }
    clover_add_item(clover_write_sound, sound);
}

#ifdef __cplusplus
}
#endif
#endif
#endif
