# Building

## Prebuilt binaries

Each [release](../../../releases) has archives for Linux x86_64 and Windows x64, with PortAudio linked in statically. A macOS universal (arm64 + x86_64) archive is added only when the manual macOS workflow is run for that tag (see [CI and releases](development.md#ci-and-releases)). The Linux binary needs `libasound2`, X11 (or Xwayland) and `libGL.so.1` (`libgl1`). The Windows binaries link the MSVC runtime statically, so no Visual C++ Redistributable is needed.

## Building from source

You need CMake 3.18 or later, a C11 compiler (MSVC: Visual Studio 2022 17.5 or later) and git. Clone with the submodule:

```sh
git clone --recursive <repository-url>
cd <project-directory>
# if you already cloned without --recursive:
git submodule update --init --recursive
```

On the first configure, CMake downloads the RNNoise model weights (`rnnoise_data-<hash>.tar.gz`, about 60 MB) from `media.xiph.org` and checks their SHA-256. These weights are not stored in the RNNoise git repository. To build offline, download the file named in `third_party/rnnoise/model_version` ahead of time and pass `-DRNNOISE_MODEL_ARCHIVE=/path/to/rnnoise_data-<hash>.tar.gz`.

CMake looks for PortAudio in this order:

1. An installed CMake package (for example, from vcpkg)
2. `pkg-config` (`portaudio-2.0`, from Homebrew or apt)
3. PortAudio v19.7.0 fetched from GitHub with `FetchContent` and linked statically

Pass `-DGAT_FETCH_PORTAUDIO=ON` to always use option 3.

The window needs OpenGL, and CMake fetches [GLFW](https://www.glfw.org/) 3.4 and [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) (pinned commit, SHA-256 checked) on the first configure.

### Windows (Visual Studio 2022 17.5+ and vcpkg)

```bat
vcpkg install portaudio:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
build\Release\GimmickAudioTool.exe --version
```

If you don't use vcpkg, leave out the `vcpkg install` step and the toolchain flag. PortAudio is then fetched and built statically.

### macOS (Homebrew)

```sh
brew install cmake pkg-config portaudio
cmake -S . -B build
cmake --build build
./build/GimmickAudioTool --version
```

If macOS asks for microphone access when you start streaming, allow it for GimmickAudioTool (or the terminal you started it from) in System Settings > Privacy & Security > Microphone.

### Linux (Debian/Ubuntu)

```sh
sudo apt install build-essential cmake pkg-config portaudio19-dev
sudo apt install xorg-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build
./build/GimmickAudioTool --version
```

If you build PortAudio from source (no `portaudio19-dev`), install `libasound2-dev` first. Without it, PortAudio is built with no ALSA support.

For better RNNoise performance on x86, add `-DCMAKE_C_FLAGS="-march=native"`. This also removes the "Only SSE and SSE2 are available" warning.

Other build options:

- `-DGAT_LTO=OFF` disables link-time optimization, which is on for Release/RelWithDebInfo/MinSizeRel builds.
- `-DGAT_STATIC_CRT=OFF` links the MSVC runtime DLLs (`/MD`) instead of statically (`/MT`); the executable then needs the [Visual C++ Redistributable](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist). MSVC only, default ON.
