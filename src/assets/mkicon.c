/*
 * Build-time host tool (Windows only): renders the procedural icon into a
 * multi-size .ico, which app.rc embeds in the executables so the file icon
 * (Explorer, taskbar pinning) matches the runtime window/tray icon.
 * Usage: mkicon <out.ico>
 */
#include "icon.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int kSizes[] = {16, 24, 32, 48, 64, 256};

static void put_u16(FILE *f, unsigned v)
{
    fputc((int)(v & 0xffu), f);
    fputc((int)((v >> 8) & 0xffu), f);
}

static void put_u32(FILE *f, unsigned long v)
{
    fputc((int)(v & 0xffu), f);
    fputc((int)((v >> 8) & 0xffu), f);
    fputc((int)((v >> 16) & 0xffu), f);
    fputc((int)((v >> 24) & 0xffu), f);
}

/* One ICO image: BITMAPINFOHEADER + BGRA pixels + 1 bpp AND mask. */
static unsigned long image_size(int size)
{
    unsigned long and_row = ((unsigned long)size + 31ul) / 32ul * 4ul;

    return 40ul + (unsigned long)size * (unsigned long)size * 4ul +
           and_row * (unsigned long)size;
}

static void write_entry(FILE *f, int size, unsigned long offset)
{
    fputc(size >= 256 ? 0 : size, f); /* width byte; 0 means 256 */
    fputc(size >= 256 ? 0 : size, f); /* height byte */
    fputc(0, f);                      /* palette size */
    fputc(0, f);                      /* reserved */
    put_u16(f, 1);                    /* planes */
    put_u16(f, 32);                   /* bpp */
    put_u32(f, image_size(size));
    put_u32(f, offset);
}

static int write_image(FILE *f, const unsigned char *rgba, int size)
{
    unsigned char row[32]; /* <= 256 px / 8 per AND-mask row */
    int x, y, i, nbytes = (size + 31) / 32 * 4;

    put_u32(f, 40);                         /* BITMAPINFOHEADER size */
    put_u32(f, (unsigned long)size);
    put_u32(f, (unsigned long)size * 2ul);  /* XOR + AND heights */
    put_u16(f, 1);
    put_u16(f, 32);
    put_u32(f, 0);                          /* BI_RGB */
    put_u32(f, image_size(size) - 40ul);
    put_u32(f, 0);
    put_u32(f, 0);
    put_u32(f, 0);
    put_u32(f, 0);
    for (y = size - 1; y >= 0; y--) {       /* XOR: bottom-up BGRA */
        for (x = 0; x < size; x++) {
            const unsigned char *p =
                rgba + ((size_t)y * (size_t)size + (size_t)x) * 4u;

            fputc(p[2], f);
            fputc(p[1], f);
            fputc(p[0], f);
            fputc(p[3], f);
        }
    }
    for (y = size - 1; y >= 0; y--) {       /* AND: 1 = transparent */
        memset(row, 0, sizeof(row));
        for (x = 0; x < size; x++) {
            const unsigned char *p =
                rgba + ((size_t)y * (size_t)size + (size_t)x) * 4u;

            if (p[3] == 0)
                row[x / 8] |= (unsigned char)(0x80 >> (x % 8));
        }
        for (i = 0; i < nbytes; i++)
            fputc(row[i], f);
    }
    return ferror(f) ? -1 : 0;
}

int main(int argc, char **argv)
{
    unsigned char *px[sizeof(kSizes) / sizeof(kSizes[0])];
    const char *out;
    FILE *f;
    unsigned long off;
    int i, n = (int)(sizeof(kSizes) / sizeof(kSizes[0])), rc = 1;

    if (argc < 2) {
        fprintf(stderr, "usage: %s <out.ico>\n", argv[0]);
        return 1;
    }
    out = argv[1];
    memset(px, 0, sizeof(px));
    for (i = 0; i < n; i++) {
        px[i] = icon_rgba(kSizes[i]);
        if (!px[i]) {
            fprintf(stderr, "icon_rgba(%d) failed\n", kSizes[i]);
            goto out;
        }
    }
    f = fopen(out, "wb");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", out);
        goto out;
    }
    put_u16(f, 0); /* reserved */
    put_u16(f, 1); /* type: icon */
    put_u16(f, (unsigned)n);
    off = 6ul + 16ul * (unsigned long)n;
    for (i = 0; i < n; i++) {
        write_entry(f, kSizes[i], off);
        off += image_size(kSizes[i]);
    }
    for (i = 0; i < n; i++)
        if (write_image(f, px[i], kSizes[i]) != 0)
            break;
    if (i == n && fclose(f) == 0)
        rc = 0;
    else
        fclose(f);
out:
    for (i = 0; i < n; i++)
        free(px[i]);
    if (rc)
        remove(out);
    return rc;
}
