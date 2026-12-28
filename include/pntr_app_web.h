#ifdef PNTR_APP_WEB
#ifndef PNTR_APP_WEB_H__
#define PNTR_APP_WEB_H__

// Platform capabilities, reported by pntr_app_has_feature().
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD

#include <emscripten.h>
#include <emscripten/html5.h>

#include "external/emscripten_clipboard.h"
#include "external/pico_b64.h"

typedef struct pntr_app_platform_emscripten {
    emscripten_clipboard clipboard;
    EmscriptenGamepadEvent gamepads[PNTR_APP_MAX_GAMEPADS];
    int gamepadCount;
    bool gamepadAvailable;
} pntr_app_platform_emscripten;

#endif  // PNTR_APP_WEB_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_WEB_IMPLEMENTATION_ONCE
#define PNTR_APP_WEB_IMPLEMENTATION_ONCE

#define EMSCRIPTEN_CLIPBOARD_IMPLEMENTATION
#include "external/emscripten_clipboard.h"

#ifndef PNTR_APP_LOG
    #include <emscripten/console.h> // emscripten_console_log(), emscripten_console_warn(), etc.

    /**
     * Outputs to the console using emscripten's console.h.
     */
    void pntr_app_emscripten_log(pntr_app_log_type type, const char* message) {
        switch (type) {
            case PNTR_APP_LOG_INFO:
                emscripten_console_log(message);
            break;
            case PNTR_APP_LOG_WARNING:
                emscripten_console_warn(message);
            break;
            case PNTR_APP_LOG_ERROR:
                emscripten_console_error(message);
            break;
            case PNTR_APP_LOG_DEBUG:
                emscripten_dbg(message);
            break;
        }
    }
    #define PNTR_APP_LOG pntr_app_emscripten_log
#endif

#ifndef PNTR_APP_SHOW_MOUSE
    bool pntr_app_platform_show_mouse(pntr_app* app, bool show) {
        (void)app;
        if (!show) {
            return emscripten_request_pointerlock("!canvas", true) == EMSCRIPTEN_RESULT_SUCCESS;
        }
        return emscripten_exit_pointerlock() == EMSCRIPTEN_RESULT_SUCCESS;
    }
    #define PNTR_APP_SHOW_MOUSE pntr_app_platform_show_mouse
#endif

// this is cheap/simple but magic-bytes is better
// https://github.com/konsumer/emscripten_browser_sound/blob/main/browser_sound.h#L50-L64

#define PNTR_APP_LOAD_SOUND_FROM_MEMORY pntr_app_web_load_sound_from_memory
EM_JS(pntr_sound*, pntr_app_web_load_sound_from_memory, (pntr_app* app, pntr_app_sound_type type, unsigned char* dataPtr, unsigned int dataSize), {
    // Get the sound's mime type.
    let mimeType;
    switch (type) {
        case 1: mimeType = 'audio/wav'; break;
        case 2: mimeType = 'audio/ogg'; break;
        default: return 0;
    }

    const data = HEAPU8.slice(dataPtr, dataPtr + dataSize);
    const audio = new Audio();

    // Label the blob with mimeType, not type. type is the numeric pntr_app_sound_type, which
    // would make the content type the string "1" or "2" and leave the browser to sniff the
    // bytes. A wav survives that, but an ogg ends up with no duration to seek against.
    audio.src = URL.createObjectURL(new Blob([data], { type: mimeType }));
    Module.pntr_sounds = Module.pntr_sounds || [];
    Module.pntr_sounds.push(audio);

    // Return the length instead of length - 1, as 0 or NULL is how to depict a failed load.
    return Module.pntr_sounds.length;
})

#define PNTR_APP_PLAY_SOUND pntr_app_web_play_sound
EM_JS(void, pntr_app_web_play_sound, (pntr_sound* sound, bool loop), {
    const audio = Module.pntr_sounds[sound - 1];
    if (!audio) {
        console.log('play: sound not loaded', {sound, pntr_sounds: Module.pntr_sounds});
        return;
    }

    audio.loop = loop;
    audio.currentTime = 0;
    let result = audio.play();

    if (result !== undefined) {
        // If it couldn't play the audio because of the autoplay policy, try to play it again after waiting a bit.
        // https://developer.mozilla.org/en-US/docs/Web/Media/Autoplay_guide#example_handling_play_failures
        result.catch((error) => {
            if (error.name === "NotAllowedError") {
                setTimeout(function() {
                    // TODO: Figure out a clean way to handle delayed sounds with currentTime.
                     pntr_app_web_play_sound(sound, loop);
                }, 500);
            }
            else {
                // Anything else was being swallowed, which made a sound that silently refused
                // to play impossible to tell apart from one that played.
                console.warn('play: sound failed to play', {sound, error: error.name, message: error.message});
            }
        });
    }
})

