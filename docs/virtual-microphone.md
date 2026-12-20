# Setting up the virtual microphone

Gimmick Audio Tool plays the cleaned audio into the output end of a virtual audio cable. Other applications use the matching input end as their microphone. Usually you can leave the app's output on *Auto (virtual microphone)*.

| OS | What *Auto* uses | Select in other apps |
| --- | --- | --- |
| Windows | VB-Cable, if installed | **CABLE Output (VB-Audio Virtual Cable)** |
| macOS | BlackHole, if installed | **BlackHole 2ch** |
| Linux | A virtual microphone created by the app | **Gimmick Audio Tool Microphone** |

## Windows: VB-Cable

1. Download and install [VB-Audio Virtual Cable](https://vb-audio.com/Cable/), then restart Windows.
2. Start `GimmickAudioTool`, pick your microphone and press **Start microphone**.
3. In the other app, select **CABLE Output (VB-Audio Virtual Cable)** as the microphone.

The cable can appear once per Windows audio host API. If you choose it yourself, the MME or WASAPI entries usually work best; the WDM-KS entry can open without carrying audio.

If a device is greyed out with “no 48 kHz”, open Windows Sound settings > device Properties > Advanced and choose **16 bit, 48000 Hz**. Check the microphone and both VB-Cable devices.

## macOS: BlackHole

1. Install [BlackHole](https://existential.audio/blackhole/) — the 2-channel version is enough:

   ```sh
   brew install --cask blackhole-2ch
   ```

2. Restart your Mac so Core Audio loads the driver.
3. Start `GimmickAudioTool` and press **Start microphone**.
4. In the other app, select **BlackHole 2ch** as the microphone.

If BlackHole does not work, open *Audio MIDI Setup* and make sure it is set to 48,000 Hz. VB-Cable for macOS is also recognized when installed.

## Linux: PulseAudio or PipeWire

On Linux, the app can create the virtual microphone itself. You need:

- PulseAudio or PipeWire's `pipewire-pulse`
- `pactl` (`pulseaudio-utils` on Debian/Ubuntu)
- the ALSA PulseAudio plugin (`libasound2-plugins`, or `alsa-plugins-pulseaudio` on Fedora/Arch)

Start `GimmickAudioTool` and press **Start microphone** with the output on *Auto*. Then select **Gimmick Audio Tool Microphone** in other apps.

Pressing **Stop** or closing the window removes the virtual microphone created by the app. If you create equivalent devices yourself in your audio configuration, the app uses them and leaves them in place.

### Advanced Linux notes

By default, the app records from whichever source was the default before the virtual microphone appeared, so it does not record itself. To use another source, find its name with `pactl list short sources` and start the app with:

```sh
PULSE_SOURCE=<source-name> GimmickAudioTool
```

If the app is killed, its virtual devices can remain behind. Starting it again normally replaces them. To remove them manually, list the relevant module IDs and unload only those IDs:

```sh
LC_ALL=C pactl list modules | grep -B4 -E 'sink_name=gat_sink|source_name=gat_mic'
pactl unload-module <id>
```

To keep the microphone available while the app is not running, add it to `~/.config/pulse/default.pa` (or the equivalent `pipewire-pulse` configuration):

```
load-module module-null-sink sink_name=gat_sink rate=48000 channels=1
load-module module-remap-source master=gat_sink.monitor source_name=gat_mic source_properties='device.description="Gimmick Audio Tool Microphone"'
```
