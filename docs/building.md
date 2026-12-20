# Building

## Use a prebuilt release

Most people do not need to build the app. Each [release](../../../releases) provides Linux x86_64 and Windows x64 archives; some releases also include a universal macOS build.

The Windows executable does not require the Visual C++ Redistributable. On Linux, the executable needs ALSA (`libasound2`), X11 or Xwayland, and OpenGL (`libgl1`).

## Get the source

You need CMake 3.18 or newer, a C11 compiler and git. On Windows, use Visual Studio 2022 17.5 or newer.

```sh
git clone --recursive <repository-url>
cd <project-directory>
```

If you already cloned without `--recursive`, fetch the RNNoise submodule with:

```sh
git submodule update --init --recursive
```

## Before you build

The first configure downloads the RNNoise model weights (about 60 MB). For an offline build, download the archive named in `third_party/rnnoise/model_version` in advance and pass it to CMake:

```sh
cmake -S . -B build -DRNNOISE_MODEL_ARCHIVE=/path/to/rnnoise_data-<hash>.tar.gz
```

CMake uses an installed PortAudio copy when available and otherwise builds one automatically. The GUI requires OpenGL; GLFW and Nuklear are downloaded by CMake.

## Windows

With vcpkg:

```bat
vcpkg install portaudio:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
build\Release\GimmickAudioTool.exe --version
```

Without vcpkg, omit the `vcpkg install` command and the toolchain flag. CMake then builds PortAudio statically instead.

## macOS

```sh
brew install cmake pkg-config portaudio
cmake -S . -B build
cmake --build build
./build/GimmickAudioTool --version
```

If macOS asks for microphone access when you start streaming, allow it for Gimmick Audio Tool — or for the terminal you launched it from — in System Settings > Privacy & Security > Microphone.

## Linux (Debian/Ubuntu)

```sh
sudo apt install build-essential cmake pkg-config portaudio19-dev
sudo apt install xorg-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build
./build/GimmickAudioTool --version
```

If you do not install `portaudio19-dev`, install `libasound2-dev` before configuring. Without it, the PortAudio copy built by CMake has no ALSA support and the app will not find audio devices.

## Useful build options

- `-DGAT_FETCH_PORTAUDIO=ON` always builds PortAudio from source instead of using a system copy.
- `-DGAT_LTO=OFF` disables link-time optimization, which is enabled for release builds by default.
- `-DGAT_STATIC_CRT=OFF` links the MSVC runtime dynamically instead of statically; the Windows executable then needs the Visual C++ Redistributable.
- On x86 Linux, `-DCMAKE_C_FLAGS="-march=native"` can improve RNNoise performance and removes the “Only SSE and SSE2 are available” warning.

See [Development](development.md) for the test workflow.
