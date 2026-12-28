#ifdef PNTR_APP_RAYLIB
#ifndef PNTR_APP_RAYLIB_H__
#define PNTR_APP_RAYLIB_H__

// Platform capabilities, reported by pntr_app_has_feature().
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD

#ifndef PNTR_APP_RAYLIB_H
#define PNTR_APP_RAYLIB_H "raylib.h"
#endif
#include PNTR_APP_RAYLIB_H

// pntr Configuration
// raylib has its own implementation of stb_image_resize, std_image, and stb_image_write, so use that instead of pntr's.
#ifndef PTNR_NO_STB_IMAGE_RESIZE_IMPLEMENTATION
    #define PTNR_NO_STB_IMAGE_RESIZE_IMPLEMENTATION
#endif  // PTNR_NO_STB_IMAGE_RESIZE_IMPLEMENTATION
#ifndef PNTR_NO_STB_IMAGE_IMPLEMENTATION
    #define PNTR_NO_STB_IMAGE_IMPLEMENTATION
#endif  // PNTR_NO_STB_IMAGE_IMPLEMENTATION
#ifndef PNTR_NO_STB_IMAGE_WRITE_IMPLEMENTATION
    #define PNTR_NO_STB_IMAGE_WRITE_IMPLEMENTATION
#endif  // PNTR_NO_STB_IMAGE_WRITE_IMPLEMENTATION

#ifndef PNTR_FREE
    #define PNTR_FREE MemFree
#endif

#ifndef PNTR_MALLOC
    #define PNTR_MALLOC MemAlloc
#endif

typedef struct pntr_sound_raylib {
    Sound sound;
    bool loop;
    struct pntr_app_raylib_platform* platform; // Where the sound is tracked.
} pntr_sound_raylib;

/**
 * Internal structure for a raw raylib audio stream.
 *
 * raylib's AudioStream is refilled one whole sub-buffer at a time, so samples wait in pending
 * until there's enough of them to fill the next one.
 *
 * @internal
 */
typedef struct pntr_audio_stream_raylib {
    AudioStream stream;
    int sampleRate;
    int channels;
    int subBufferFrames;
    int16_t* pending;
    int pendingFrames;
    int pendingCapacity;
    struct pntr_app_raylib_platform* platform; // Where the stream is tracked.
    struct pntr_audio_stream_raylib* next;
} pntr_audio_stream_raylib;

typedef struct pntr_app_raylib_platform {
    Texture screenTexture;
    pntr_sound_raylib** sounds;
    int soundCount;
    int soundCapacity;
    pntr_audio_stream_raylib* audioStreams;
} pntr_app_raylib_platform;

void pntr_app_raylib_set_icon(pntr_app* app, pntr_image* icon);

#endif  // PNTR_APP_RAYLIB_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_RAYLIB_IMPLEMENTATION_ONCE
#define PNTR_APP_RAYLIB_IMPLEMENTATION_ONCE

#include <string.h> // memmove

#ifndef PNTR_LOAD_FILE
    #define PNTR_LOAD_FILE pntr_app_raylib_load_file
    unsigned char* pntr_app_raylib_load_file(const char* fileName, unsigned int* bytesRead) {
        int dataSize = 0;
        unsigned char* output = LoadFileData(fileName, &dataSize);
        if (bytesRead != NULL) {
            *bytesRead = dataSize;
        }
        return output;
    }
#endif

#ifndef PNTR_SAVE_FILE
    #define PNTR_SAVE_FILE(fileName, data, bytesToWrite) SaveFileData(fileName, (void*)data, (int)bytesToWrite)
#endif

Image pntr_app_raylib_image(pntr_image* image);

#ifndef PNTR_LOAD_IMAGE_FROM_MEMORY
    pntr_image* pntr_app_raylib_load_image_from_memory(pntr_image_type type, const unsigned char *fileData, unsigned int dataSize) {
        if (fileData == NULL) {
            return NULL;
        }

        const char* fileType;
        switch (type) {
            case PNTR_IMAGE_TYPE_BMP:
                fileType = ".bmp";
                break;
            case PNTR_IMAGE_TYPE_JPG:
                fileType = ".jpg";
                break;
            case PNTR_IMAGE_TYPE_PNG:
                fileType = ".png";
                break;
            case PNTR_IMAGE_TYPE_UNKNOWN:
            default:
                pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
                return NULL;
        }

        Image image = LoadImageFromMemory(fileType, fileData, dataSize);
        if (!IsImageValid(image)) {
            return NULL;
        }

        // raylib may load images as RGB, grayscale, etc, so ensure it is RGBA.
        if (image.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }

        pntr_image* output = pntr_image_from_pixelformat(image.data, image.width, image.height, PNTR_PIXELFORMAT_RGBA8888);
        UnloadImage(image);
        return output;
    }
    #define PNTR_LOAD_IMAGE_FROM_MEMORY pntr_app_raylib_load_image_from_memory
