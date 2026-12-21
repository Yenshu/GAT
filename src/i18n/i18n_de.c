#include "i18n.h"

const char *const i18n_strings_de[STR_COUNT] = {
    [STR_OUT_OF_MEMORY] = "Nicht genügend Speicher.",
    [STR_STREAM_STOPPED] = "Ein Audiostream wurde unerwartet beendet.",

    [STR_USAGE] = "Aufruf: GimmickAudioTool [--help] [--version]",

    [STR_ERR_INVALID_IN_IDX] = "Ungültiger Eingabegeräteindex %d.",
    [STR_ERR_INVALID_OUT_IDX] = "Ungültiger Ausgabegeräteindex %d.",
    [STR_ERR_NO_IN_CH] = "Gerät %d (%s) hat keine Eingangskanäle.",
    [STR_ERR_NO_OUT_CH] = "Gerät %d (%s) hat keine Ausgangskanäle.",
    [STR_ERR_NO_48K_IN] =
        "Gerät %d (%s) unterstützt keinen 48-kHz-Mono-16-Bit-Eingang.\n"
        "Wähle ein anderes Gerät/eine andere Host-API oder stelle das Gerät\n"
        "in den Betriebssystemeinstellungen auf 48 kHz.",
    [STR_ERR_NO_48K_OUT] =
        "Gerät %d (%s) unterstützt keinen 48-kHz-Mono-16-Bit-Ausgang.\n"
        "Wähle ein anderes Gerät/eine andere Host-API oder stelle das Gerät\n"
        "in den Betriebssystemeinstellungen auf 48 kHz.",
    [STR_LOG_VMIC_REMOVE] =
        "Das virtuelle Mikrofon konnte nicht entfernt werden (siehe pactl list short modules).\n",
    [STR_LOG_VMIC_CREATE] = "Das virtuelle Mikrofon konnte nicht mit pactl erstellt werden.\n",
    [STR_LOG_VMIC_ONLY] =
        "\"%s\" ist das einzige Mikrofon; setze PULSE_SOURCE auf ein echtes.\n",
    [STR_LOG_VMIC_NO_PULSE] =
        "\"%s\" wurde erstellt, aber PortAudio hat kein ALSA-\"pulse\"-Gerät,\n"
        "um hinein abzuspielen; installiere das ALSA-PulseAudio-Plugin\n"
        "(libasound2-plugins oder alsa-plugins-pulseaudio).\n",
    [STR_CABLE_INTRO] =
        "Kein virtuelles Mikrofon gefunden; andere Apps können das gefilterte\n"
        "Audio nicht verwenden.",
#if defined(_WIN32)
    [STR_CABLE_OS] =
        "Installiere VB-Audio Virtual Cable (https://vb-audio.com/Cable/),\n"
        "starte den PC neu und öffne die App erneut.",
#elif defined(__APPLE__)
    [STR_CABLE_OS] =
        "Installiere BlackHole (brew install --cask blackhole-2ch), starte den Mac\n"
        "neu und öffne die App erneut.",
#else
    [STR_CABLE_OS] =
        "Starte PulseAudio oder PipeWire (mit pipewire-pulse und pactl) und\n"
        "klicke erneut auf \"Mikrofon starten\".",
#endif
    [STR_CABLE_ALT] =
        "Oder wähle unten ein Ausgabegerät, um dich selbst zu hören.",
    [STR_ERR_PA_INIT] = "Pa_Initialize fehlgeschlagen: %s",
    [STR_ERR_NO_INIT] = "PortAudio ist nicht initialisiert.",
    [STR_ERR_DENOISER] = "Rauschunterdrückung konnte nicht initialisiert werden.",
    [STR_ERR_OPEN_IN] = "Eingabegerät %d konnte nicht geöffnet werden: %s",
    [STR_ERR_OPEN_OUT] = "Ausgabegerät %d konnte nicht geöffnet werden: %s",
    [STR_ERR_START_CAP] = "Aufnahme konnte nicht gestartet werden: %s",
    [STR_ERR_START_PLAY] = "Wiedergabe konnte nicht gestartet werden: %s",

    [STR_AUTO_OUTPUT] = "Automatisch (virtuelles Mikrofon)",
    [STR_NO_MICROPHONE] = "(kein Mikrofon)",
    [STR_MIC_LABEL] = "Mikrofon",
    [STR_OUTPUT_LABEL] = "Ausgabe",
    [STR_LANGUAGE] = "Sprache",
    [STR_START] = "Mikrofon starten",
    [STR_STOP] = "Mikrofon stoppen",
    [STR_PICK_MIC] = "Wähle ein Mikrofon, um zu starten.",
    [STR_STOPPED] = "Gestoppt.",
    [STR_VAD] = "Sprachaktivität",
    [STR_NO_DEVICES] = "Keine Audiogeräte gefunden.",
    [STR_STREAMING_GUI] = "Übertrage \"%s\" an \"%s\".",
    [STR_NO_48K_TAG] = " - kein 48 kHz",
    [STR_WINDOW_TITLE] = "Gimmick Audio Tool",
    [STR_NO_DISPLAY] = "Gimmick Audio Tool kann kein Fenster öffnen (keine Anzeige).",
    [STR_NO_GL] = "Gimmick Audio Tool kann kein OpenGL-Fenster erstellen.",
    [STR_LICENSES] = "Lizenzen",
    [STR_LICENSE_MISSING] = "Datei \"%s\" nicht gefunden; Lizenz online lesen:",
    [STR_MINIMIZE_TO_TRAY] = "In den Infobereich minimieren",
    [STR_QUIT] = "Beenden",
    [STR_SETTINGS] = "Einstellungen",
    [STR_START_ON_BOOT] = "Beim Anmelden starten",
    [STR_ALREADY_RUNNING] = "Gimmick Audio Tool läuft bereits.",
    [STR_NOISE_FILTER] = "Rauschunterdrückung",
    [STR_AUTO_START_FILTER] = "Mikrofon beim Programmstart starten",
    [STR_SELECT_MIC_GUI] = "Wähle \"%s\" als Mikrofon in anderen Apps.",
    [STR_OUTPUT_UNAVAILABLE_TAG] = "%s (nicht verfügbar)",
    [STR_ERR_OUTPUT_UNAVAILABLE] =
        "Ausgabe \"%s\" ist nicht verfügbar. Wähle Auto oder eine andere Ausgabe.",
    [STR_ERR_OPEN_BROWSER] = "Es konnte kein Webbrowser geöffnet werden.",
    [STR_TIP_COPY_RELEASE] = "Link zur neuesten Version kopieren",
    [STR_TIP_NOISE_FILTER] =
        "Dieser Schalter wählt gefiltertes Audio\noder das unveränderte Mikrofonsignal.",
};
