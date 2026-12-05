# Troubleshooting

- **`Device N does not support 48 kHz mono 16-bit`**: choose the same device under another host API, or set the device to 48 kHz in your OS sound settings.
- **Underflow/dropped counters keep growing**: some underflows right after start are normal. Counters that keep rising mean the two devices' clocks drift apart or a device has very large buffers. Try other host APIs.
- **Windows: `Failed to open input device N: Unanticipated host error` (MME/DirectSound) or `Invalid device` (WASAPI)**: Windows is blocking microphone access. Turn on Settings > Privacy & security > Microphone > *Let desktop apps access your microphone*.
- **Linux: `Failed to create the virtual microphone with pactl`**: check that `pactl info` works (PulseAudio or `pipewire-pulse` is running).
- **Linux: many `ALSA lib ...` messages at startup**: ALSA prints these while PortAudio probes devices. They are harmless.