#endif

#ifndef PNTR_SAVE_IMAGE_TO_MEMORY
    unsigned char* pntr_app_raylib_save_image_to_memory(pntr_image* image, pntr_image_type type, unsigned int* dataSize) {
        if (image == NULL) {
            return NULL;
        }
        const char* fileType;
        switch (type) {
            case PNTR_IMAGE_TYPE_BMP:
                pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
                return NULL;
            case PNTR_IMAGE_TYPE_JPG:
                pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
                return NULL;
            case PNTR_IMAGE_TYPE_PNG:
                fileType = ".png";
                break;
            case PNTR_IMAGE_TYPE_UNKNOWN:
            default:
                pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
                return NULL;
        }

        Image raylibImage = pntr_app_raylib_image(image);
        int fileSize;
        unsigned char* output = ExportImageToMemory(raylibImage, fileType, &fileSize);
        if (dataSize != NULL) {
            *dataSize = (unsigned int)fileSize;
        }
        return output;
    }
    #define PNTR_SAVE_IMAGE_TO_MEMORY pntr_app_raylib_save_image_to_memory
#endif

#ifndef PNTR_APP_LOG
    void pntr_app_raylib_log(pntr_app_log_type type, const char* message) {;
        switch (type) {
            case PNTR_APP_LOG_WARNING:  TraceLog(LOG_WARNING, message); break;
            case PNTR_APP_LOG_ERROR:    TraceLog(LOG_ERROR, message); break;
            case PNTR_APP_LOG_DEBUG:    TraceLog(LOG_DEBUG, message); break;
            case PNTR_APP_LOG_INFO:
            default:                    TraceLog(LOG_INFO, message);
            break;
        }
    }
    #define PNTR_APP_LOG pntr_app_raylib_log
#endif

Image pntr_app_raylib_image(pntr_image* image) {
    Image output = { 0 };
    if (image == NULL) {
        return output;
    }

    // Set up the raylib image to match the screen.
    output.data = image->data;
    output.width = image->width;
    output.height = image->height;
    output.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    output.mipmaps = 1;

    return output;
}

pntr_app_mouse_button pntr_app_raylib_mouse_button(int button) {
    switch (button) {
        case MOUSE_BUTTON_LEFT: return PNTR_APP_MOUSE_BUTTON_LEFT;
        case MOUSE_BUTTON_RIGHT: return PNTR_APP_MOUSE_BUTTON_RIGHT;
        case MOUSE_BUTTON_MIDDLE: return PNTR_APP_MOUSE_BUTTON_MIDDLE;
        case MOUSE_BUTTON_SIDE: return PNTR_APP_MOUSE_BUTTON_X1;
        case MOUSE_BUTTON_EXTRA: return PNTR_APP_MOUSE_BUTTON_X2;
        default: return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
    }
}

void pntr_app_raylib_destination_rect(pntr_app* app, Rectangle* outRect) {
    pntr_app_letterbox(app->screen->width, app->screen->height, GetScreenWidth(), GetScreenHeight(),
        &outRect->x, &outRect->y, &outRect->width, &outRect->height);
}

void pntr_app_raylib_fix_mouse_coordinates(pntr_app* app, pntr_app_event* event, Vector2* mouseDelta) {
    Rectangle dstRect = { 0 };
    pntr_app_raylib_destination_rect(app, &dstRect);

    if (!IsCursorHidden()) {
        event->mouseX = (float)GetMouseX();
        event->mouseY = (float)GetMouseY();
        pntr_app_unproject_mouse(app->screen->width, app->screen->height,
            dstRect.x, dstRect.y, dstRect.width, dstRect.height,
            &event->mouseX, &event->mouseY);
    }
    else if (dstRect.width > 0 && dstRect.height > 0) {
        event->mouseX = app->mouseX;
        event->mouseY = app->mouseY;

        // The locked cursor reports unbounded deltas in window pixels, so scale them to screen
        // pixels. The core accumulates them into the mouse position and clamps it to the screen.
        event->mouseDeltaX = mouseDelta->x * (float)app->screen->width / dstRect.width;
        event->mouseDeltaY = mouseDelta->y * (float)app->screen->height / dstRect.height;
    }
}

