# Usage

## Start streaming

1. Run `GimmickAudioTool`.
2. Pick your microphone.
3. Leave **Output** on *Auto (virtual microphone)* unless you want to choose a specific cable or another output.
4. Press **Start microphone**.

With *Auto*, the app finds or creates the virtual microphone described in [Setting up the virtual microphone](virtual-microphone.md). The window shows its name while streaming; select that microphone in Discord, Zoom, OBS or your other app.

Closing the window stops streaming. If the app created the virtual microphone itself, it removes it again.

## Devices and noise suppression

- Devices that cannot handle 48 kHz mono 16-bit audio are greyed out.
- The refresh button rescans the device list after you plug something in. Device controls are locked while streaming.
- **Noise suppression** can be switched before or during streaming. The audio fades quickly between filtered and raw microphone sound, so there is no click.
- If the same device appears several times with different host-API labels, another entry may work better.

## Window and settings

The waveform and voice-activity indicator react to incoming speech. The status panel explains what the app is doing and shows warnings, for example when a device cannot be opened or no virtual microphone is available.

The footer shows the build version and a **Licenses** link. Clicking the version copies it to the clipboard.

## Tray and startup options

The gear button opens the settings popup. It contains the language selector, **Licenses**, **Quit**, and these options:

- **Minimize to tray** docks a compact borderless window near the system tray.
  - Its minimize button hides the window, and the window also hides when it loses focus. Streaming keeps running.
  - Left-click the tray icon to show or hide the window.
  - On Windows and macOS, right-clicking the icon opens a menu with **Quit**.
  - On Linux the icon has no menu — either click toggles the window.
  - Linux tray support requires a desktop with a legacy XEmbed tray (such as KDE, XFCE or Cinnamon); the option is unavailable in GNOME and Wayland sessions.
- **Start on boot** launches the app when you sign in. Turning it off removes that registration again.
- **Start microphone on launch** starts streaming with the remembered devices and noise-suppression state. If the microphone or virtual microphone is not ready, the app reports why and you can start it manually later.

## Command line

The window is the normal interface. Two options print information and exit:

```sh
GimmickAudioTool --help      # or -h: usage line
GimmickAudioTool --version   # or -v: build version
```

Only one copy of the app runs at a time. A second launch exits with “Gimmick Audio Tool is already running.” `--help` and `--version` still work while another copy is open.

On Linux the window needs an X11 display (Xwayland also works) and OpenGL. Without a display, the app says so and exits.

## Languages

The app is available in English, Deutsch, Français, Español and Português. It uses the saved language first. If none is saved, it checks `GAT_LANG` (`en`, `de`, `fr`, `es` or `pt`), then the system locale or display language, and finally falls back to English. For example:

```sh
GAT_LANG=de GimmickAudioTool
```

Changing the language switches the labels immediately, including while streaming. Device names, host-API names and errors coming directly from the operating system or audio backend may remain in English.

## Saved settings

The app remembers the selected devices, language, noise-suppression state, tray and startup options, and window position. Settings are stored in:

- Windows: `C:\Users\<you>\Documents\GimmickFiles\GimmickAudioTool\settings.ini`
- Linux and macOS: `~/Documents/GimmickFiles/GimmickAudioTool/settings.ini`

Set `GAT_SETTINGS_DIR` to use another folder.

If a remembered microphone is missing, no microphone is selected. If a remembered output is missing, it is marked “(unavailable)” and you need to pick *Auto* or another output before starting. Refreshing the devices finds either one again after it comes back.
