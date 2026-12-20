# Gimmick Audio Tool

[![Latest release](https://img.shields.io/github/v/release/Yenshu/GAT)](https://github.com/Yenshu/GAT/releases/latest)
[![Windows x64](https://img.shields.io/badge/Windows-x64-blue)](https://github.com/Yenshu/GAT/releases/latest)
[![macOS universal](https://img.shields.io/badge/macOS-universal-blue)](https://github.com/Yenshu/GAT/releases/latest)
[![Linux x86_64](https://img.shields.io/badge/Linux-x86__64-blue)](https://github.com/Yenshu/GAT/releases/latest)
[![License: 0BSD](https://img.shields.io/badge/license-0BSD-green.svg)](LICENSE)

Real-time microphone noise suppression powered by [RNNoise](https://github.com/xiph/rnnoise). The cleaned audio is played into a virtual microphone that Discord, Zoom, OBS and other apps can select as their input.

## Get started

1. Download the latest [release](../../releases), or [build from source](docs/building.md).
2. Set up the virtual microphone:
   - **Windows:** install [VB-Cable](https://vb-audio.com/Cable/)
   - **macOS:** install [BlackHole](https://existential.audio/blackhole/)
   - **Linux:** nothing extra; the app creates the microphone on PulseAudio/PipeWire
3. Run `GimmickAudioTool`, pick your microphone, leave the output on *Auto (virtual microphone)* and press **Start**.
4. Select the virtual microphone in your other app:
   - Windows: **CABLE Output (VB-Audio Virtual Cable)**
   - macOS: **BlackHole 2ch**
   - Linux: **Gimmick Audio Tool Microphone**

Detailed setup: [Virtual microphone guide](docs/virtual-microphone.md).

## Documentation

- [Usage, languages and settings](docs/usage.md)
- [Building from source](docs/building.md)
- [Troubleshooting](docs/troubleshooting.md)
- [Development](docs/development.md)

## License

0BSD — see [LICENSE](LICENSE). Third-party license texts are in [`third_party/licenses/`](third_party/licenses/) and are also available in the app's Licenses popup.