#ifndef PNTR_APP_SHOW_MOUSE
#define PNTR_APP_SHOW_MOUSE pntr_app_platform_show_mouse
bool pntr_app_platform_show_mouse(pntr_app* app, bool show) {
    if (show) {
        // Put the cursor back where the app's mouse is, rather than the center of the window.
        EnableCursor();
        Rectangle dstRect = { 0 };
        pntr_app_raylib_destination_rect(app, &dstRect);
        if (dstRect.width > 0 && dstRect.height > 0) {
            SetMousePosition((int)(dstRect.x + (app->mouseX + 0.5f) * dstRect.width / (float)app->screen->width),
                (int)(dstRect.y + (app->mouseY + 0.5f) * dstRect.height / (float)app->screen->height));
        }
    }
    else {
        // Keep the current mouse position, and only move it with the deltas from here on.
        DisableCursor();
        app->mouseDeltaX = 0;
        app->mouseDeltaY = 0;
    }

    return true;
}
#endif

#ifndef PNTR_APP_SET_CLIPBOARD
#define PNTR_APP_SET_CLIPBOARD pntr_app_platform_set_clipboard
void pntr_app_platform_set_clipboard(pntr_app* app, const char* text) {
    (void)app;
    SetClipboardText(text);
}
#endif

#ifndef PNTR_APP_CLIPBOARD
    const char* pntr_app_platform_clipboard(pntr_app* app) {
        // Get the clipboard text from raylib.
        const char* text = GetClipboardText();
        int length = TextLength(text);
        if (text == NULL || length == 0) {
            return NULL;
        }

        // Only return the new text if it's different.
        if (TextIsEqual(app->clipboard, text)) {
            return NULL;
        }

        // Copy the text into our own memory.
        // TODO: Add UTF-8 support to the raylib clipboard.
        size_t byte_size = (size_t)TextLength(text) + (size_t)1;
        char* output = pntr_load_memory(byte_size);
        if (output == NULL) {
            return NULL;
        }

        TextCopy(output, text);
        return output;
    }
    #define PNTR_APP_CLIPBOARD pntr_app_platform_clipboard
#endif

