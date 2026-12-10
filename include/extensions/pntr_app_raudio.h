/**
 * pntr_app_raudio: Sound with raudio, for platforms that don't have their own.
 *
 * raudio (https://github.com/raysan5/raudio) is raylib's audio module on its own. This defines
 * pntr_app's sound hooks with it, and compiles raudio.c in, so it needs to be on the include path.
 * Define PNTR_APP_RAUDIO_NO_IMPLEMENTATION if raudio.c is compiled elsewhere.
 *
 * Include it in a platform's implementation, which calls pntr_app_raudio_update() once a frame to
 * keep looping sounds playing. The minifb platform does this when PNTR_APP_RAUDIO is defined.
 */
#ifndef PNTR_APP_RAUDIO_H__
#define PNTR_APP_RAUDIO_H__

#ifndef PNTR_APP_RAUDIO_NO_IMPLEMENTATION
    #define RAUDIO_STANDALONE
    #define SUPPORT_MODULE_RAUDIO
    #define SUPPORT_FILEFORMAT_WAV
    #define SUPPORT_FILEFORMAT_OGG
    #include "raudio.c"
#else
    #include "raudio.h"
#endif

#ifndef PNTR_APP_RAUDIO_MAX_SOUNDS
/**
 * The most sounds that can be loaded at once.
 */
#define PNTR_APP_RAUDIO_MAX_SOUNDS 128
#endif

typedef struct pntr_sound_raudio {
    Sound sound;
    bool loop;
} pntr_sound_raudio;

/**
 * The loaded sounds, to keep the looping ones playing, and to unload what's left when closing.
 */
static pntr_sound_raudio* pntr_app_raudio_sounds[PNTR_APP_RAUDIO_MAX_SOUNDS];

/**
 * Restarts the looping sounds that have finished. Call it once a frame.
 */
static void pntr_app_raudio_update(void) {
    for (int i = 0; i < PNTR_APP_RAUDIO_MAX_SOUNDS; i++) {
        pntr_sound_raudio* audio = pntr_app_raudio_sounds[i];
        if (audio != NULL && audio->loop && !IsSoundPlaying(audio->sound)) {
            PlaySound(audio->sound);
        }
    }
}

#ifndef PNTR_APP_INIT_AUDIO
#define PNTR_APP_INIT_AUDIO pntr_app_raudio_init_audio
void pntr_app_raudio_init_audio(pntr_app* app) {
    (void)app;
    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
    }
}
#endif

#ifndef PNTR_APP_CLOSE_AUDIO
#define PNTR_APP_CLOSE_AUDIO pntr_app_raudio_close_audio
void pntr_app_raudio_close_audio(pntr_app* app) {
    (void)app;

    // Unload the sounds the application didn't.
    for (int i = 0; i < PNTR_APP_RAUDIO_MAX_SOUNDS; i++) {
        if (pntr_app_raudio_sounds[i] != NULL) {
            UnloadSound(pntr_app_raudio_sounds[i]->sound);
            pntr_unload_memory(pntr_app_raudio_sounds[i]);
            pntr_app_raudio_sounds[i] = NULL;
        }
    }

    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
}
#endif

#ifndef PNTR_APP_LOAD_SOUND_FROM_MEMORY
#define PNTR_APP_LOAD_SOUND_FROM_MEMORY pntr_app_raudio_load_sound_from_memory
pntr_sound* pntr_app_raudio_load_sound_from_memory(pntr_app_sound_type type, unsigned char* data, unsigned int dataSize) {
    if (data == NULL || dataSize <= 0) {
        pntr_unload_file(data);
        return NULL;
    }

    const char* fileExtension;
    switch (type) {
        case PNTR_APP_SOUND_TYPE_WAV:
            fileExtension = ".wav";
            break;
        case PNTR_APP_SOUND_TYPE_OGG:
            fileExtension = ".ogg";
            break;
        case PNTR_APP_SOUND_TYPE_UNKNOWN:
        default:
            pntr_unload_file(data);
            return pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
    }

    // Find a free slot for it first, so there's nothing to undo if there isn't one.
    int slot = -1;
    for (int i = 0; i < PNTR_APP_RAUDIO_MAX_SOUNDS; i++) {
        if (pntr_app_raudio_sounds[i] == NULL) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        pntr_unload_file(data);
        return NULL;
    }

    Wave wave = LoadWaveFromMemory(fileExtension, data, (int)dataSize);
    pntr_unload_file(data);
    if (!IsWaveReady(wave)) {
        return NULL;
    }

    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (!IsSoundReady(sound)) {
        return NULL;
    }

    pntr_sound_raudio* output = (pntr_sound_raudio*)pntr_load_memory(sizeof(pntr_sound_raudio));
    if (output == NULL) {
        UnloadSound(sound);
        return NULL;
    }
    output->sound = sound;
    output->loop = false;
    pntr_app_raudio_sounds[slot] = output;

    return (pntr_sound*)output;
}
#endif

#ifndef PNTR_APP_UNLOAD_SOUND
#define PNTR_APP_UNLOAD_SOUND pntr_app_raudio_unload_sound
void pntr_app_raudio_unload_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_raudio* audio = (pntr_sound_raudio*)sound;
    for (int i = 0; i < PNTR_APP_RAUDIO_MAX_SOUNDS; i++) {
        if (pntr_app_raudio_sounds[i] == audio) {
            pntr_app_raudio_sounds[i] = NULL;
            break;
        }
    }

    UnloadSound(audio->sound);
    pntr_unload_memory(audio);
}
#endif

#ifndef PNTR_APP_PLAY_SOUND
#define PNTR_APP_PLAY_SOUND pntr_app_raudio_play_sound
void pntr_app_raudio_play_sound(pntr_sound* sound, bool loop) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_raudio* audio = (pntr_sound_raudio*)sound;
    audio->loop = loop;
    PlaySound(audio->sound);
}
#endif

#ifndef PNTR_APP_STOP_SOUND
#define PNTR_APP_STOP_SOUND pntr_app_raudio_stop_sound
void pntr_app_raudio_stop_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_raudio* audio = (pntr_sound_raudio*)sound;
    audio->loop = false;
    StopSound(audio->sound);
}
#endif

#ifndef PNTR_APP_SOUND_PLAYING
#define PNTR_APP_SOUND_PLAYING pntr_app_raudio_sound_playing
bool pntr_app_raudio_sound_playing(pntr_sound* sound) {
    if (sound == NULL) {
        return false;
    }

    pntr_sound_raudio* audio = (pntr_sound_raudio*)sound;
    return IsSoundPlaying(audio->sound);
}
#endif

#ifndef PNTR_APP_SET_VOLUME
#define PNTR_APP_SET_VOLUME pntr_app_raudio_set_volume
void pntr_app_raudio_set_volume(pntr_sound* sound, float volume) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_raudio* audio = (pntr_sound_raudio*)sound;
    SetSoundVolume(audio->sound, volume);
}
#endif

#endif  // PNTR_APP_RAUDIO_H__
