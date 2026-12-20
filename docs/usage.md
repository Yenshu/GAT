# Usage

Run `GimmickAudioTool` to open the window: pick the microphone and the output (*Auto (virtual microphone)* sets up the virtual microphone as described in [Setting up the virtual microphone](virtual-microphone.md)) and press **Start microphone**. The **Noise suppression** switch above the bottom button turns the denoiser on and off: while streaming it switches between the filtered audio and the raw microphone signal on the fly (with a short fade, so there is no click), and it stays clickable whether streaming or not. The button itself carries a microphone icon that mirrors the stream state: slashed while stopped, live while streaming. The gear button in the header opens the settings popup with the language option, the **Minimize to tray**, **Start on boot** and **Start microphone on launch** checkboxes, and **Licenses** and **Quit**. The window shows the voice-activity level and the microphone name to select in other apps. Devices that don't accept 48 kHz mono 16-bit are greyed out. The refresh button next to the device rows re-scans the devices after you plug one in; it and the device settings are disabled while streaming (language and tray options stay enabled). **Minimize to tray** turns the window into a borderless window docked at the bottom-right of the screen, next to the system tray (like Mullvad VPN's pinned app): it leaves the taskbar and shows a title bar with only a minimize button, which hides it to the tray (streaming keeps running). The window also hides when it loses focus. A left click on the tray icon shows or hides it; a right click opens a menu with **Quit**. Unchecking brings the normal window back where it was. On Windows the tray icon always works; on macOS it lives in the menu bar; on Linux it needs a desktop with a legacy XEmbed tray (KDE, XFCE, Cinnamon - not GNOME or Wayland sessions), where the option is greyed out and a right click on the icon acts like a left click (there is no menu). **Start on boot** registers the app to launch at sign-in: a `Run` registry value on Windows, a desktop entry in `~/.config/autostart` on Linux, a `~/Library/LaunchAgents` agent on macOS; unchecking removes the entry again. **Start microphone on launch** starts streaming as soon as the window opens, with the remembered microphone and output and the saved **Noise suppression** state, just as the Start microphone button does; this also happens when **Start on boot** opens the app at sign-in. It tries only once: if the microphone or virtual microphone isn't ready, the reason shows in the status line and you can press Start microphone later. The status bar at the bottom shows the build version (the git tag on releases, `v<version>` otherwise) and the **Licenses** link, which opens a popup listing the bundled third-party licenses. Clicking the version copies it to the clipboard. Hovering the version or the **Noise suppression** row shows a short translated explanation. Closing the window stops streaming and removes the virtual microphone.

The input and output streams are opened separately, so they can use different host APIs (for example, a WASAPI microphone and an MME VB-Cable device on Windows). Each denoised frame (480 samples, 10 ms) plays as soon as it is denoised, adding no extra latency beyond the frame itself.

## Command line

The window is the only interface. Two options print and exit without opening it:

```
GimmickAudioTool --help      # or -h: usage line
GimmickAudioTool --version   # or -v: build version (the git tag on releases)
```

On Windows they print to the console the app was started from. Any other argument is ignored and the window opens.

Only one copy of the app runs at a time: a second launch exits with "Gimmick Audio Tool is already running." (on Windows also as a dialog). `--help` and `--version` still work alongside a running copy.

On Linux the window needs an X11 display (Xwayland works on Wayland desktops) and `libGL.so.1`. Without a display it says so and exits.

## Languages

The app comes in English, Deutsch, Français, Español and Português. The language is picked automatically, in this order:

1. The **Language** saved in the settings popup
2. `GAT_LANG` (`en`, `de`, `fr`, `es` or `pt` — for example `GAT_LANG=de GimmickAudioTool`)
3. `LC_ALL`, then `LC_MESSAGES`, then `LANG` (`de_DE.UTF-8` and `de-DE` both work)
4. The OS display language (Windows)
5. English

The **Language** combo switches all labels live, without restarting the stream. Device and host-API names and PortAudio's own error text (`Pa_GetErrorText`) always stay English.

## Settings

The app remembers your choices across restarts — the input and output devices (matched back by name and host API), the language, the **Noise suppression** switch, **Minimize to tray**, **Start on boot**, **Start microphone on launch** and the window position. They are stored in `settings.ini` inside `GimmickFiles/GimmickAudioTool` in your Documents folder (`C:\Users\<you>\Documents\GimmickFiles\GimmickAudioTool\settings.ini` on Windows, `~/Documents/GimmickFiles/GimmickAudioTool/settings.ini` on Linux and macOS; `GAT_SETTINGS_DIR` overrides the folder). If a remembered microphone is gone, no microphone is selected; if a remembered output is gone, the output shows "(unavailable)" and **Start microphone** asks you to pick *Auto* or another output. A refresh finds either once the device is back.