bool pntr_app_platform_events(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    pntr_app_event event = {0};
    event.app = app;

    // Keys
    for (event.key = PNTR_APP_KEY_FIRST; event.key < PNTR_APP_KEY_LAST; event.key++) {
        // Toggle Fullscreen
        if (event.key == PNTR_APP_KEY_F11) {
            if (IsKeyReleased(event.key)) {
                ToggleBorderlessWindowed();
            }
            continue;
        }

        // Save State
        if (event.key == PNTR_APP_KEY_F5) {
            if (IsKeyReleased(event.key)) {
                event.type = PNTR_APP_EVENTTYPE_SAVE;
                pntr_app_manual_save_load_data(app, &event, PNTR_APP_SAVE_FILENAME);
                // Save the data to the .save file
            }
            continue;
        }

        if (event.key == PNTR_APP_KEY_F9) {
            if (IsKeyReleased(event.key)) {
                event.type = PNTR_APP_EVENTTYPE_LOAD;
                // Load the file from the .save file
                pntr_app_manual_save_load_data(app, &event, PNTR_APP_SAVE_FILENAME);
            }
            continue;
        }

        // Process the normal key events
        if (IsKeyPressed(event.key)) {
            event.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
            pntr_app_process_event(app, &event);
        }
        else if (IsKeyReleased(event.key)) {
            event.type = PNTR_APP_EVENTTYPE_KEY_UP;
            pntr_app_process_event(app, &event);
        }
    }

    // Mouse
    Vector2 mouseMove = GetMouseDelta();
    if (mouseMove.x != 0.0f || mouseMove.y != 0.0f) {
        event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
        pntr_app_raylib_fix_mouse_coordinates(app, &event, &mouseMove);
        event.mouseWheel = 0;
        pntr_app_process_event(app, &event);
    }

    Vector2 mouseWheel = GetMouseWheelMoveV();
    if (mouseWheel.y != 0 || mouseWheel.x != 0) {
        event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
        event.mouseWheel = (mouseWheel.y > 0) - (mouseWheel.y < 0);
        // A positive x is a scroll left, which pntr_app reports as -1.
        event.mouseWheelX = (mouseWheel.x < 0) - (mouseWheel.x > 0);
        pntr_app_process_event(app, &event);
    }

    // Mouse Buttons
    for (int i = MOUSE_BUTTON_LEFT; i <= MOUSE_BUTTON_EXTRA; i++) {
        event.type = PNTR_APP_EVENTTYPE_UNKNOWN;
        if (IsMouseButtonPressed(i)) {
            event.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN;
        }
        else if (IsMouseButtonReleased(i)) {
            event.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
        }

        if (event.type != PNTR_APP_EVENTTYPE_UNKNOWN) {
            event.mouseButton = pntr_app_raylib_mouse_button(i);
            event.mouseX = app->mouseX;
            event.mouseY = app->mouseY;
            pntr_app_process_event(app, &event);
        }
    }

    // Gamepads
    for (event.gamepad = 0; event.gamepad < PNTR_APP_MAX_GAMEPADS; event.gamepad++) {
        if (IsGamepadAvailable(event.gamepad)) {
            for (event.gamepadButton = 1; event.gamepadButton <= PNTR_APP_GAMEPAD_BUTTON_RIGHT_THUMB; event.gamepadButton++) {
                if (IsGamepadButtonPressed(event.gamepad, event.gamepadButton)) {
                    event.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
                    pntr_app_process_event(app, &event);
                }
                else if (IsGamepadButtonReleased(event.gamepad, event.gamepadButton)) {
                    event.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
                    pntr_app_process_event(app, &event);
                }
            }
        }
    }

    // File Dropped
    if (IsFileDropped()) {
        event.type = PNTR_APP_EVENTTYPE_FILE_DROPPED;
        FilePathList droppedFiles = LoadDroppedFiles();
        for (unsigned int i = 0; i < droppedFiles.count; i++) {
            event.fileDropped = droppedFiles.paths[i];
            pntr_app_process_event(app, &event);
        }
        UnloadDroppedFiles(droppedFiles);
    }

    return true;
}

/**
 * Hands raylib whole sub-buffers from the stream's pending samples as they free up.
 *
 * @internal
 */
static void pntr_app_raylib_feed_audio_stream(pntr_audio_stream_raylib* audio) {
    while (audio->pendingFrames >= audio->subBufferFrames && IsAudioStreamProcessed(audio->stream)) {
        UpdateAudioStream(audio->stream, audio->pending, audio->subBufferFrames);
        audio->pendingFrames -= audio->subBufferFrames;
        memmove(audio->pending, audio->pending + audio->subBufferFrames * audio->channels, sizeof(int16_t) * (size_t)(audio->pendingFrames * audio->channels));
    }
}

/**
 * Pushes the given image to the screen.
 */
bool pntr_app_platform_render(pntr_app* app) {
    if (app == NULL || app->screen == NULL || app->platform == NULL) {
        return false;
    }

    pntr_image* screen = app->screen;
    pntr_app_raylib_platform* platform = (pntr_app_raylib_platform*)app->platform;

    // Update the texture with the latest from the pntr screen.
    if (!IsTextureValid(platform->screenTexture)) {
        platform->screenTexture = LoadTextureFromImage(pntr_app_raylib_image(app->screen));
        if (!IsTextureValid(platform->screenTexture)) {
            TraceLog(LOG_ERROR, "pntr: Failed to resize screen texture");
            return false;
        }
    }
    else {
        UpdateTexture(platform->screenTexture, screen->data);
    }

    BeginDrawing();
    {
        Rectangle destRect;
        Rectangle source = {0, 0, screen->width, screen->height};
        Vector2 origin = {0, 0};

        // Draw the texture in the middle of the screen.
        ClearBackground(BLACK);
        pntr_app_raylib_destination_rect(app, &destRect);
        DrawTexturePro(platform->screenTexture, source, destRect, origin, 0, WHITE);
    }
    EndDrawing();

    // Make sure sounds that are looping are still playing
    for (int i = 0; i < platform->soundCount; i++) {
        pntr_sound_raylib* sound = platform->sounds[i];
        if (sound->loop && !IsSoundPlaying(sound->sound)) {
            PlaySound(sound->sound);
        }
    }

    // Keep the audio streams fed between updates.
    for (pntr_audio_stream_raylib* stream = ((pntr_app_raylib_platform*)app->platform)->audioStreams; stream != NULL; stream = stream->next) {
        pntr_app_raylib_feed_audio_stream(stream);
    }

    return !WindowShouldClose();
}