#define PNTR_APP_STOP_SOUND pntr_app_web_stop_sound
EM_JS(void, pntr_app_web_stop_sound, (pntr_sound* sound), {
    const audio = Module.pntr_sounds[sound - 1];
    if (audio) {
        audio.pause();
        audio.currentTime = 0;
    }
})

#define PNTR_APP_SET_VOLUME pntr_app_web_set_volume
EM_JS(void, pntr_app_web_set_volume, (pntr_sound* sound, float volume), {
    const audio = Module.pntr_sounds[sound - 1];
    if (audio) {
        audio.volume = volume;
    }
})

#define PNTR_APP_SOUND_PLAYING pntr_app_web_sound_playing
EM_JS(bool, pntr_app_web_sound_playing, (pntr_sound* sound), {
    const audio = Module.pntr_sounds[sound - 1];
    if (audio) {
        return !audio.paused;
    }
    return false;
})

#define PNTR_APP_UNLOAD_SOUND pntr_app_web_unload_sound
EM_JS(void, pntr_app_web_unload_sound, (pntr_sound* sound), {
    const audio = Module.pntr_sounds[sound - 1];
    if (audio) {
        audio.pause();
        URL.revokeObjectURL(audio.src);

        // Drop the source and clear the slot. Leaving the element in place with a revoked blob
        // url kept a dead sound reachable, so a later play() on the same handle would quietly
        // fail against a source the browser can no longer fetch.
        audio.removeAttribute('src');
        audio.load();
        Module.pntr_sounds[sound - 1] = null;
    }
})

// Audio streams schedule each update as a WebAudio buffer, played back to back on a shared AudioContext.

#define PNTR_APP_LOAD_AUDIO_STREAM pntr_app_web_load_audio_stream
EM_JS(pntr_audio_stream*, pntr_app_web_load_audio_stream, (pntr_app* app, int sampleRate, int channels), {
    const AudioContext = window.AudioContext || window.webkitAudioContext;
    if (!AudioContext) {
        return 0;
    }

    try {
        Module.pntr_audio_context = Module.pntr_audio_context || new AudioContext();
    }
    catch (error) {
        console.warn('load_audio_stream: failed to create the AudioContext', error);
        return 0;
    }
    Module.pntr_audio_streams = Module.pntr_audio_streams || [];
    Module.pntr_audio_streams.push({ sampleRate, channels, time: 0 });

    // Return the length instead of length - 1, as 0 or NULL is how to depict a failed load.
    return Module.pntr_audio_streams.length;
})

/**
 * Gets how many seconds of audio the stream has scheduled ahead of playback, or -1 when it can't play.
 *
 * @internal
 */
EM_JS(float, pntr_app_web_audio_stream_queued, (pntr_audio_stream* stream), {
    const context = Module.pntr_audio_context;
    const audio = Module.pntr_audio_streams[stream - 1];
    if (!context || !audio) {
        return -1;
    }

    // The browser only starts audio after a user gesture, so keep asking until it does.
    if (context.state === 'suspended') {
        context.resume().catch(() => {});
    }

    return Math.max(0, audio.time - context.currentTime);
})

/**
 * Schedules the samples to play right after the ones before them, at the given playback speed.
 *
 * @internal
 */
EM_JS(void, pntr_app_web_audio_stream_play, (pntr_audio_stream* stream, const int16_t* samples, int frameCount, float ratio, float latency), {
    const context = Module.pntr_audio_context;
    const audio = Module.pntr_audio_streams[stream - 1];

    // After running dry, start again a little ahead so there's time to queue more.
    const now = context.currentTime;
    if (audio.time < now) {
        audio.time = now + latency;
    }

    const buffer = context.createBuffer(audio.channels, frameCount, audio.sampleRate);
    const start = samples >> 1;
    for (let c = 0; c < audio.channels; c++) {
        const data = buffer.getChannelData(c);
        for (let i = 0; i < frameCount; i++) {
            data[i] = HEAP16[start + i * audio.channels + c] / 32768;
        }
    }

    const source = context.createBufferSource();
    source.buffer = buffer;
    source.playbackRate.value = ratio;
    source.connect(context.destination);
    source.start(audio.time);
    audio.time += buffer.duration / ratio;
})

#define PNTR_APP_UPDATE_AUDIO_STREAM pntr_app_web_update_audio_stream
bool pntr_app_web_update_audio_stream(pntr_audio_stream* stream, const int16_t* samples, int frameCount) {
    // Drop the samples when playback is too far behind, rather than letting the latency grow.
    float queued = pntr_app_web_audio_stream_queued(stream);
    if (queued < 0.0f || queued > PNTR_APP_AUDIO_STREAM_MAX_LATENCY) {
        return false;
    }

    // Nudge the playback speed to keep the queue from drifting.
    pntr_app_web_audio_stream_play(stream, samples, frameCount, pntr_app_audio_stream_ratio(queued), PNTR_APP_AUDIO_STREAM_LATENCY);

    return true;
}

