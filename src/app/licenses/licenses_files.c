#include "licenses_internal.h"

#include <stdio.h>
#include <string.h>

#include "util/file.h"

#define LICENSE_MAX_BYTES (512 * 1024)

License g_licenses[LICENSE_COUNT] = {
    {"RNNoise", "LICENSE-rnnoise.txt",
     "https://github.com/xiph/rnnoise/blob/master/COPYING", NULL},
    {"PortAudio", "LICENSE-portaudio.txt",
     "https://github.com/PortAudio/portaudio/blob/master/LICENSE.txt", NULL},
    {"GLFW", "LICENSE-glfw.txt",
     "https://github.com/glfw/glfw/blob/master/LICENSE.md", NULL},
    {"Nuklear", "LICENSE-nuklear.txt",
     "https://github.com/Immediate-Mode-UI/Nuklear/blob/master/LICENSE", NULL},
    {"DejaVu Sans (font)", "LICENSE-dejavu-font.txt",
     "https://dejavu-fonts.github.io/License.html",
     NULL},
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
            if (file_path_join(path, sizeof(path), dirs[j], g_licenses[i].file) == 0)
                g_licenses[i].text = file_read_all(path, LICENSE_MAX_BYTES, NULL);
        }
    }
}