bool pntr_app_platform_init(pntr_app* app) {
    app->platform = pntr_load_memory(sizeof(pntr_app_raylib_platform));
    if (app->platform == NULL) {
        return false;
    }

    pntr_app_raylib_platform* platform = (pntr_app_raylib_platform*)app->platform;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);

    float scale = 2.0f;
    InitWindow((int)((float)app->width * scale), (int)((float)app->height * scale), app->title);
    if (!IsWindowReady()) {
        pntr_unload_memory(app->platform);
        app->platform = NULL;
        return false;
    }

    SetWindowMinSize(50, 50);
    SetTargetFPS(app->fps);

    // Audio
    InitAudioDevice();
    platform->sounds = NULL;
    platform->soundCount = 0;
    platform->soundCapacity = 0;
    platform->audioStreams = NULL;

    // Random Number Generator
    // GetRandomValue() takes ints, so the seed is built out of two calls rather than asking for
    // PRAND_RAND_MAX, which would overflow the parameter and always seed with the same value.
    uint64_t seed = ((uint64_t)GetRandomValue(0, INT32_MAX) << 32) | (uint64_t)GetRandomValue(0, INT32_MAX);
    pntr_app_random_set_seed(app, seed);

    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app == NULL) {
        return;
    }

    if (app->platform != NULL) {
        pntr_app_raylib_platform* platform = (pntr_app_raylib_platform*)app->platform;
        UnloadTexture(platform->screenTexture);

        // Clean up any remaining sounds, last first, as unloading one removes it from the array.
        for (int i = platform->soundCount - 1; i >= 0; i--) {
            pntr_unload_sound((pntr_sound*)platform->sounds[i]);
        }
        MemFree(platform->sounds);

        // Clean up any remaining audio streams.
        while (platform->audioStreams != NULL) {
            pntr_unload_audio_stream((pntr_audio_stream*)platform->audioStreams);
        }

        pntr_unload_memory(app->platform);
    }

    CloseAudioDevice();
    CloseWindow();
}

#ifndef PNTR_APP_LOAD_SOUND_FROM_MEMORY
#define PNTR_APP_LOAD_SOUND_FROM_MEMORY pntr_app_raylib_load_sound_from_memory
pntr_sound* pntr_app_raylib_load_sound_from_memory(pntr_app* app, pntr_app_sound_type type, unsigned char* data, unsigned int dataSize) {
    if (data == NULL || dataSize <= 0) {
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
            return pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
            break;
    }

    Wave wave = LoadWaveFromMemory(fileExtension, data, dataSize);
    pntr_unload_file(data);
    if (!IsWaveValid(wave)) {
        return NULL;
    }

    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (!IsSoundValid(sound)) {
        return NULL;
    }

    // Store the Sound into our own memory.
    pntr_sound_raylib* output = (pntr_sound*)pntr_load_memory(sizeof(pntr_sound_raylib));
    if (output == NULL) {
        UnloadSound(sound);
        return NULL;
    }

    output->sound = sound;
    output->loop = false;
    output->platform = (pntr_app_raylib_platform*)app->platform;

    // Add to the dynamic sound array
    if (output->platform != NULL) {
        pntr_app_raylib_platform* plat = output->platform;
        if (plat->soundCount >= plat->soundCapacity) {
            int newCap = plat->soundCapacity == 0 ? 16 : plat->soundCapacity * 2;
            pntr_sound_raylib** newArr = (pntr_sound_raylib**)MemRealloc(plat->sounds, (unsigned int)((size_t)newCap * sizeof(pntr_sound_raylib*)));
            if (newArr != NULL) {
                plat->sounds = newArr;
                plat->soundCapacity = newCap;
            }
        }
        if (plat->soundCount < plat->soundCapacity) {
            plat->sounds[plat->soundCount++] = output;
        }
    }

    return output;
}
#endif

