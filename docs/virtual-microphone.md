# Setting up the virtual microphone

The tool plays the denoised audio into an output device (the "speaker" end of a virtual cable). Other apps then record from the matching input device (the "microphone" end). With the output set to *Auto (virtual microphone)*, the tool finds or creates this pair itself when you press **Start microphone**:

| OS | What the tool does | Microphone to select in other apps |
| --- | --- | --- |
| Linux | Creates it with `pactl` on start, removes it on exit | **Gimmick Audio Tool Microphone** |
| Windows | Uses VB-Cable (`CABLE Input`) if it is installed | **CABLE Output (VB-Audio Virtual Cable)** |
| macOS | Uses BlackHole (or VB-Cable) if it is installed | **BlackHole 2ch** (or **VB-Cable**) |

## Windows: VB-Cable

1. Download and install [VB-Audio Virtual Cable](https://vb-audio.com/Cable/), then reboot.
2. Run `GimmickAudioTool`, pick your mic and press **Start microphone** with the output on *Auto (virtual microphone)*. It finds **CABLE Input (VB-Audio Virtual Cable)** and plays into it.
3. In Discord, Zoom or another app, select **CABLE Output (VB-Audio Virtual Cable)** as the microphone.

To choose the cable entry yourself (one appears per host API; MME or WASAPI usually work best, WDM-KS carries no audio), pick it in the output combo instead of *Auto*.

If a device is greyed out (" - no 48 kHz"), open Sound settings > device Properties > Advanced and set it to *16 bit, 48000 Hz*. Do this for the mic and for both CABLE devices.

## macOS: BlackHole

1. Install [BlackHole](https://existential.audio/blackhole/) (2ch is enough) with `brew install --cask blackhole-2ch`, then restart your Mac so Core Audio loads the driver.
2. Run `GimmickAudioTool` and press **Start microphone** with the output on *Auto*. It finds **BlackHole 2ch** and plays into it.
3. In the other app, select **BlackHole 2ch** as the microphone.

If needed, set BlackHole to 48,000 Hz in *Audio MIDI Setup*.

## Linux: PulseAudio / PipeWire (pipewire-pulse)

Run `GimmickAudioTool` and press **Start microphone** with the output on *Auto*. When PulseAudio or PipeWire's `pipewire-pulse` is running and `pactl` is installed (`pulseaudio-utils` on Debian/Ubuntu), the tool:

1. Loads a null sink `gat_sink` and a source `gat_mic` remapped from its monitor, named **Gimmick Audio Tool Microphone**. Its modules carry the owning process ID. If untagged devices with these names already exist (for example, from your own config), it uses them and leaves them in place; tagged leftovers from an earlier run are replaced.
2. Plays into the sink through ALSA's `pulse` device (`PULSE_SINK=gat_sink`). This device comes from the ALSA PulseAudio plugin (`libasound2-plugins`, or `alsa-plugins-pulseaudio` on Fedora/Arch).
3. Records your mic through the default source as it was before the new mic appeared, so it never records itself. Set `PULSE_SOURCE=<source name>` to record another mic (`pactl list short sources` lists them).
4. Unloads the modules it loaded when you press **Stop** or close the window.

Then select **Gimmick Audio Tool Microphone** as the input device in other apps. If the tool is killed, the devices stay until the next run, which recognizes their owner tag and replaces them. To remove them manually, list their exact module IDs and unload only those IDs:

```
LC_ALL=C pactl list modules | grep -B4 -E 'sink_name=gat_sink|source_name=gat_mic'
pactl unload-module <id>
```

To keep the microphone after the tool exits (so apps don't lose it between runs), add these lines to `~/.config/pulse/default.pa`, or use an equivalent `pipewire-pulse.conf.d` snippet on PipeWire:

```
load-module module-null-sink sink_name=gat_sink rate=48000 channels=1
load-module module-remap-source master=gat_sink.monitor source_name=gat_mic source_properties='device.description="Gimmick Audio Tool Microphone"'
```
