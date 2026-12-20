# Development

## Project layout

| Path | Purpose |
| --- | --- |
| `src/main.c` | `GimmickAudioTool` entry point: `--help`/`--version` print and exit, anything else calls `ui_run()` |
| `src/core/engine.[ch]`, `src/core/devices.c`, `src/core/auto_output.c` | Stream start/stop/stats for the GUI (`engine.c`); device enumeration, selection and validation (`devices.c`); virtual-mic/cable output selection (`auto_output.c`) |
| `src/core/capture.[ch]` | PortAudio input stream; the callback pushes samples into the ring buffer |
| `src/core/playback.[ch]` | PortAudio output stream; the callback pops, denoises and writes samples, and outputs silence on underflow |
| `src/core/denoise.[ch]` | RNNoise wrapper: lifecycle and filter on/off control, fixed-frame processing and the bypass crossfade |
| `src/core/ringbuf.[ch]` | Lock-free single-producer/single-consumer int16 ring buffer |
| `src/core/vmic.h`, `src/core/vmic_linux.c`, `src/core/vmic_stub.c`, `src/core/vmic_pulse.c` | Virtual-mic API (`vmic.h`), Linux implementation (`vmic_linux.c`) and non-Linux stubs (`vmic_stub.c`); Linux `pactl` helpers create/remove the "Gimmick Audio Tool Microphone" PulseAudio/PipeWire devices (`vmic_pulse.c`) |
| `src/i18n/i18n.[ch]`, `src/i18n/i18n_<code>.c` | User-visible strings, one table per language (en, de, fr, es, pt); locale detection and lookup, shared by the engine and GUI |
| `src/platform/instance.h`, `src/platform/instance_<os>.c` | Single-instance lock: named mutex on Windows, `flock` on a runtime-dir lock file elsewhere |
| `src/util/settings.[ch]`, `src/util/settings_path*.c` | GUI persistence: INI parse/format (`settings.c`) and the OS-specific location of `Documents/GimmickFiles/GimmickAudioTool/settings.ini` (`settings_path.c` plus `settings_path_win32.c`/`settings_path_posix.c`) |
| `src/util/str.[ch]`, `src/util/file*.c`, `src/util/win32_str.h` | Shared helpers: `str_copy`/`str_append`, UTF-8 file and path functions (`file_open`, `file_read_all`, `file_exists`/`file_remove`/`file_replace`, `file_path_join`, `file_make_dirs`, `file_exe_dir`) split into shared `file.c` plus `file_win32.c`/`file_posix.c`, `utf8_to_wide()` for Win32 |
| `src/app/app.[ch]`, `src/app/ui.h`, `src/app/app_window.c`, `src/app/app_nuklear.c` | Public `ui_run()` entry point (`app.h`) and the Nuklear window lifecycle on GLFW + OpenGL 2 (`app.c`); internal scaling getters and `SC()` (`ui.h`); window creation, position and scaling (`app_window.c`); embedded-font and Nuklear initialization (`app_nuklear.c`) |
| `src/app/app_state.c`, `src/app/app_devices.c` | Engine log capture, settings save, start/stop/refresh transitions and the virtual-mic lifetime (`app_state.c`); device enumeration, reselection and the device capability helpers (`app_devices.c`) |
| `src/app/theme/` | The "blue suede" look: the palette macros (`colors.h` — `SUEDE_*` controls/text shades plus the `CHROME_*` status-bar chrome) and the Nuklear style application with the tan/red accent push/pop for the primary button (`theme.[ch]`) |
| `src/app/widgets/` | App-independent controls and their helpers, all declared in `widgets.h`: the plain/icon buttons and the mic-icon accent button (`buttons.c`), the on/off pill switch (`filter_switch.c`), the canvas-drawn vector mic glyph (`icons.c` — no font glyph exists for a slashed mic), the `text_block`/`text_block_height`/`text_width`/`button_label_width` text helpers (`text.c`), the delayed native-Nuklear tooltip wrapper (`tooltip.c`) and the `click_cursor`/`title_button_cursor` pointer-shape tracking (`cursor.c`) |
| `src/app/popups/` | The `popup_begin`/`popup_end` floating-window bookkeeping shared by the popups (`popup.[ch]` — fixed window ids, the translated title is only the titlebar label) and the settings popup content: language, tray, start-on-boot, start microphone on launch, Licenses and Quit, opened by the gear (`settings_popup.c`) |
| `src/app/panels/` | Canvas-drawn feedback visuals: the VAD-animated waveform hero (`hero.c`) and the voice-activity visualizer (`feedback.c`) |
| `src/app/sections/` | The main-window sections, one file each: the slim header strip with title and gear button (`header.c`), the mic/output rows with the refresh icon button (`device_rows.c`), the device combo widget (`device_combo.c`), the noise-suppression switch row (`filter_row.c`), the scrollable status console panel filling the space down to the Start row (`status_panel.c`) and the bottom-anchored Start/Stop microphone row with the state mic icon (`start_button.c`) |
| `src/app/app_draw.c` | Main-window composition only: the window frame, layout-row wiring of the sections and panels, and the licenses footer plus the popup invocations |
| `src/app/app_tray.c`, `src/platform/dock*.c` | Pinned mode (borderless window docked bottom-right via shared `dock.c` plus `dock_win32.c`/`dock_x11.c`/`dock_macos.c`), tray icon create/remove and the autostart checkbox (`app_tray.c`) |
| `src/platform/tray_<os>.c{,.m}`, `src/assets/icon.[ch]`, `src/assets/mkicon.c` | "Minimize to tray" icon (Win32 NOTIFYICON, X11 XEmbed, macOS NSStatusItem) and the procedurally generated app icon; `mkicon.c` is a build-time host tool that renders it into `app.ico` for the Windows exe resource (`src/assets/app.rc.in`) |
| `src/platform/autostart.h`, `src/platform/autostart_<os>.c` | "Start on boot": HKCU `Run` registry value on Windows, freedesktop `~/.config/autostart` entry on Linux, `~/Library/LaunchAgents` plist on macOS |
| `src/platform/os.h`, `src/platform/os_<platform>.c` | Small desktop-OS services used by shared GUI code (`os_win32.c`, `os_linux.c`, `os_macos.c`): parent-console attach, info popup, opening URLs, GLFW init hints and initial layout-scale policy |
| `src/app/licenses/licenses.[ch]`, `src/app/licenses/licenses_files.c` | Licenses footer and popup drawing (`licenses.c`); loading the bundled third-party licenses from `LICENSE-*.txt` or the fallback link (`licenses_files.c`) |
| `src/nuklear/nk_impl.c`, `src/nuklear/nk_config.h` | Compiles Nuklear and its GLFW/OpenGL 2 backend (fetched at a pinned commit) |
| `src/assets/fonts/`, `src/assets/embedded_font.h`, `src/assets/mkfont.c` | DejaVu Sans subset (Latin ranges + the ⚙/⟳ icon glyphs in `i18n_glyph_ranges`), compiled into the GUI so every shipped translation renders; no font file is needed at runtime. `mkfont.c` is a build-time host tool that writes it as the `embedded_font.c` array |
| `tests/pcm_test.c` | Offline PCM tests (`ctest`): fixed-frame denoiser output, bypass and the playback callback |
| `tests/i18n_test.c` | Checks every translation is filled, matches English placeholders and fits the GUI font's glyph ranges |
| `tests/settings_test.c` | Settings INI round-trip and malformed-value checks via `GAT_SETTINGS_DIR` (`ctest`) |
| `tests/instance_test.c` | Single-instance acquire/refuse/release checks (`ctest`) |
| `tests/pcm_test.h`, `tests/test_util.h` | Test scaffolding shared inside `tests/`: `pcm_test.h` for the pcm binary (globals, the aborting `CHECK`), `test_util.h` for the other tests (`CHECK`, `TEST_SUMMARY`, `set_env`/`process_id`/`rm_dir` shims) |
| `.github/workflows/`, `.github/actions/` | CI workflows plus the composite actions they share: `rnnoise-model` (model download and cache) and `package` (release archive) |
| `third_party/rnnoise` | RNNoise git submodule, compiled into a static `rnnoise` library by CMake |

