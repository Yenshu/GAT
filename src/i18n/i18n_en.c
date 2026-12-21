#include "i18n.h"

/* English: the fallback column; every cell must be non-NULL. */
const char *const i18n_strings_en[STR_COUNT] = {
    [STR_OUT_OF_MEMORY] = "Out of memory.",
    [STR_STREAM_STOPPED] = "An audio stream stopped unexpectedly.",

    [STR_USAGE] = "Usage: GimmickAudioTool [--help] [--version]",

    [STR_ERR_INVALID_IN_IDX] = "Invalid input device index %d.",
    [STR_ERR_INVALID_OUT_IDX] = "Invalid output device index %d.",
    [STR_ERR_NO_IN_CH] = "Device %d (%s) has no input channels.",
    [STR_ERR_NO_OUT_CH] = "Device %d (%s) has no output channels.",
    [STR_ERR_NO_48K_IN] =
        "Device %d (%s) does not support 48 kHz mono 16-bit input.\n"
        "Pick another device/host API, or set the device to 48 kHz in your OS settings.",
    [STR_ERR_NO_48K_OUT] =
        "Device %d (%s) does not support 48 kHz mono 16-bit output.\n"
        "Pick another device/host API, or set the device to 48 kHz in your OS settings.",
    [STR_LOG_VMIC_REMOVE] =
        "Failed to remove the virtual microphone (see pactl list short modules).\n",
    [STR_LOG_VMIC_CREATE] = "Failed to create the virtual microphone with pactl.\n",
    [STR_LOG_VMIC_ONLY] = "\"%s\" is the only microphone; set PULSE_SOURCE to a real one.\n",
    [STR_LOG_VMIC_NO_PULSE] =
        "Created \"%s\", but PortAudio has no ALSA \"pulse\" device to play\n"
        "into it; install the ALSA PulseAudio plugin (libasound2-plugins or\n"
        "alsa-plugins-pulseaudio).\n",
    [STR_CABLE_INTRO] =
        "No virtual microphone found, so other apps can't use the denoised audio.",
#if defined(_WIN32)
    [STR_CABLE_OS] =
        "Install VB-Audio Virtual Cable (https://vb-audio.com/Cable/),\n"
        "restart your PC and reopen the app.",
#elif defined(__APPLE__)
    [STR_CABLE_OS] =
        "Install BlackHole (brew install --cask blackhole-2ch), restart your Mac\n"
        "and reopen the app.",
#else
    [STR_CABLE_OS] =
        "Start PulseAudio or PipeWire (with pipewire-pulse and pactl),\n"
        "then press Start microphone again.",
#endif
    [STR_CABLE_ALT] =
        "Or pick an output device below to listen to yourself instead.",
    [STR_ERR_PA_INIT] = "Pa_Initialize failed: %s",
    [STR_ERR_NO_INIT] = "PortAudio is not initialized.",
    [STR_ERR_DENOISER] = "Failed to initialize noise suppression.",
    [STR_ERR_OPEN_IN] = "Failed to open input device %d: %s",
    [STR_ERR_OPEN_OUT] = "Failed to open output device %d: %s",
    [STR_ERR_START_CAP] = "Failed to start capture: %s",
    [STR_ERR_START_PLAY] = "Failed to start playback: %s",

    [STR_AUTO_OUTPUT] = "Auto (virtual microphone)",
    [STR_NO_MICROPHONE] = "(no microphone)",
    [STR_MIC_LABEL] = "Microphone",
    [STR_OUTPUT_LABEL] = "Output",
    [STR_LANGUAGE] = "Language",
    [STR_START] = "Start microphone",
    [STR_STOP] = "Stop microphone",
    [STR_PICK_MIC] = "Pick a microphone to start.",
    [STR_STOPPED] = "Stopped.",
    [STR_VAD] = "Voice activity",
    [STR_NO_DEVICES] = "No audio devices found.",
    [STR_STREAMING_GUI] = "Streaming \"%s\" to \"%s\".",
    [STR_NO_48K_TAG] = " - no 48 kHz",
    [STR_WINDOW_TITLE] = "Gimmick Audio Tool",
    [STR_NO_DISPLAY] = "Gimmick Audio Tool can't open a window (no display).",
    [STR_NO_GL] = "Gimmick Audio Tool can't create an OpenGL window.",
    [STR_LICENSES] = "Licenses",
    [STR_LICENSE_MISSING] = "File \"%s\" not found; read the license online:",
    [STR_MINIMIZE_TO_TRAY] = "Minimize to tray",
    [STR_QUIT] = "Quit",
    [STR_SETTINGS] = "Settings",
    [STR_START_ON_BOOT] = "Start on boot",
    [STR_ALREADY_RUNNING] = "Gimmick Audio Tool is already running.",
    [STR_NOISE_FILTER] = "Noise suppression",
    [STR_AUTO_START_FILTER] = "Start microphone on launch",
    [STR_SELECT_MIC_GUI] = "Select \"%s\" as the microphone in other apps.",
    [STR_OUTPUT_UNAVAILABLE_TAG] = "%s (unavailable)",
    [STR_ERR_OUTPUT_UNAVAILABLE] =
        "Output \"%s\" is unavailable. Pick Auto or another output.",
    [STR_ERR_OPEN_BROWSER] = "Could not open a web browser.",
    [STR_TIP_COPY_RELEASE] = "Copy link to the latest release",
    [STR_TIP_NOISE_FILTER] =
        "This switch selects filtered audio\nor raw microphone passthrough.",
};
