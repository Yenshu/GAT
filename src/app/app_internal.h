#ifndef GAT_APP_INTERNAL_H
#define GAT_APP_INTERNAL_H

/* Internals shared by the src/app sources; the public entry point is ui_run() in app.h. */

#include "nuklear/nk_config.h"
#include "nuklear.h"

#include <GLFW/glfw3.h>

#include "app/widgets/widgets.h"
#include "core/engine.h"
#include "i18n/i18n.h"
#include "platform/tray.h"
#include "util/settings.h"

#define WINDOW_WIDTH 320
#define WINDOW_HEIGHT 440
#define FONT_HEIGHT 16.10f
#define ROW 26
#define LABEL_ROW 20
#define COMBO_ROW 22 /* row height of one item inside a combo dropdown */
#define HEADER_H 20  /* slim header row: icon + title left, gear menu right */
#define FEEDBACK_H 100 /* feedback row: hero waveform + VAD box + stat lines */
#define ICON_BTN 26  /* square icon button (the refresh glyph next to Output) */
#define SETTINGS_W 312.0f
#define SETTINGS_H 254.0f

typedef struct {
    float scale;        /* layout scale: content scale / framebuffer scale, see ui_scale() */
    float raster_scale; /* font raster scale: raw window content scale */
    const struct nk_user_font *font_semibold; /* buttons/titles weight, NULL until app_init_nuklear */
    const struct nk_user_font *font_label;    /* section labels; shares the semibold bake */
    const struct nk_user_font *font_icon;     /* DejaVu gear/refresh glyphs, 1.45x face */
    Engine *engine;
    VirtualMic vmic; /* Linux virtual mic made by engine_auto_output(), see app_release_vmic() */
    const EngineDevice *devs;
    int ndev;
    int in_sel;  /* position in devs, -1: none */
    int out_sel; /* position in devs, -1: auto */
    int out_missing; /* saved output is unavailable; out_sel stays -1 until the user chooses */
    char in_name[SETTINGS_NAME_MAX], out_name[SETTINGS_NAME_MAX];
    char in_api[SETTINGS_API_MAX], out_api[SETTINGS_API_MAX]; /* host API of the selection, to tell same-named entries apart */
    int filter_on; /* Noise filter switch: 0 = bypass, raw mic passthrough */
    int running;
    int refresh_pending;
    EngineStats stats;
    float vad_draw;    /* smoothed stats.vad, drives the hero waveform bars */
    double last_frame; /* glfwGetTime() of the previous loop iteration */
    float frame_dt;    /* seconds since last_frame, clamped to [0, 1] */
    I18nLang lang;
    char mic[256]; /* virtual-mic name for other apps while auto output runs, "" otherwise */
    char status[1024];
    char notice[1024]; /* warnings from the engine log */
    struct nk_scroll status_scroll; /* status console scroll position; kept here because nested-group scroll state doesn't persist across frames */
    GLFWwindow *win;
    GLFWcursor *hand_cursor; /* pointing hand, NULL when unsupported */
    GLFWcursor *no_cursor;   /* "not allowed" circle, NULL when unsupported */
    UiCursor cursor;         /* set while building a frame that hovers a control */
    int to_tray;     /* "Minimize to tray" checkbox */
    int tray_avail;  /* tray_available(), probed once at startup */
    Tray *tray;
    int settings_open;
    int boot;          /* "Start on boot" checkbox */
    int auto_start;    /* "Start filter on launch" checkbox */
    int pinned;      /* borderless window docked at the bottom screen corner */
    int was_focused; /* focused last frame: hide on the focused -> unfocused edge */
    int uncollapse;  /* re-expand the Nuklear titlebar on the next show */
    int saved_x, saved_y, have_pos;
} App;

/* EngineLogFn: echoes to stderr and appends the line to app->notice. */
void app_on_log(void *user, const char *msg);

/* Pinned windows store the pre-pin position, not the docked corner. */
void app_save_settings(App *app);

/* (Re)enumerates the devices and re-applies the stored selections. */
void app_enumerate(App *app);

/* Clears notices, restarts PortAudio and enumerates again. */
void app_refresh(App *app);

/* Starts streaming; failures land in app->status. */
void app_start(App *app);

void app_stop(App *app, const char *status);

/* Removes the virtual mic (logging when that fails) and undoes its env changes. */
void app_release_vmic(App *app);

/* Borderless window docked at the bottom-right corner, no taskbar/alt-tab entry. */
void app_set_pinned(App *app, int on);

void app_apply_to_tray(App *app);

/* Per-frame tray recovery, minimize-to-tray hide and pinned docking. */
void app_frame_housekeeping(App *app);

/* On failure the checkbox snaps back to the real registration state. */
void app_apply_autostart(App *app);

/* Channel count / 48 kHz support of the side is_input picks. */
int app_dev_chans(const EngineDevice *d, int is_input);

int app_dev_48k(const EngineDevice *d, int is_input);

/* Copies the selected device's name/API into the persisted selection. */
void app_device_remember(App *app, int is_input);

void app_device_combo(struct nk_context *ctx, App *app, int is_input);

void hero_draw(struct nk_context *ctx, App *app);

void feedback_draw(struct nk_context *ctx, App *app);

void header_draw(struct nk_context *ctx, App *app, const char *title,
                 struct nk_rect clip);

void device_rows_draw(struct nk_context *ctx, App *app);

void filter_row_draw(struct nk_context *ctx, App *app);

void status_panel_draw(struct nk_context *ctx, App *app);

void start_button_draw(struct nk_context *ctx, App *app);

void app_draw(struct nk_context *ctx, App *app, int width, int height);

/* Creates the GLFW window and applies the initial content-scale layout. */
GLFWwindow *app_init_window(App *app, const Settings *settings);

/* Creates the Nuklear context and installs the scaled embedded fonts. */
struct nk_context *app_init_nuklear(App *app, GLFWwindow *win);

void app_render(GLFWwindow *win);

void settings_popup_draw(struct nk_context *ctx, App *app, float width, float height);

#endif
