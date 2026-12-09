#include "i18n.h"

const char *const i18n_strings_pt[STR_COUNT] = {
    [STR_OUT_OF_MEMORY] = "Memória insuficiente.",
    [STR_STREAM_STOPPED] = "Um fluxo de áudio parou inesperadamente.",

    [STR_USAGE] = "Uso: GimmickAudioTool [--help] [--version]",

    [STR_ERR_INVALID_IN_IDX] = "Índice de dispositivo de entrada inválido: %d.",
    [STR_ERR_INVALID_OUT_IDX] = "Índice de dispositivo de saída inválido: %d.",
    [STR_ERR_NO_IN_CH] = "O dispositivo %d (%s) não tem canais de entrada.",
    [STR_ERR_NO_OUT_CH] = "O dispositivo %d (%s) não tem canais de saída.",
    [STR_ERR_NO_48K_IN] =
        "O dispositivo %d (%s) não suporta entrada mono de 16 bits a 48 kHz.\n"
        "Escolha outro dispositivo/API host ou configure-o para 48 kHz nas\n"
        "definições do sistema.",
    [STR_ERR_NO_48K_OUT] =
        "O dispositivo %d (%s) não suporta saída mono de 16 bits a 48 kHz.\n"
        "Escolha outro dispositivo/API host ou configure-o para 48 kHz nas\n"
        "definições do sistema.",
    [STR_LOG_VMIC_REMOVE] =
        "Falha ao remover o microfone virtual (ver pactl list short modules).\n",
    [STR_LOG_VMIC_CREATE] = "Falha ao criar o microfone virtual com pactl.\n",
    [STR_LOG_VMIC_ONLY] = "\"%s\" é o único microfone; defina PULSE_SOURCE para um real.\n",
    [STR_LOG_VMIC_NO_PULSE] =
        "\"%s\" foi criado, mas o PortAudio não tem um dispositivo ALSA \"pulse\"\n"
        "para reproduzir nele; instale o plugin ALSA PulseAudio\n"
        "(libasound2-plugins ou alsa-plugins-pulseaudio).\n",
    [STR_CABLE_INTRO] =
        "Nenhum microfone virtual encontrado; outras aplicações não podem\n"
        "usar o áudio filtrado.",
#if defined(_WIN32)
    [STR_CABLE_OS] =
        "Instale o VB-Audio Virtual Cable (https://vb-audio.com/Cable/),\n"
        "reinicie e tente novamente.",
#elif defined(__APPLE__)
    [STR_CABLE_OS] =
        "Instale o BlackHole (brew install --cask blackhole-2ch), reinicie\n"
        "e tente novamente.",
#else
    [STR_CABLE_OS] =
        "Inicie o PulseAudio ou PipeWire (com pipewire-pulse e pactl) e tente\n"
        "novamente.",
#endif
    [STR_CABLE_ALT] =
        "Ou escolha um dispositivo de saída abaixo; um altifalante apenas\n"
        "reproduz o áudio para si.",
    [STR_ERR_PA_INIT] = "Falha em Pa_Initialize: %s",
    [STR_ERR_NO_INIT] = "O PortAudio não está inicializado.",
    [STR_ERR_DENOISER] = "Falha ao inicializar a supressão de ruído.",
    [STR_ERR_OPEN_IN] = "Falha ao abrir o dispositivo de entrada %d: %s",
    [STR_ERR_OPEN_OUT] = "Falha ao abrir o dispositivo de saída %d: %s",
    [STR_ERR_START_CAP] = "Falha ao iniciar a captura: %s",
    [STR_ERR_START_PLAY] = "Falha ao iniciar a reprodução: %s",

    [STR_AUTO_OUTPUT] = "Auto (microfone virtual)",
    [STR_NO_MICROPHONE] = "(sem microfone)",
    [STR_MIC_LABEL] = "Microfone",
    [STR_OUTPUT_LABEL] = "Saída",
    [STR_LANGUAGE] = "Idioma",
    [STR_START] = "Iniciar",
    [STR_STOP] = "Parar",
    [STR_PICK_MIC] = "Escolha primeiro um microfone.",
    [STR_STOPPED] = "Parado.",
    [STR_VAD] = "VAD %.2f",
    [STR_STATS_GUI] = "em buffer %lu\nsubfluxo %lu\ndescartado %lu\ntransbordo %lu",
    [STR_DEV_COUNT] = "Dispositivos de áudio encontrados: %d",
    [STR_NO_DEVICES] = "Nenhum dispositivo de áudio encontrado.",
    [STR_STREAMING_GUI] = "A transmitir \"%s\" -> \"%s\".",
    [STR_NO_48K_TAG] = " - sem 48 kHz",
    [STR_WINDOW_TITLE] = "Gimmick Audio Tool",
    [STR_NO_DISPLAY] = "O Gimmick Audio Tool não consegue abrir uma janela (sem ecrã).",
    [STR_NO_GL] = "O Gimmick Audio Tool não consegue criar uma janela OpenGL.",
    [STR_LICENSES] = "Licenças",
    [STR_LICENSE_MISSING] = "Ficheiro \"%s\" não encontrado; licença online:",
    [STR_MINIMIZE_TO_TRAY] = "Minimizar para a bandeja",
    [STR_QUIT] = "Sair",
    [STR_SETTINGS] = "Configurações",
    [STR_START_ON_BOOT] = "Iniciar com o sistema",
    [STR_ALREADY_RUNNING] = "Gimmick Audio Tool já está em execução.",
    [STR_NOISE_FILTER] = "Filtro de ruído",
    [STR_AUTO_START_FILTER] = "Iniciar o filtro ao abrir",
    [STR_SELECT_MIC_GUI] = "Selecione \"%s\" como microfone nas outras aplicações.",
    [STR_OUTPUT_UNAVAILABLE_TAG] = "%s (indisponível)",
    [STR_ERR_OUTPUT_UNAVAILABLE] =
        "A saída \"%s\" está indisponível. Escolha Auto ou outra saída.",
    [STR_ERR_OPEN_BROWSER] = "Não foi possível abrir um navegador web.",
};
