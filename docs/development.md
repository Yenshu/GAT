# Development

Gimmick Audio Tool is a small cross-platform desktop application written in C11. It ships as one executable that combines a Nuklear/GLFW interface with a PortAudio capture/playback pipeline and RNNoise noise suppression. Platform-specific behavior is isolated in small backends rather than spread through the shared code.

## Project layout

| Path | Purpose |
| --- | --- |
| `src/main.c` | Program entry point: `--help`/`--version`, otherwise open the GUI |
| `src/core/` | Audio engine, device selection, capture/playback, RNNoise wrapper, ring buffer and virtual-microphone setup |
| `src/app/` | Main window, sections, widgets, popups, theme, tray interaction and licenses UI |
| `src/platform/` | OS backends for the tray, docking, autostart, single-instance lock and other desktop integration |
| `src/i18n/` | Translation tables and language detection |
| `src/util/` | Settings, UTF-8 file/path helpers and small shared utilities |
| `src/assets/` | Embedded font/icon generation and build-time assets |
| `src/nuklear/` | Nuklear configuration and backend compilation |
| `tests/` | Automated tests run with `ctest` |
| `.github/` | CI, packaging and release workflows |
| `third_party/rnnoise` | RNNoise submodule |

## How the audio flows

1. The microphone stream writes 48 kHz mono samples into a lock-free ring buffer.
2. The output stream consumes fixed 10 ms frames and runs each one through RNNoise.
3. The filtered audio goes to the selected output, normally the speaker end of a virtual cable.
4. Turning noise suppression off crossfades to the unfiltered signal instead of stopping the stream.

The capture and playback callbacks are real-time code: they must not allocate, lock, print or block. Device selection, stream setup, settings and all GUI work happen on the main thread and communicate with the audio path through the engine layer. On Linux the engine can create the PulseAudio/PipeWire virtual microphone; on Windows and macOS it looks for an installed virtual cable.

## Building and testing

See [Building](building.md) for dependencies and platform-specific instructions. The usual development loop is:

```sh
git submodule update --init --recursive
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The tests do not need audio hardware. They cover the PCM/denoising path, translations, settings persistence and the single-instance lock. The instance test expects no other copy of Gimmick Audio Tool to be running.

## Contribution notes

- Keep the code portable C11 and warning-free with GCC, Clang and MSVC.
- Add every new user-visible string to all translation tables.
- Keep the real-time callback constraints in mind when touching the audio path.
- Update the user documentation when behavior, build steps or platform requirements change.

## CI and releases

CI is deliberately cost-limited:

- **Linux** is the automatic pull-request validation. It builds with warnings as errors, runs the tests and smoke-checks `--help` and `--version`.
- **Windows** runs automatically only for build-affecting pushes to `main`, or manually.
- **macOS** is manual-only.
- **Releases** are built from `v*` tags or a manual release workflow run.

Pushing a `v*` tag tests and publishes the Linux x86_64 and Windows x64 archives with checksums. Tags containing `-` become prereleases. The manual macOS workflow can build a universal archive and attach it to an existing release. For example:

```sh
git tag v0.2.0 && git push origin v0.2.0
```