#define PNTR_APP_UNLOAD_AUDIO_STREAM pntr_app_web_unload_audio_stream
EM_JS(void, pntr_app_web_unload_audio_stream, (pntr_audio_stream* stream), {
    // Buffers that were already scheduled finish on their own.
    Module.pntr_audio_streams[stream - 1] = null;
})

/**
 * : Initializes the canvas context.
 *
 * @param width The desired width of the context.
 * @param height The desired height of the context.
 */
EM_JS(bool, pntr_app_platform_set_size, (pntr_app* app, int width, int height), {
    Module.canvas.width = width;
    Module.canvas.height = height;
    // Lets the shell's CSS scale the canvas to fit the viewport while keeping the aspect ratio.
    Module.canvas.style.setProperty('--pntr-app-aspect', width / height);
    Module.ctx = Module.canvas.getContext('2d');
    Module.screen = Module.ctx.getImageData(0, 0, width, height);
    specialHTMLTargets["!canvas"] = Module.canvas;

    return true;
})

EM_JS(int, pntr_app_platform_get_width, (pntr_app* app), {
    return Module.canvas.width;
})

/**
 * The displayed size of the canvas in CSS pixels, which is what mouse events are reported in.
 *
 * This is not the same as the canvas width and height, which is the size of the pixel buffer
 * that's being scaled up into that displayed area.
 */
EM_JS(int, pntr_app_platform_get_client_width, (pntr_app* app), {
    return Module.canvas.getBoundingClientRect().width || Module.canvas.width;
})

EM_JS(int, pntr_app_platform_get_client_height, (pntr_app* app), {
    return Module.canvas.getBoundingClientRect().height || Module.canvas.height;
})

EM_JS(int, pntr_app_platform_get_height, (pntr_app* app), {
    return Module.canvas.height;
})

/**
 * Renders the given pixel data onto the emscripten canvas context.
 *
 * @param data Pointer to the pixel data.
 * @param dataSize The size of the pixel data.
 * @param width The width of the image.
 * @param height The height of the image.
 */
EM_JS(void, pntr_app_platform_render_js, (void* data, int dataSize, int width, int height), {
    Module.screen.data.set(HEAPU8.subarray(data, data + dataSize));
    Module.ctx.putImageData(Module.screen, 0, 0);
})

/**
 * Ports an emscripten gamepad button mapping to pntr.
 *
 * @see https://w3c.github.io/gamepad/#remapping
 */
pntr_app_gamepad_button pntr_app_emscripten_gamepad_button(int button) {
    // https://w3c.github.io/gamepad/#remapping
    switch (button) {
        case 0: return PNTR_APP_GAMEPAD_BUTTON_A;
        case 1: return PNTR_APP_GAMEPAD_BUTTON_B;
        case 2: return PNTR_APP_GAMEPAD_BUTTON_X;
        case 3: return PNTR_APP_GAMEPAD_BUTTON_Y;
        case 4: return PNTR_APP_GAMEPAD_BUTTON_LEFT_SHOULDER;
        case 5: return PNTR_APP_GAMEPAD_BUTTON_RIGHT_SHOULDER;
        case 6: return PNTR_APP_GAMEPAD_BUTTON_LEFT_TRIGGER;
        case 7: return PNTR_APP_GAMEPAD_BUTTON_RIGHT_TRIGGER;
        case 8: return PNTR_APP_GAMEPAD_BUTTON_SELECT;
        case 9: return PNTR_APP_GAMEPAD_BUTTON_START;
        case 10: return PNTR_APP_GAMEPAD_BUTTON_LEFT_THUMB;
        case 11: return PNTR_APP_GAMEPAD_BUTTON_RIGHT_THUMB;
        case 12: return PNTR_APP_GAMEPAD_BUTTON_UP;
        case 13: return PNTR_APP_GAMEPAD_BUTTON_DOWN;
        case 14: return PNTR_APP_GAMEPAD_BUTTON_LEFT;
        case 15: return PNTR_APP_GAMEPAD_BUTTON_RIGHT;
        case 16: return PNTR_APP_GAMEPAD_BUTTON_MENU;
    }

    return PNTR_APP_GAMEPAD_BUTTON_UNKNOWN;
}

/**
 * Process the given gamepad event.
 */