## CI and releases

GitHub Actions (`.github/workflows/`) is intentionally cost-limited:

- The only pull-request validation is `linux.yml`: one Ubuntu GCC/system-PortAudio job for pushes to `main` and non-draft pull requests that change build inputs (`CMakeLists.txt`, `src/`, `tests/`, the RNNoise submodule or that workflow/model action). It builds with warnings as errors (`-DGAT_WERROR=ON`), runs `ctest`, smoke-runs `--help`/`--version` and runs the strict C11 syntax check of the non-GUI sources. Documentation-only changes and draft PRs do not spend runner minutes; manual runs are always available.
- `windows.yml` runs on pushes to `main` that change the same build inputs, and by hand (Actions > Windows > Run workflow). It does not run on pull requests, because hosted Windows minutes are more expensive, so a Windows-only break shows up right after merge rather than at release time. Each run tests both MSVC configurations: vcpkg PortAudio and FetchContent PortAudio.
- `release.yml` builds the Linux x86_64 and Windows x64 release archives only when a `v*` tag is pushed or the workflow is started by hand. Each target runs `ctest` after building; a failing test stops that target before packaging, and no release is published. Pushing a `v*` tag publishes them as a GitHub release with `SHA256SUMS.txt`. Tags containing `-` (for example `v0.2.0-rc1`) are published as prereleases. Workflow artifacts expire after 7 days.
- `macos.yml` is manual-only, because hosted macOS minutes are the most expensive. Its `mode` input selects `package` (default, universal archive only), `test` (Homebrew build + tests) or `both`. If `release_tag` is set in a packaging mode, it uploads the archive to that existing release and updates `SHA256SUMS.txt`.

```sh
git tag v0.1.0 && git push origin v0.1.0
```
