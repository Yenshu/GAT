#include "licenses_internal.h"

#include <stdio.h>
#include <string.h>

#include "util/file.h"

#define LICENSE_MAX_BYTES (512 * 1024)

static void license_normalize_newlines(char *text)
{
    char *out = text;

    while (*text) {
        if (*text == '\r') {
            *out++ = '\n';
            text++;
            if (*text == '\n')
                text++;
        } else {
            *out++ = *text++;
        }
    }
    *out = '\0';
}

static void license_reflow(char *text)
{
    char *out = text;
    char *line = text;
    int paragraph = 0;

    while (*line) {
        char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) : strlen(line);
        size_t start = 0;

        while (start < len && (line[start] == ' ' || line[start] == '\t'))
            start++;
        while (len > start && (line[len - 1] == ' ' || line[len - 1] == '\t'))
            len--;
        if (len > start) {
            if (paragraph)
                *out++ = ' ';
            memmove(out, line + start, len - start);
            out += len - start;
            paragraph = 1;
        } else if (paragraph) {
            *out++ = '\n';
            *out++ = '\n';
            paragraph = 0;
        }
        if (!end)
            break;
        line = end + 1;
    }
    *out = '\0';
}

License g_licenses[LICENSE_COUNT] = {
    {"Gimmick Audio Tool", "LICENSE-gimmick-audio-tool.txt",
     "https://github.com/gimmick423/GAT/blob/main/LICENSE", 1, NULL},
    {"RNNoise", "LICENSE-rnnoise.txt",
     "https://github.com/xiph/rnnoise/blob/master/COPYING", 0, NULL},
    {"PortAudio", "LICENSE-portaudio.txt",
     "https://github.com/PortAudio/portaudio/blob/master/LICENSE.txt", 0, NULL},
    {"GLFW", "LICENSE-glfw.txt",
     "https://github.com/glfw/glfw/blob/master/LICENSE.md", 0, NULL},
    {"Nuklear", "LICENSE-nuklear.txt",
     "https://github.com/Immediate-Mode-UI/Nuklear/blob/master/LICENSE", 0, NULL},
    {"Lexend (font)", "LICENSE-lexend-font.txt",
     "https://scripts.sil.org/OFL",
     0, NULL},
    {"DejaVu Sans (font)", "LICENSE-dejavu-font.txt",
     "https://dejavu-fonts.github.io/License.html",
     0, NULL},
};

void licenses_load(void)
{
    char dirs[3][1024];
    char path[1088];
    int i, j, ndirs = 0;

    if (file_exe_dir(dirs[0], sizeof(dirs[0])) == 0)
        ndirs = file_path_join(dirs[1], sizeof(dirs[1]), dirs[0], "..") == 0 ? 2 : 1;
    memcpy(dirs[ndirs], ".", 2);
    ndirs++;

    for (i = 0; i < LICENSE_COUNT; i++) {
        for (j = 0; j < ndirs && !g_licenses[i].text; j++) {
            if (file_path_join(path, sizeof(path), dirs[j], g_licenses[i].file) == 0) {
                g_licenses[i].text = file_read_all(path, LICENSE_MAX_BYTES, NULL);
                if (g_licenses[i].text) {
                    license_normalize_newlines(g_licenses[i].text);
                    if (g_licenses[i].reflow)
                        license_reflow(g_licenses[i].text);
                }
            }
        }
    }
}
