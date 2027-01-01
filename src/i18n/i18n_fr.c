#include "i18n.h"

const char *const i18n_strings_fr[STR_COUNT] = {
    [STR_OUT_OF_MEMORY] = "Mémoire insuffisante.",
    [STR_STREAM_STOPPED] = "Un flux audio s'est arrêté inopinément.",

    [STR_USAGE] = "Utilisation : GimmickAudioTool [--help] [--version]",

    [STR_ERR_INVALID_IN_IDX] = "Index de périphérique d'entrée invalide : %d.",
    [STR_ERR_INVALID_OUT_IDX] = "Index de périphérique de sortie invalide : %d.",
    [STR_ERR_NO_IN_CH] = "Le périphérique %d (%s) n'a pas de canaux d'entrée.",
    [STR_ERR_NO_OUT_CH] = "Le périphérique %d (%s) n'a pas de canaux de sortie.",
    [STR_ERR_NO_48K_IN] =
        "Le périphérique %d (%s) ne prend pas en charge l'entrée 48 kHz mono\n"
        "16 bits. Choisissez un autre périphérique/API hôte ou réglez-le sur\n"
        "48 kHz dans les paramètres du système.",
    [STR_ERR_NO_48K_OUT] =
        "Le périphérique %d (%s) ne prend pas en charge la sortie 48 kHz mono\n"
        "16 bits. Choisissez un autre périphérique/API hôte ou réglez-le sur\n"
        "48 kHz dans les paramètres du système.",
    [STR_LOG_VMIC_REMOVE] =
        "Échec de la suppression du microphone virtuel (voir pactl list short modules).\n",
    [STR_LOG_VMIC_CREATE] = "Échec de la création du microphone virtuel avec pactl.\n",
    [STR_LOG_VMIC_ONLY] =
        "« %s » est le seul microphone ; définissez PULSE_SOURCE sur un vrai.\n",
    [STR_LOG_VMIC_NO_PULSE] =
        "« %s » créé, mais PortAudio n'a pas de périphérique ALSA « pulse »\n"
        "pour y jouer ; installez le greffon ALSA PulseAudio\n"
        "(libasound2-plugins ou alsa-plugins-pulseaudio).\n",
    [STR_CABLE_INTRO] =
        "Aucun microphone virtuel trouvé : les autres applications ne peuvent\n"
        "pas utiliser l'audio débruité.",
#if defined(_WIN32)
    [STR_CABLE_OS] =
        "Installez VB-Audio Virtual Cable (https://vb-audio.com/Cable/),\n"
        "redémarrez le PC et rouvrez l'application.",
#elif defined(__APPLE__)
    [STR_CABLE_OS] =
        "Installez BlackHole (brew install --cask blackhole-2ch), redémarrez\n"
        "le Mac et rouvrez l'application.",
#else
    [STR_CABLE_OS] =
        "Démarrez PulseAudio ou PipeWire (avec pipewire-pulse et pactl),\n"
        "puis cliquez à nouveau sur « Démarrer le microphone ».",
#endif
    [STR_CABLE_ALT] =
        "Ou choisissez un périphérique de sortie ci-dessous pour vous écouter.",
    [STR_ERR_PA_INIT] = "Échec de Pa_Initialize : %s",
    [STR_ERR_NO_INIT] = "PortAudio n'est pas initialisé.",
    [STR_ERR_DENOISER] = "Échec de l'initialisation de la réduction de bruit.",
    [STR_ERR_OPEN_IN] = "Impossible d'ouvrir le périphérique d'entrée %d : %s",
    [STR_ERR_OPEN_OUT] = "Impossible d'ouvrir le périphérique de sortie %d : %s",
    [STR_ERR_START_CAP] = "Impossible de démarrer la capture : %s",
    [STR_ERR_START_PLAY] = "Impossible de démarrer la lecture : %s",

    [STR_AUTO_OUTPUT] = "Auto (microphone virtuel)",
    [STR_NO_MICROPHONE] = "(aucun microphone)",
    [STR_MIC_LABEL] = "Microphone",
    [STR_OUTPUT_LABEL] = "Sortie",
    [STR_LANGUAGE] = "Langue",
    [STR_START] = "Démarrer le microphone",
    [STR_STOP] = "Arrêter le microphone",
    [STR_PICK_MIC] = "Choisissez un microphone pour démarrer.",
    [STR_STOPPED] = "Arrêté.",
    [STR_VAD] = "Activité vocale",
    [STR_NO_DEVICES] = "Aucun périphérique audio trouvé.",
    [STR_STREAMING_GUI] = "Transmission de \"%s\" vers \"%s\".",
    [STR_NO_48K_TAG] = " - pas de 48 kHz",
    [STR_WINDOW_TITLE] = "Gimmick Audio Tool",
    [STR_NO_DISPLAY] = "Gimmick Audio Tool ne peut pas ouvrir de fenêtre (pas d'affichage).",
    [STR_NO_GL] = "Gimmick Audio Tool ne peut pas créer de fenêtre OpenGL.",
    [STR_LICENSES] = "Licences",
    [STR_LICENSE_MISSING] = "Fichier « %s » introuvable ; licence en ligne :",
    [STR_MINIMIZE_TO_TRAY] = "Réduire dans la zone de notification",
    [STR_QUIT] = "Quitter",
    [STR_SETTINGS] = "Paramètres",
    [STR_START_ON_BOOT] = "Lancer au démarrage",
    [STR_ALREADY_RUNNING] = "Gimmick Audio Tool est déjà en cours d'exécution.",
    [STR_NOISE_FILTER] = "Suppression du bruit",
    [STR_AUTO_START_FILTER] = "Démarrer le microphone à l'ouverture",
    [STR_SELECT_MIC_GUI] = "Sélectionnez « %s » comme microphone dans les autres applications.",
    [STR_OUTPUT_UNAVAILABLE_TAG] = "%s (indisponible)",
    [STR_ERR_OUTPUT_UNAVAILABLE] =
        "La sortie \"%s\" est indisponible. Choisissez Auto ou une autre sortie.",
    [STR_ERR_OPEN_BROWSER] = "Impossible d'ouvrir un navigateur web.",
    [STR_TIP_COPY_RELEASE] = "Copier le lien de la dernière version",
    [STR_TIP_NOISE_FILTER] =
        "Ce bouton choisit l'audio filtré\nou le signal brut du microphone.",
};