void pntr_app_emscripten_gamepad_event(pntr_app* app, EmscriptenGamepadEvent* ge, pntr_app_event* event) {
    // Buttons
    for (int i = 0; i < ge->numButtons; i++) {
        event->gamepadButton = pntr_app_emscripten_gamepad_button(i);
        if (event->gamepadButton != PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
            event->type = (ge->digitalButton[i] == EM_TRUE) ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
            pntr_app_process_event(app, event);
        }
    }

    // Axis
    #define PNTR_APP_EMSCRIPTEN_GAMEPAD_AXIS_THRESHOLD 0.6
    if (ge->numAxes >= 2) {
        // Left
        event->gamepadButton = PNTR_APP_GAMEPAD_BUTTON_LEFT;
        event->type = (ge->axis[0] <= -PNTR_APP_EMSCRIPTEN_GAMEPAD_AXIS_THRESHOLD) ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, event);

        // Right
        event->gamepadButton = PNTR_APP_GAMEPAD_BUTTON_RIGHT;
        event->type = (ge->axis[0] >= PNTR_APP_EMSCRIPTEN_GAMEPAD_AXIS_THRESHOLD) ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, event);

        // Up
        event->gamepadButton = PNTR_APP_GAMEPAD_BUTTON_UP;
        event->type = (ge->axis[1] <= -PNTR_APP_EMSCRIPTEN_GAMEPAD_AXIS_THRESHOLD) ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, event);

        // Down
        event->gamepadButton = PNTR_APP_GAMEPAD_BUTTON_DOWN;
        event->type = (ge->axis[1] >= PNTR_APP_EMSCRIPTEN_GAMEPAD_AXIS_THRESHOLD) ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, event);
    }

    // TODO: Emscripten: Support right stick on Axis 2/3
}

/**
 * Input: Process Gamepad events.
 *
 * @see https://emscripten.org/docs/api_reference/html5.h.html#gamepad
 */
void pntr_app_emscripten_gamepad(pntr_app* app) {
    pntr_app_platform_emscripten* platform = (pntr_app_platform_emscripten*)app->platform;

    EMSCRIPTEN_RESULT res = emscripten_sample_gamepad_data();
    if (res != EMSCRIPTEN_RESULT_SUCCESS) {
        platform->gamepadAvailable = false;
        platform->gamepadCount = 0;
        return;
    }
    platform->gamepadAvailable = true;

    int numGamepads = emscripten_get_num_gamepads();
    if (numGamepads > PNTR_APP_MAX_GAMEPADS) {
        numGamepads = PNTR_APP_MAX_GAMEPADS;
    }
    platform->gamepadCount = numGamepads;

    pntr_app_event event = {0};
    event.app = app;
    for (event.gamepad = 0; event.gamepad < numGamepads; event.gamepad++) {
        if (emscripten_get_gamepad_status(event.gamepad, &platform->gamepads[event.gamepad]) != EMSCRIPTEN_RESULT_SUCCESS) {
            continue;
        }
        pntr_app_emscripten_gamepad_event(app, &platform->gamepads[event.gamepad], &event);
    }
}

bool pntr_app_platform_events(pntr_app* app) {
    // Most emscripten events are handled through callbacks, except for Gamepads.
    pntr_app_emscripten_gamepad(app);

    return true;
}

bool pntr_app_platform_render(pntr_app* app) {
    if (app == NULL || app->screen == NULL) {
        return false;
    }

    pntr_app_platform_render_js((void*)app->screen->data, app->screen->pitch * app->screen->height, app->screen->width, app->screen->height);
    return true;
}