#ifndef PNTR_APP_UNLOAD_SOUND
#define PNTR_APP_UNLOAD_SOUND pntr_app_raylib_unload_sound
void pntr_app_raylib_unload_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    // Remove the sound from the dynamic array
    pntr_sound_raylib* audio = (pntr_sound_raylib*)sound;
    if (audio->platform != NULL) {
        pntr_app_raylib_platform* plat = audio->platform;
        for (int i = 0; i < plat->soundCount; i++) {
            if (plat->sounds[i] == audio) {
                plat->sounds[i] = plat->sounds[--plat->soundCount];
                break;
            }
        }
    }

    UnloadSound(audio->sound);
    pntr_unload_memory(audio);
}
#endif

#ifndef PNTR_APP_PLAY_SOUND
#define PNTR_APP_PLAY_SOUND pntr_app_raylib_play_sound
void pntr_app_raylib_play_sound(pntr_sound* sound, bool loop) {
    // TODO: Add volume and panning.
    if (sound == NULL) {
        return;
    }

    pntr_sound_raylib* audio = (pntr_sound_raylib*)sound;
    audio->loop = loop;
    PlaySound(audio->sound);
}
#endif

#ifndef PNTR_APP_STOP_SOUND
#define PNTR_APP_STOP_SOUND pntr_app_raylib_stop_sound
void pntr_app_raylib_stop_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_raylib* audio = (pntr_sound_raylib*)sound;
    audio->loop = false;
    StopSound(audio->sound);
}
#endif

#ifndef PNTR_APP_SOUND_PLAYING
#define PNTR_APP_SOUND_PLAYING pntr_app_raylib_sound_playing
bool pntr_app_raylib_sound_playing(pntr_sound* sound) {
    pntr_sound_raylib* audio = (pntr_sound_raylib*)sound;
    return IsSoundPlaying(audio->sound);
}
#endif

#ifndef PNTR_APP_SET_VOLUME
#define PNTR_APP_SET_VOLUME pntr_app_raylib_set_volume
void pntr_app_raylib_set_volume(pntr_sound* sound, float volume) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_raylib* audio = (pntr_sound_raylib*)sound;
    SetSoundVolume(audio->sound, volume);
}
#endif

#ifndef PNTR_APP_LOAD_AUDIO_STREAM
#define PNTR_APP_LOAD_AUDIO_STREAM pntr_app_raylib_load_audio_stream
pntr_audio_stream* pntr_app_raylib_load_audio_stream(pntr_app* app, int sampleRate, int channels) {
    if (app->platform == NULL || !IsAudioDeviceReady()) {
        return NULL;
    }

    pntr_audio_stream_raylib* output = (pntr_audio_stream_raylib*)pntr_load_memory(sizeof(pntr_audio_stream_raylib));
    if (output == NULL) {
        return NULL;
    }

    // A 30th of a second per sub-buffer, so a stream fed once a frame never runs dry.
    output->sampleRate = sampleRate;
    output->channels = channels;
    output->subBufferFrames = sampleRate / 30;
    if (output->subBufferFrames < 256) {
        output->subBufferFrames = 256;
    }

    // Drop anything beyond the maximum latency, to keep it down.
    output->pendingCapacity = (int)((float)sampleRate * PNTR_APP_AUDIO_STREAM_MAX_LATENCY);
    if (output->pendingCapacity < output->subBufferFrames * 2) {
        output->pendingCapacity = output->subBufferFrames * 2;
    }
    output->pendingFrames = 0;
    output->pending = (int16_t*)pntr_load_memory(sizeof(int16_t) * (size_t)(output->pendingCapacity * channels));
    if (output->pending == NULL) {
        pntr_unload_memory(output);
        return NULL;
    }

    SetAudioStreamBufferSizeDefault(output->subBufferFrames);
    output->stream = LoadAudioStream((unsigned int)sampleRate, 16, (unsigned int)channels);
    SetAudioStreamBufferSizeDefault(0);
    if (!IsAudioStreamValid(output->stream)) {
        pntr_unload_memory(output->pending);
        pntr_unload_memory(output);
        return NULL;
    }

    PlayAudioStream(output->stream);

    // Keep track of the stream, so that it's fed every frame.
    output->platform = (pntr_app_raylib_platform*)app->platform;
    output->next = output->platform->audioStreams;
    output->platform->audioStreams = output;

    return (pntr_audio_stream*)output;
}
#endif

