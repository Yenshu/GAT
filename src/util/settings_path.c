#include "settings_internal.h"

#include "file.h"
#include "str.h"

#include <stdlib.h>
#include <string.h>

int settings_dir(char *buf, size_t size)
{
    const char *env = getenv("GAT_SETTINGS_DIR");
    char *p;
    size_t pos;

    if (env && *env) {
        str_copy(buf, size, env);
    } else {
        if (settings_documents_dir(buf, size) != 0)
            return -1;
        pos = strlen(buf);
        if (str_append(buf, size, &pos, SETTINGS_DIR_SUFFIX) != 0)
            return -1;
    }
    for (p = buf; *p; p++)
        if (*p == '\\')
            *p = '/';
    return 0;
}

int settings_file_path(char *buf, size_t size)
{
    char dir[SETTINGS_PATH_MAX];

    if (settings_dir(dir, sizeof(dir)) != 0)
        return -1;
    return file_path_join(buf, size, dir, SETTINGS_FILE);
}