pntr_app_key pntr_app_emscripten_key_from_event(const struct EmscriptenKeyboardEvent *keyEvent) {
    // TODO: emscripten: which/keyCode is deprecated? Do some string checkings instead.

    // DOM_KEY_LOCATION_RIGHT tells the left and right modifiers apart, as they share a keyCode.
    if (keyEvent->location == 2) {
        switch (keyEvent->which) {
            case 16: return PNTR_APP_KEY_RIGHT_SHIFT;
            case 17: return PNTR_APP_KEY_RIGHT_CONTROL;
            case 18: return PNTR_APP_KEY_RIGHT_ALT;
            default: break;
        }
    }

    // DOM_KEY_LOCATION_NUMPAD, so that the keypad Enter is distinct from the main one.
    if (keyEvent->location == 3 && keyEvent->which == 13) {
        return PNTR_APP_KEY_KP_ENTER;
    }

    switch (keyEvent->which) {
        case 13: return PNTR_APP_KEY_ENTER;
        case 8: return PNTR_APP_KEY_BACKSPACE;
        case 27: return PNTR_APP_KEY_ESCAPE;
        case 45: return PNTR_APP_KEY_INSERT;
        case 46: return PNTR_APP_KEY_DELETE;
        case 36: return PNTR_APP_KEY_HOME;
        case 35: return PNTR_APP_KEY_END;
        case 33: return PNTR_APP_KEY_PAGE_UP;
        case 34: return PNTR_APP_KEY_PAGE_DOWN;
        case 20: return PNTR_APP_KEY_CAPS_LOCK;
        case 145: return PNTR_APP_KEY_SCROLL_LOCK;
        case 19: return PNTR_APP_KEY_PAUSE;
        case 44: return PNTR_APP_KEY_PRINT_SCREEN;
        case 91: return PNTR_APP_KEY_LEFT_SUPER;
        case 224: return PNTR_APP_KEY_LEFT_SUPER; // Firefox
        case 92: return PNTR_APP_KEY_RIGHT_SUPER;
        case 39: return PNTR_APP_KEY_RIGHT;
        case 38: return PNTR_APP_KEY_UP;
        case 37: return PNTR_APP_KEY_LEFT;
        case 40: return PNTR_APP_KEY_DOWN;
        case 16: return PNTR_APP_KEY_LEFT_SHIFT;
        case 17: return PNTR_APP_KEY_LEFT_CONTROL;
        case 18: return PNTR_APP_KEY_LEFT_ALT;
        case 9: return PNTR_APP_KEY_TAB;
        case 192: return PNTR_APP_KEY_GRAVE_ACCENT;
        case 96: return PNTR_APP_KEY_KP_0;
        case 97: return PNTR_APP_KEY_KP_1;
        case 98: return PNTR_APP_KEY_KP_2;
        case 99: return PNTR_APP_KEY_KP_3;
        case 100: return PNTR_APP_KEY_KP_4;
        case 101: return PNTR_APP_KEY_KP_5;
        case 102: return PNTR_APP_KEY_KP_6;
        case 103: return PNTR_APP_KEY_KP_7;
        case 104: return PNTR_APP_KEY_KP_8;
        case 105: return PNTR_APP_KEY_KP_9;
        // Firefox uses its own legacy codes for these three; everything else uses the 18x range.
        case 173: return PNTR_APP_KEY_MINUS;
        case 189: return PNTR_APP_KEY_MINUS;
        case 61: return PNTR_APP_KEY_EQUAL;
        case 187: return PNTR_APP_KEY_EQUAL;
        case 59: return PNTR_APP_KEY_SEMICOLON;
        case 186: return PNTR_APP_KEY_SEMICOLON;
        case 220: return PNTR_APP_KEY_BACKSLASH;
        case 219: return PNTR_APP_KEY_LEFT_BRACKET;
        case 221: return PNTR_APP_KEY_RIGHT_BRACKET;
        case 222: return PNTR_APP_KEY_APOSTROPHE;
        case 191: return PNTR_APP_KEY_SLASH;
        case 190: return PNTR_APP_KEY_PERIOD;
        case 188: return PNTR_APP_KEY_COMMA;
        case 93: return PNTR_APP_KEY_MENU;
        case 111: return PNTR_APP_KEY_KP_DIVIDE;
        case 106: return PNTR_APP_KEY_KP_MULTIPLY;
        case 109: return PNTR_APP_KEY_KP_SUBTRACT;
        case 107: return PNTR_APP_KEY_KP_ADD;
        case 112: return PNTR_APP_KEY_F1;
        case 113: return PNTR_APP_KEY_F2;
        case 114: return PNTR_APP_KEY_F3;
        case 115: return PNTR_APP_KEY_F4;
        case 116: return PNTR_APP_KEY_F5;
        case 117: return PNTR_APP_KEY_F6;
        case 118: return PNTR_APP_KEY_F7;
        case 119: return PNTR_APP_KEY_F8;
        case 120: return PNTR_APP_KEY_F9;
        case 121: return PNTR_APP_KEY_F10;
        case 122: return PNTR_APP_KEY_F11;
        case 123: return PNTR_APP_KEY_F12;
        case 144: return PNTR_APP_KEY_NUM_LOCK;
        case 110: return PNTR_APP_KEY_KP_DECIMAL;
    }

    // JavaScript key codes only line up with pntr_app_key for space, the digits and the letters.
    // Anything else that isn't in the table above would land on an unrelated key.
    if (keyEvent->which == 32 ||
        (keyEvent->which >= 48 && keyEvent->which <= 57) ||
        (keyEvent->which >= 65 && keyEvent->which <= 90)) {
        return (pntr_app_key)keyEvent->which;
    }

    return PNTR_APP_KEY_INVALID;
}

/**
 * Toggles fullscreen on the canvas' parent element, so the canvas can be letterboxed by the
 * shell's CSS while its own box still matches the drawn image for mouse mapping.
 */
EM_JS(void, pntr_app_emscripten_toggle_fullscreen, (void), {
    if (document.fullscreenElement) {
        document.exitFullscreen();
    }
    else {
        (Module.canvas.parentElement || Module.canvas).requestFullscreen();
    }
})