#ifndef PNTR_APP_UPDATE_AUDIO_STREAM
#define PNTR_APP_UPDATE_AUDIO_STREAM pntr_app_raylib_update_audio_stream
bool pntr_app_raylib_update_audio_stream(pntr_audio_stream* stream, const int16_t* samples, int frameCount) {
    pntr_audio_stream_raylib* audio = (pntr_audio_stream_raylib*)stream;

    // Queue what fits.
    int frames = audio->pendingCapacity - audio->pendingFrames;
    if (frames > frameCount) {
        frames = frameCount;
    }
    pntr_memory_copy(audio->pending + audio->pendingFrames * audio->channels, (void*)samples, sizeof(int16_t) * (size_t)(frames * audio->channels));
    audio->pendingFrames += frames;

    pntr_app_raylib_feed_audio_stream(audio);

    // Nudge the playback speed to keep the queue from drifting. raylib is playing about one sub-buffer on top of what's pending.
    float queued = (float)(audio->pendingFrames + audio->subBufferFrames) / (float)audio->sampleRate;
    SetAudioStreamPitch(audio->stream, pntr_app_audio_stream_ratio(queued));

    return frames == frameCount;
}
#endif

#ifndef PNTR_APP_UNLOAD_AUDIO_STREAM
#define PNTR_APP_UNLOAD_AUDIO_STREAM pntr_app_raylib_unload_audio_stream
void pntr_app_raylib_unload_audio_stream(pntr_audio_stream* stream) {
    pntr_audio_stream_raylib* audio = (pntr_audio_stream_raylib*)stream;

    // Remove it from the tracked streams.
    pntr_audio_stream_raylib** link = &audio->platform->audioStreams;
    while (*link != NULL && *link != audio) {
        link = &(*link)->next;
    }
    if (*link != NULL) {
        *link = audio->next;
    }

    UnloadAudioStream(audio->stream);
    pntr_unload_memory(audio->pending);
    pntr_unload_memory(audio);
}
#endif

bool pntr_app_platform_update_delta_time(pntr_app* app) {
    app->deltaTime = GetFrameTime();
    return true;
}

#ifndef PNTR_APP_SET_TITLE
#define PNTR_APP_SET_TITLE pntr_app_platform_set_title
PNTR_APP_API void pntr_app_platform_set_title(pntr_app* app, const char* title) {
    (void)app;
    SetWindowTitle(title);
}
#endif

#ifndef PNTR_APP_SET_ICON
#define PNTR_APP_SET_ICON pntr_app_raylib_set_icon
void pntr_app_raylib_set_icon(pntr_app* app, pntr_image* icon) {
    if (app == NULL || icon == NULL) {
        return;
    }

    Image image;
    image.data = icon->data;
    image.width = icon->width;
    image.height = icon->height;
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

    SetWindowIcon(image);
}
#endif

bool pntr_app_platform_set_size(pntr_app* app, int width, int height) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_raylib_platform* platform = (pntr_app_raylib_platform*)app->platform;

    // Keep the current window-to-screen scale. app->screen is still the old screen here. A
    // fullscreen, borderless or maximized window stays as it is, and the new screen is letterboxed into it.
    if (!IsWindowFullscreen() && !IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) && !IsWindowMaximized() &&
            app->screen != NULL && app->screen->width > 0 && app->screen->height > 0) {
        float scaleX = (float)GetScreenWidth() / (float)app->screen->width;
        float scaleY = (float)GetScreenHeight() / (float)app->screen->height;
        float scale = scaleX < scaleY ? scaleX : scaleY;
        if (scale < 1.0f) {
            scale = 1.0f;
        }
        int windowWidth = (int)((float)width * scale + 0.5f);
        int windowHeight = (int)((float)height * scale + 0.5f);
        SetWindowSize(windowWidth, windowHeight);

        // Re-center the window on its monitor.
        int monitor = GetCurrentMonitor();
        Vector2 monitorPosition = GetMonitorPosition(monitor);
        SetWindowPosition((int)monitorPosition.x + (GetMonitorWidth(monitor) - windowWidth) / 2,
                (int)monitorPosition.y + (GetMonitorHeight(monitor) - windowHeight) / 2);
    }

    // Unload the screen texture, it'll get rebuilt at next render
    if (IsTextureValid(platform->screenTexture)) {
        UnloadTexture(platform->screenTexture);
    }

    platform->screenTexture.id = 0;
    platform->screenTexture.width = 0;
    platform->screenTexture.height = 0;
    platform->screenTexture.mipmaps = 0;
    platform->screenTexture.format = 0;

    return true;
}

#endif  // PNTR_APP_RAYLIB_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_RAYLIB
