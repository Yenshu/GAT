#include "i18n.h"

const char *const i18n_strings_es[STR_COUNT] = {
    [STR_OUT_OF_MEMORY] = "Memoria insuficiente.",
    [STR_STREAM_STOPPED] = "Un flujo de audio se detuvo inesperadamente.",

    [STR_USAGE] = "Uso: GimmickAudioTool [--help] [--version]",

    [STR_ERR_INVALID_IN_IDX] = "Índice de dispositivo de entrada no válido: %d.",
    [STR_ERR_INVALID_OUT_IDX] = "Índice de dispositivo de salida no válido: %d.",
    [STR_ERR_NO_IN_CH] = "El dispositivo %d (%s) no tiene canales de entrada.",
    [STR_ERR_NO_OUT_CH] = "El dispositivo %d (%s) no tiene canales de salida.",
    [STR_ERR_NO_48K_IN] =
        "El dispositivo %d (%s) no admite entrada mono de 16 bits a 48 kHz.\n"
        "Elige otro dispositivo/API host o configúralo a 48 kHz en los ajustes\n"
        "del sistema.",
    [STR_ERR_NO_48K_OUT] =
        "El dispositivo %d (%s) no admite salida mono de 16 bits a 48 kHz.\n"
        "Elige otro dispositivo/API host o configúralo a 48 kHz en los ajustes\n"
        "del sistema.",
    [STR_LOG_VMIC_REMOVE] =
        "No se pudo eliminar el micrófono virtual (véase pactl list short modules).\n",
    [STR_LOG_VMIC_CREATE] = "No se pudo crear el micrófono virtual con pactl.\n",
    [STR_LOG_VMIC_ONLY] = "«%s» es el único micrófono; define PULSE_SOURCE en uno real.\n",
    [STR_LOG_VMIC_NO_PULSE] =
        "Se creó «%s», pero PortAudio no tiene un dispositivo ALSA «pulse»\n"
        "para reproducir en él; instala el plugin ALSA PulseAudio\n"
        "(libasound2-plugins o alsa-plugins-pulseaudio).\n",
    [STR_CABLE_INTRO] =
        "No se encontró un micrófono virtual; otras aplicaciones no pueden\n"
        "usar el audio filtrado.",
#if defined(_WIN32)
    [STR_CABLE_OS] =
        "Instala VB-Audio Virtual Cable (https://vb-audio.com/Cable/),\n"
        "reinicia el PC y vuelve a abrir la aplicación.",
#elif defined(__APPLE__)
    [STR_CABLE_OS] =
        "Instala BlackHole (brew install --cask blackhole-2ch), reinicia el Mac\n"
        "y vuelve a abrir la aplicación.",
#else
    [STR_CABLE_OS] =
        "Inicia PulseAudio o PipeWire (con pipewire-pulse y pactl) y\n"
        "vuelve a pulsar «Iniciar el micrófono».",
#endif
    [STR_CABLE_ALT] =
        "O elige un dispositivo de salida abajo para escucharte.",
    [STR_ERR_PA_INIT] = "Pa_Initialize falló: %s",
    [STR_ERR_NO_INIT] = "PortAudio no está inicializado.",
    [STR_ERR_DENOISER] = "No se pudo inicializar la supresión de ruido.",
    [STR_ERR_OPEN_IN] = "No se pudo abrir el dispositivo de entrada %d: %s",
    [STR_ERR_OPEN_OUT] = "No se pudo abrir el dispositivo de salida %d: %s",
    [STR_ERR_START_CAP] = "No se pudo iniciar la captura: %s",
    [STR_ERR_START_PLAY] = "No se pudo iniciar la reproducción: %s",

    [STR_AUTO_OUTPUT] = "Auto (micrófono virtual)",
    [STR_NO_MICROPHONE] = "(sin micrófono)",
    [STR_MIC_LABEL] = "Micrófono",
    [STR_OUTPUT_LABEL] = "Salida",
    [STR_LANGUAGE] = "Idioma",
    [STR_START] = "Iniciar el micrófono",
    [STR_STOP] = "Detener el micrófono",
    [STR_PICK_MIC] = "Elige un micrófono para empezar.",
    [STR_STOPPED] = "Detenido.",
    [STR_VAD] = "Actividad de voz",
    [STR_NO_DEVICES] = "No se encontraron dispositivos de audio.",
    [STR_STREAMING_GUI] = "Transmitiendo \"%s\" a \"%s\".",
    [STR_NO_48K_TAG] = " - sin 48 kHz",
    [STR_WINDOW_TITLE] = "Gimmick Audio Tool",
    [STR_NO_DISPLAY] = "Gimmick Audio Tool no puede abrir una ventana (sin pantalla).",
    [STR_NO_GL] = "Gimmick Audio Tool no puede crear una ventana OpenGL.",
    [STR_LICENSES] = "Licencias",
    [STR_LICENSE_MISSING] = "Archivo \"%s\" no encontrado; licencia en línea:",
    [STR_MINIMIZE_TO_TRAY] = "Minimizar a la bandeja",
    [STR_QUIT] = "Salir",
    [STR_SETTINGS] = "Configuración",
    [STR_START_ON_BOOT] = "Iniciar con el sistema",
    [STR_ALREADY_RUNNING] = "Gimmick Audio Tool ya está en ejecución.",
    [STR_NOISE_FILTER] = "Supresión de ruido",
    [STR_AUTO_START_FILTER] = "Iniciar el micrófono al abrir",
    [STR_SELECT_MIC_GUI] = "Selecciona «%s» como micrófono en otras aplicaciones.",
    [STR_OUTPUT_UNAVAILABLE_TAG] = "%s (no disponible)",
    [STR_ERR_OUTPUT_UNAVAILABLE] =
        "La salida \"%s\" no está disponible. Elige Auto u otra salida.",
    [STR_ERR_OPEN_BROWSER] = "No se pudo abrir un navegador web.",
    [STR_TIP_COPY_RELEASE] = "Copiar el enlace de la última versión",
    [STR_TIP_NOISE_FILTER] =
        "Este interruptor elige el audio filtrado\no la señal original del micrófono.",
};