EM_BOOL pntr_app_emscripten_key(int eventType, const struct EmscriptenKeyboardEvent *keyEvent, void *userData) {
    pntr_app* app = (pntr_app*)userData;

    // Deliberately not checking app->event here. pntr_app_process_event() is what maintains
    // app->keysDown, so skipping it would leave the keyboard dead for an application that
    // polls with pntr_app_key_down() instead of taking an event callback.
    if (app == NULL) {
        return EM_FALSE;
    }

    // Build the key event.
    pntr_app_event event = {0};
    event.app = app;
    event.type = (eventType == EMSCRIPTEN_EVENT_KEYDOWN) ? PNTR_APP_EVENTTYPE_KEY_DOWN : PNTR_APP_EVENTTYPE_KEY_UP;
    event.key = pntr_app_emscripten_key_from_event(keyEvent);

    if (event.key <= 0) {
        // Ignore the event
        return EM_FALSE;
    }

    // F11 toggles fullscreen, like the SDL and raylib platforms, so it isn't passed to the app.
    if (event.key == PNTR_APP_KEY_F11) {
        if (eventType == EMSCRIPTEN_EVENT_KEYDOWN && !keyEvent->repeat) {
            pntr_app_emscripten_toggle_fullscreen();
        }
        return EM_TRUE;
    }

    // Invoke the event
    pntr_app_process_event(app, &event);

    // Return true as we're taking over the event.
    return EM_TRUE;
}

int pntr_app_emscripten_mouse_button_from_emscripten(unsigned short button) {
    // https://developer.mozilla.org/en-US/docs/Web/API/MouseEvent/button
    switch (button) {
        case 0: return PNTR_APP_MOUSE_BUTTON_LEFT;
        case 1: return PNTR_APP_MOUSE_BUTTON_MIDDLE;
        case 2: return PNTR_APP_MOUSE_BUTTON_RIGHT;
        case 3: return PNTR_APP_MOUSE_BUTTON_X1;
        case 4: return PNTR_APP_MOUSE_BUTTON_X2;
    }
    return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
}

EM_BOOL pntr_app_emscripten_mouse_wheel(int eventType, const struct EmscriptenWheelEvent *mouseEvent, void *userData) {
    (void)eventType;
    pntr_app* app = (pntr_app*)userData;
    if (app == NULL || (mouseEvent->deltaY == 0 && mouseEvent->deltaX == 0)) {
        return EM_FALSE;
    }

    pntr_app_event event = {0};
    event.app = app;
    event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
    // A positive deltaY is a scroll down, which pntr_app reports as -1. A positive deltaX is a scroll right.
    event.mouseWheel = (mouseEvent->deltaY < 0) - (mouseEvent->deltaY > 0);
    event.mouseWheelX = (mouseEvent->deltaX > 0) - (mouseEvent->deltaX < 0);
    pntr_app_process_event(app, &event);

    return EM_TRUE;
}

EM_JS(void, pntr_app_emscripten_set_app, (void* app), {
    Module.pntr_app = app;
})

EM_BOOL pntr_app_emscripten_mouse(int eventType, const struct EmscriptenMouseEvent *mouseEvent, void *userData) {
    pntr_app* app = (pntr_app*)userData;
    if (app == NULL) {
        return EM_FALSE;
    }

    // Build the key event.
    pntr_app_event event = {0};
    event.app = app;
    switch (eventType) {
        case EMSCRIPTEN_EVENT_MOUSEDOWN: event.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN; break;
        case EMSCRIPTEN_EVENT_MOUSEUP: event.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP; break;
        case EMSCRIPTEN_EVENT_MOUSEMOVE: event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE; break;
        default: {
            return EM_FALSE;
        }
    }

    switch (event.type) {
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN:
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP: {
            event.mouseButton = pntr_app_emscripten_mouse_button_from_emscripten(mouseEvent->button);
            if (event.mouseButton != PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
                pntr_app_process_event(app, &event);
            }
        }
        break;
        case PNTR_APP_EVENTTYPE_MOUSE_MOVE: {
            // targetX and targetY are in CSS pixels, so they're scaled by the displayed size of
            // the canvas rather than by the size of the pixel buffer behind it.
            int clientWidth = pntr_app_platform_get_client_width(app);
            int clientHeight = pntr_app_platform_get_client_height(app);
            if (clientWidth <= 0 || clientHeight <= 0) {
                break;
            }

            // While the pointer is locked, the position doesn't change, so report the movement instead.
            EmscriptenPointerlockChangeEvent pointerlock;
            if (emscripten_get_pointerlock_status(&pointerlock) == EMSCRIPTEN_RESULT_SUCCESS && pointerlock.isActive) {
                event.mouseDeltaX = (float)mouseEvent->movementX / (float)clientWidth * (float)app->width;
                event.mouseDeltaY = (float)mouseEvent->movementY / (float)clientHeight * (float)app->height;
                if (event.mouseDeltaX != 0 || event.mouseDeltaY != 0) {
                    pntr_app_process_event(app, &event);
                }
                break;
            }

            event.mouseX = (float)mouseEvent->targetX / (float)clientWidth * (float)app->width;
            event.mouseY = (float)mouseEvent->targetY / (float)clientHeight * (float)app->height;
            pntr_app_process_event(app, &event);
        }
        break;
        default: {
            return EM_FALSE;
        }
    }

    return EM_TRUE;
}

