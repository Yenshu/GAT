#include "app_internal.h"

#include <string.h>

#include "util/str.h"

int app_dev_chans(const EngineDevice *d, int is_input)
{
    return is_input ? d->max_in : d->max_out;
}

int app_dev_48k(const EngineDevice *d, int is_input)
{
    return is_input ? d->supports_48k_in : d->supports_48k_out;
}

static int default_input(const App *app)
{
    int i;

    for (i = 0; i < app->ndev; i++)
        if (app->devs[i].is_default_in && app->devs[i].max_in > 0)
            return i;
    return -1;
}

/*
 * Re-finds the stored selection after a (re)enumeration: only the same name
 * on the same host API, and only if it still does 48 kHz.
 */
static int reselect(App *app, const char *name, const char *api, int is_input)
{
    int i;

    if (!name[0])
        return -1;
    for (i = 0; i < app->ndev; i++) {
        const EngineDevice *d = &app->devs[i];

        if (app_dev_48k(d, is_input) && strcmp(d->name, name) == 0 &&
            strcmp(d->host_api, api) == 0)
            return i;
    }
    return -1;
}

void app_device_remember(App *app, int is_input)
{
    const EngineDevice *d = &app->devs[is_input ? app->in_sel : app->out_sel];

    if (is_input) {
        str_copy(app->in_name, sizeof(app->in_name), d->name);
        str_copy(app->in_api, sizeof(app->in_api), d->host_api);
    } else {
        str_copy(app->out_name, sizeof(app->out_name), d->name);
        str_copy(app->out_api, sizeof(app->out_api), d->host_api);
        app->out_missing = 0;
    }
    app_save_settings(app);
}

void app_enumerate(App *app)
{
    char err[512];

    app->devs = NULL;
    app->ndev = 0;
    app->in_sel = app->out_sel = -1;
    app->out_missing = 0;
    if (engine_init(app->engine, err, sizeof(err)) != 0) {
        str_copy(app->status, sizeof(app->status), err);
        return;
    }
    app->ndev = engine_devices(app->engine, &app->devs);
    if (app->ndev < 0) {
        app->ndev = 0;
        str_copy(app->status, sizeof(app->status), i18n_str(STR_OUT_OF_MEMORY));
        return;
    }
    app->in_sel = reselect(app, app->in_name, app->in_api, 1);
    if (app->in_sel < 0 && !app->in_name[0])
        app->in_sel = default_input(app);
    if (app->in_sel >= 0)
        app_device_remember(app, 1);
    /* Keep an unresolved output saved: auto-start skips it, and a later refresh can find it. */
    if (app->out_name[0]) {
        app->out_sel = reselect(app, app->out_name, app->out_api, 0);
        app->out_missing = app->out_sel < 0;
        if (app->out_sel >= 0)
            app_device_remember(app, 0);
    }
}
