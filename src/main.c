#include <stdio.h>
#include <string.h>

#include "app/app.h"
#include "i18n/i18n.h"
#include "platform/os.h"

/* Prints s for --help/--version; both return before ui_run() takes the instance lock. */
static int print_and_exit(const char *s)
{
    os_attach_parent_console();
    puts(s);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        app_apply_saved_language();
        return print_and_exit(i18n_str(STR_USAGE));
    }
    if (argc > 1 && (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0))
        return print_and_exit(GAT_VERSION);
    return ui_run();
}