/**
 * @see https://stackoverflow.com/questions/69935188/open-a-file-in-emscripten-using-browser-file-selector-dialogue
 */
EMSCRIPTEN_KEEPALIVE int pntr_app_emscripten_file_dropped(void* app, const char* fileName, void *buffer, size_t size) {
  if (!pntr_save_file(fileName, buffer, size)) {
    pntr_app_log(PNTR_APP_LOG_ERROR, "[pntr_app] Failed to save file");
    return 0;
  }

  pntr_app_event event = {0};
  event.app = app;
  event.type = PNTR_APP_EVENTTYPE_FILE_DROPPED;
  event.fileDropped = fileName;
  pntr_app_process_event(app, &event);

  return 1;
}

EMSCRIPTEN_KEEPALIVE void* pntr_app_emscripten_load_memory(size_t size) {
    return pntr_load_memory(size);
}

EMSCRIPTEN_KEEPALIVE void pntr_app_emscripten_unload_memory(void* ptr) {
    pntr_unload_memory(ptr);
}

EMSCRIPTEN_KEEPALIVE void pntr_app_emscripten_load_state(void* app) {
    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_LOAD;
    pntr_app_manual_save_load_data((pntr_app*)app, &event, PNTR_APP_SAVE_FILENAME);
}

EMSCRIPTEN_KEEPALIVE void pntr_app_emscripten_save_state(void* app) {
    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_SAVE;
    pntr_app_manual_save_load_data((pntr_app*)app, &event, PNTR_APP_SAVE_FILENAME);
}

EM_JS(void, pntr_app_emscripten_init_filedropped, (void* app), {
    const stringToNewUTF8Local = s => {
        const buff_ptr = Module._pntr_app_emscripten_load_memory(s.length+1);
        Module.HEAPU8.set((new TextEncoder()).encode(s + '\0'), buff_ptr);
        return buff_ptr;
    };
    Module.canvas.addEventListener('dragover', e => e.preventDefault());
    Module.canvas.addEventListener('drop', e => {
        e.preventDefault();
        for (const file of e.dataTransfer.files) {
            const reader = new FileReader();
            reader.addEventListener('load', e => {
                const bytes = new Uint8Array(event.target.result);
                const data_ptr = Module._pntr_app_emscripten_load_memory(bytes.byteLength);
                Module.HEAPU8.set(bytes, data_ptr);
                Module._pntr_app_emscripten_file_dropped(app, stringToNewUTF8Local(file.name), data_ptr, bytes.byteLength);
                Module._pntr_app_emscripten_unload_memory(data_ptr);
            });
            reader.readAsArrayBuffer(file);
        }
    });
})

/**
 * pntr_app_emscripten_get_time: Retrieves the high performance timer.
 */
EM_JS(unsigned int, pntr_app_emscripten_get_time, (void), {
    return performance.now();
})

bool pntr_app_platform_init(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    pntr_app_platform_emscripten* platform = pntr_load_memory(sizeof(pntr_app_platform_emscripten));
    if (platform == NULL) {
        return false;
    }
    app->platform = (void*)platform;

    // Initialize the context
    pntr_app_platform_set_size(app, app->width, app->height);

    // Window title
    pntr_app_set_title(app, app->title);

    // Keyboard
    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, app, true, pntr_app_emscripten_key);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, app, true, pntr_app_emscripten_key);

    // Mouse
    emscripten_set_mousedown_callback("!canvas", app, true, pntr_app_emscripten_mouse);
    emscripten_set_mouseup_callback("!canvas", app, true, pntr_app_emscripten_mouse);
    emscripten_set_mousemove_callback("!canvas", app, true, pntr_app_emscripten_mouse);
    emscripten_set_wheel_callback("!canvas", app, true, pntr_app_emscripten_mouse_wheel);

    // File Drop
    pntr_app_emscripten_init_filedropped((void*)app);

    // Timer
    app->deltaTime = 0;
    app->deltaTimeCounter = pntr_app_emscripten_get_time();

    // Random Number Generator
    pntr_app_random_set_seed(app, (uint64_t)(emscripten_random() * (float)PRAND_RAND_MAX));

    // Intialize the clipboard
    emscripten_clipboard_init(&platform->clipboard);

    // Set the global application state.
    pntr_app_emscripten_set_app(app);

    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app == NULL) {
        return;
    }

    if (app->platform != NULL) {
        pntr_unload_memory(app->platform);
        app->platform = NULL;
    }

    // TODO: Close the context, and delete the canvas.
}

