#ifndef GAT_ICON_H
#define GAT_ICON_H

/*
 * Procedurally generated app icon (dark rounded square with white "waveform"
 * bars) so the window, taskbar and tray all get an icon without shipping an
 * asset file.
 */

/*
 * Returns a malloc'd size*size*4 RGBA buffer (straight alpha), or NULL.
 * The caller frees it. Works at any size >= 4.
 */
unsigned char *icon_rgba(int size);

#endif