bool pntr_app_platform_update_delta_time(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    unsigned int now = pntr_app_emscripten_get_time();
    unsigned int delta = now - app->deltaTimeCounter;

    // Check if it's time to run the update.
    if (app->fps <= 0 || ((int)delta >= (1000 / app->fps))) {
        app->deltaTimeCounter = now;
        app->deltaTime = (float)delta / 1000.0f;
        return true;
    }

    // Not time to run an update yet.
    return false;
}

#ifndef PNTR_APP_SET_ICON
#define PNTR_APP_SET_ICON pntr_app_platform_set_icon
/**
 * JavaScript function that will create a link rel favicon.
 *
 * @param app The application.
 * @param width The width of the image.
 * @param height The height of the image.
 * @param encodedData Base64 encoded representation of the image.
 */
EM_JS(void, pntr_app_emscripten_set_icon, (void* app, int width, int height, char* encodedData), {
    // Get the encoded icon
    const text = UTF8ToString(encodedData);

    // Create the link element.
    const link = document.createElement('link');
    link.id = 'pntr-app-set-icon';
    link.rel = 'icon';
    link.type = 'image/png';
    link.sizes = width + 'x' + height;
    link.href = 'data:image/png;base64,' + text;

    const oldLink = document.getElementById('pntr-app-set-icon');
    if (oldLink) {
        document.head.removeChild(oldLink);
    }

    document.head.appendChild(link);
})

/**
 * Set an image as the window icon.
 *
 * @param app The application.
 * @param icon The image to have represent the window's icon.
 */
void pntr_app_platform_set_icon(pntr_app* app, pntr_image* icon) {
    // Save a PNG to memory.
    unsigned int imageSize;
    unsigned char* imageData = pntr_save_image_to_memory(icon, PNTR_IMAGE_TYPE_PNG, &imageSize);
    if (imageData == NULL) {
        return;
    }

    // Encode it as base64.
    size_t iconSize = b64_encoded_size(imageSize);
    char* iconData = (char*)pntr_load_memory(iconSize + (size_t)1);
    if (iconData == NULL) {
        pntr_unload_memory(imageData);
        return;
    }

    size_t encodedSize = b64_encode(iconData, imageData, imageSize);
    if (encodedSize == 0) {
        pntr_unload_memory(imageData);
        pntr_unload_memory(iconData);
        return;
    }
    pntr_unload_memory(imageData);

    // Null-terminate the string.
    iconData[iconSize] = '\0';

    // Tell JavaScript to add the link element.
    pntr_app_emscripten_set_icon(app, icon->width, icon->height, (char*)iconData);
    pntr_unload_memory(iconData);
}
#endif

#ifndef PNTR_APP_SET_TITLE
#define PNTR_APP_SET_TITLE pntr_app_platform_set_title
void pntr_app_platform_set_title(pntr_app* app, const char* title) {
    (void)app;
    emscripten_set_window_title(title);
}
#endif

#ifndef PNTR_APP_CLIPBOARD
    const char* pntr_app_platform_clipboard(pntr_app* app) {
        if (app == NULL || app->platform == NULL) {
            return NULL;
        }

        pntr_app_platform_emscripten* platform = (pntr_app_platform_emscripten*)app->platform;
        const char* text = emscripten_clipboard_get(&platform->clipboard);

        if (text == NULL || text[0] == '\0') {
            return NULL;
        }

        int length = strlen(text);
        char* output = pntr_load_memory(length + 1);
        if (output == NULL) {
            return NULL;
        }

        memcpy((void*)output, text, length);
        output[length] = '\0';
        return output;
    }
    #define PNTR_APP_CLIPBOARD pntr_app_platform_clipboard
#endif

#ifndef PNTR_APP_SET_CLIPBOARD
    void pntr_app_platform_set_clipboard(pntr_app* app, const char* text) {
        if (app == NULL || app->platform == NULL) {
            return;
        }

        pntr_app_platform_emscripten* platform = (pntr_app_platform_emscripten*)app->platform;
        emscripten_clipboard_set(&platform->clipboard, text);
    }
    #define PNTR_APP_SET_CLIPBOARD pntr_app_platform_set_clipboard
#endif

#endif  // PNTR_APP_WEB_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_WEB
