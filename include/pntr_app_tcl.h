/**
 * pntr_app_tcl: Runs the application without a window, driven by a Tcl script.
 *
 * The script comes from a file, given like `my_app steps.tcl` or with --script=FILE, or from stdin. It's Tcl, run by
 * [pntr_tcl](https://github.com/RobLoach/pntr_tcl), with the screen as its image. So along with Tcl's
 * set, proc, foreach, format and the rest, it has pntr_tcl's commands to draw on, check and save
 * the screen, like `assert pixel`, `assert image` and `screenshot`. The application's own logs go
 * to stderr, and `puts` goes to stdout, or to stderr when the commands come from stdin.
 *
 * Nothing advances on its own: update() only runs when a command asks for frames, so the same
 * script always produces the same pixels.
 *
 *     --script=FILE                      Run the script in a file, rather than stdin. Errors
 *                                        say where they are, like "steps.tcl:12: ...".
 *     --update                           Have assert image save the screen as the image instead.
 *     --limit=COMMANDS                   The most commands the script, or each command from stdin,
 *                                        can run, 1000000 unless it says otherwise, or 0 for no
 *                                        limit, so one that never ends, like while 1 {}, fails.
 *     FILE.tcl ARG ...                   Run the script in a file, like Tcl's tclsh. The arguments after
 *                                        it are the script's $argv, with $argc of them, and aren't
 *                                        given to the application, so the options above come first.
 *     -- ARG ...                         The script's arguments, when using --script or stdin.
 *
 * A script file stops at the first error, unless it's caught with catch. From stdin, each command
 * runs as soon as it's complete, or when the input ends, so another program can drive the
 * application: each replies with exactly one line, which is its result, or "error: stdin:3: ..."
 * without stopping. Backslashes and newlines in a reply are escaped as \\ and \n, and puts goes to
 * stderr, so every line on stdout is a reply. Either way, the exit code is 1 if anything failed.
 *
 * When update() returns false to close the application, the commands after it still run, to check how
 * it ended, but asking for more frames is an error, so a script that expected more of them fails.
 *
 * The application's commands are:
 *
 * Frames
 *     frame ?count?                      Run update() count times, 1 by default, and return how many frames have run.
 *     seconds seconds                    Run update() for the given time, at the application's fps.
 *     fps ?fps?                          Get or set the frames per second, which sets the time step.
 *     until frames script                Run frames until the script passes, like {assert pixel 10 10 white},
 *                                        failing if it still doesn't after the frames. It passes when it
 *                                        succeeds without returning false, so {expr {[frame 0] > 40}} works too.
 *     size ?width height ?color??        Get the screen size, or resize it, keeping its pixels at the top left.
 *     record pattern frames              Run the frames, saving each to a file named with format, like frame%03d.png.
 *                                        A name ending in .gif saves them as one animated GIF instead.
 *     recordstart file                   Start recording the frames to an animated GIF, to record across
 *                                        other commands, like key and drag.
 *     recordstop                         Stop recording, and save the GIF.
 *     exit ?code?                        Stop the script, successfully unless the code says otherwise.
 *
 * A GIF plays at the speed it was recorded, with PNTR_APP_GIF_FPS frames a second, 30 unless
 * the application says otherwise. So it has every frame at fps 30, and every other one at 60.
 *
 * Keyboard
 *     key key                            Tap a key, like enter, a, or shift+down, ignoring case. Takes two frames.
 *     keydown key                        Press a key, without running a frame.
 *     keyup key                          Release a key, without running a frame.
 *     type text                          Tap a key for each character, holding shift for capitals and
 *                                        symbols like ! and :, like on a US keyboard. Takes two
 *                                        frames per character.
 *
 * Mouse
 *     mouse ?x y?                        Get the mouse position, or move it.
 *     click ?x y? ?button?               Tap a mouse button: left, right, middle, x1 or x2. Takes two frames.
 *     mousedown ?button?                 Press a mouse button, without running a frame.
 *     mouseup ?button?                   Release a mouse button, without running a frame.
 *     drag x1 y1 x2 y2 ?frames? ?button? Press at the start, move to the end over the frames, then release.
 *     wheel y ?x?                        Scroll the mouse wheel.
 *     cursor ?color?                     Draw a mouse pointer at the mouse position, unless the application hid it.
 *     mouseshown                         Whether the application shows the mouse cursor, 1 or 0.
 *
 * Gamepad
 *     gamepad button ?index?             Tap a gamepad button, like a, start, or lb. Takes two frames.
 *     gamepaddown button ?index?         Press a gamepad button, without running a frame.
 *     gamepadup button ?index?           Release a gamepad button, without running a frame.
 *
 *     hold key key frames                Hold the input down for the frames, then release it.
 *     hold mouse button frames
 *     hold gamepad button frames ?index?
 *
 * Events, with files relative to the script, like pntr_tcl's
 *     drop file                          Drop a file onto the application.
 *     save file                          Save the application's state to a file.
 *     load file                          Load the application's state from a file.
 *     reset                              Reset the application.
 *     cheat code ?index? ?on|off?        Enable or disable a cheat code.
 *     cheatreset                         Clear all cheats.
 *     clipboard ?text?                   Get or set the clipboard text.
 *     title                              Get the window title.
 *     seed seed                          Set the random seed. The application's random numbers are also what
 *                                        expr's rand() gives, and srand() sets the same seed.
 *
 * Sound, which makes no noise, but plays like it, with sounds that aren't looping playing until the
 * end of the frame after they start.
 *     sounds                             How many sounds are playing.
 *     soundsplayed                       How many times a sound has started playing.
 *
 * Applications add their own commands to pntr_app_tcl()'s interpreter, usually in init().
 *
 * @code
 * static TCL_Result get_score(TCL* tcl, int argc, const char* argv[], void* userdata) {
 *     return TCL_SetResultInt(tcl, score);
 * }
 *
 * bool Init(pntr_app* app) {
 *     return TCL_CreateCommand(pntr_app_tcl(app)->tcl, "score", get_score, NULL, NULL) == TCL_OK;
 * }
 * @endcode
 *
 * @code
 * # steps.tcl
 * frame
 * key down
 * until 60 {expr {[score] > 0}}
 * screenshot out.png
 * @endcode
 *
 * @code
 * ./my_app_script --script=steps.tcl
 * printf 'frame\nkey down\nscreenshot out.png\n' | ./my_app_script
 * @endcode
 */
#ifdef PNTR_APP_TCL
#ifndef PNTR_APP_TCL_H__
#define PNTR_APP_TCL_H__

// Platform capabilities, reported by pntr_app_has_feature().
// No window title or icon.
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD
#define PNTR_APP_HAS_CHEAT

// The clipboard is the text the core keeps, as there's no system clipboard to share it with.
#ifndef PNTR_APP_CLIPBOARD
    #define PNTR_APP_CLIPBOARD(app) ((void)(app), (const char*)NULL)
#endif
#ifndef PNTR_APP_SET_CLIPBOARD
    #define PNTR_APP_SET_CLIPBOARD(app, text) ((void)(app), (void)(text))
#endif

// The TCL platform runs its own loop, running the script's commands between frames.
#ifndef PNTR_APP_NO_ENTRY
    #define PNTR_APP_NO_ENTRY
#endif

// pntr_tcl.h, from https://github.com/RobLoach/pntr_tcl, which needs to be on the include path. Its
// implementation is added after pntr's, in pntr_app.h.
#ifndef PNTR_APP_PNTR_TCL_H
    #define PNTR_APP_PNTR_TCL_H "pntr_tcl.h"
#endif
#include PNTR_APP_PNTR_TCL_H

/**
 * Private state for the TCL platform, stored in pntr_app::platform.
 */
typedef struct pntr_app_tcl_platform {
    pntr_tcl* tcl; /** The interpreter, with the screen as its image. */
    int frame; /** How many frames have run. */
    bool closed; /** The application closed, by returning false from update(). */
    bool stopped; /** The script called exit. */
    int exitCode; /** The exit code given to exit. */
    bool mouseHidden; /** The application hid the mouse cursor, with pntr_app_show_mouse(). */
    struct pntr_app_tcl_sound* sounds; /** The loaded sounds. */
    int soundsPlayed; /** How many times a sound has started playing. */
} pntr_app_tcl_platform;

/**
 * Gets the Tcl interpreter that drives the application, which only the TCL platform has.
 *
 * Use it in init() to add the application's own commands, with TCL_CreateCommand() on its tcl.
 *
 * @param app The application to act on.
 *
 * @return The pntr_tcl, or NULL when the application isn't running.
 */
PNTR_APP_API pntr_tcl* pntr_app_tcl(pntr_app* app);

#endif  // PNTR_APP_TCL_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_TCL_IMPLEMENTATION_ONCE
#define PNTR_APP_TCL_IMPLEMENTATION_ONCE

#include <stdio.h> // fgets(), printf()
#include <stdlib.h> // strtol(), malloc()
#include <string.h> // strcmp(), strncmp(), memcpy()

bool pntr_app_platform_events(pntr_app* app) {
    // Input is pushed by the commands, between frames.
    return app != NULL;
}

bool pntr_app_platform_render(pntr_app* app) {
    // There's no display. The screen is kept as-is, for the commands to check.
    return app != NULL && app->screen != NULL;
}

bool pntr_app_platform_update_delta_time(pntr_app* app) {
    // A fixed time step, rather than the clock, so that runs are repeatable.
    app->deltaTime = 1.0f / (float)(app->fps > 0 ? app->fps : 60);
    return true;
}

bool pntr_app_platform_set_size(pntr_app* app, int width, int height) {
    // pntr_app_set_size() swaps the new pixels into the same screen, so the script's image stays valid.
    (void)app;
    (void)width;
    (void)height;
    return true;
}

#ifndef PNTR_APP_LOG
    #define PNTR_APP_LOG pntr_app_tcl_log
    /**
     * Logs to stderr, keeping stdout for the script's output.
     */
    void pntr_app_tcl_log(pntr_app_log_type type, const char* message) {
        #ifdef NDEBUG
            if (type == PNTR_APP_LOG_DEBUG) {
                return;
            }
        #else
            (void)type;
        #endif
        fprintf(stderr, "%s\n", message);
    }
#endif

// Sound

/**
 * A sound, which makes no noise, but plays like one, so that scripts can check what's playing.
 */
typedef struct pntr_app_tcl_sound {
    struct pntr_app_tcl_sound* next; /** The next loaded sound. */
    pntr_app_tcl_platform* platform; /** The platform it's loaded on, or NULL once that's closed. */
    bool playing; /** Whether it's playing. */
    bool loop; /** Whether it plays until it's stopped. */
    int frames; /** The frames left for a sound that isn't looping, as there's no audio to run out. */
    float volume; /** The volume, from 0 to 1. */
} pntr_app_tcl_sound;

#ifndef PNTR_APP_LOAD_SOUND_FROM_MEMORY
#define PNTR_APP_LOAD_SOUND_FROM_MEMORY pntr_app_tcl_load_sound_from_memory
pntr_sound* pntr_app_tcl_load_sound_from_memory(pntr_app* app, pntr_app_sound_type type, unsigned char* data, unsigned int dataSize) {
    (void)dataSize;
    // The sound owns the data from here, which isn't needed to play it.
    pntr_unload_file(data);
    if (type != PNTR_APP_SOUND_TYPE_WAV && type != PNTR_APP_SOUND_TYPE_OGG) {
        return pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
    }
    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)app->platform;
    if (platform == NULL) {
        return pntr_set_error(PNTR_ERROR_FAILED_TO_OPEN);
    }
    pntr_app_tcl_sound* sound = (pntr_app_tcl_sound*)pntr_load_memory(sizeof(pntr_app_tcl_sound));
    if (sound == NULL) {
        return NULL;
    }
    memset(sound, 0, sizeof(pntr_app_tcl_sound));
    sound->volume = 1.0f;
    sound->platform = platform;
    sound->next = platform->sounds;
    platform->sounds = sound;
    return sound;
}
#endif

#ifndef PNTR_APP_UNLOAD_SOUND
#define PNTR_APP_UNLOAD_SOUND pntr_app_tcl_unload_sound
void pntr_app_tcl_unload_sound(pntr_sound* sound) {
    pntr_app_tcl_sound* audio = (pntr_app_tcl_sound*)sound;
    if (audio->platform != NULL) {
        pntr_app_tcl_sound** link = &audio->platform->sounds;
        while (*link != audio) {
            link = &(*link)->next;
        }
        *link = audio->next;
    }
    pntr_unload_memory(audio);
}
#endif

#ifndef PNTR_APP_PLAY_SOUND
#define PNTR_APP_PLAY_SOUND pntr_app_tcl_play_sound
void pntr_app_tcl_play_sound(pntr_sound* sound, bool loop) {
    pntr_app_tcl_sound* audio = (pntr_app_tcl_sound*)sound;
    audio->playing = true;
    audio->loop = loop;
    // Played during a frame, a sound is still playing in the frame after it.
    audio->frames = 2;
    if (audio->platform != NULL) {
        audio->platform->soundsPlayed++;
    }
}
#endif

#ifndef PNTR_APP_STOP_SOUND
#define PNTR_APP_STOP_SOUND pntr_app_tcl_stop_sound
void pntr_app_tcl_stop_sound(pntr_sound* sound) {
    ((pntr_app_tcl_sound*)sound)->playing = false;
}
#endif

#ifndef PNTR_APP_SOUND_PLAYING
#define PNTR_APP_SOUND_PLAYING pntr_app_tcl_sound_playing
bool pntr_app_tcl_sound_playing(pntr_sound* sound) {
    return ((pntr_app_tcl_sound*)sound)->playing;
}
#endif

#ifndef PNTR_APP_SET_VOLUME
#define PNTR_APP_SET_VOLUME pntr_app_tcl_set_volume
void pntr_app_tcl_set_volume(pntr_sound* sound, float volume) {
    ((pntr_app_tcl_sound*)sound)->volume = volume;
}
#endif

/**
 * Ends a frame for the sounds, finishing the ones that aren't looping once their frames are up.
 */
static void _pntr_app_tcl_sounds_frame(pntr_app_tcl_platform* platform) {
    for (pntr_app_tcl_sound* sound = platform->sounds; sound != NULL; sound = sound->next) {
        if (sound->playing && !sound->loop && --sound->frames <= 0) {
            sound->playing = false;
        }
    }
}

#ifndef PNTR_APP_SHOW_MOUSE
#define PNTR_APP_SHOW_MOUSE pntr_app_tcl_show_mouse
/**
 * Remembers whether the mouse cursor is shown, for the cursor and mouseshown commands.
 */
bool pntr_app_tcl_show_mouse(pntr_app* app, bool show) {
    if (app->platform == NULL) {
        return false;
    }
    ((pntr_app_tcl_platform*)app->platform)->mouseHidden = !show;
    return true;
}
#endif

PNTR_APP_API pntr_tcl* pntr_app_tcl(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return NULL;
    }
    return ((pntr_app_tcl_platform*)app->platform)->tcl;
}

static pntr_app* _pntr_app_tcl_app(TCL* tcl) {
    return (pntr_app*)pntr_tcl_get(tcl)->userData;
}

// expr's rand() and srand() use the application's random numbers. From 0 up to but not including 1,
// which pntr_app_random_float() could round up to.
#if !defined(MICROTCL_RAND) && !defined(MICROTCL_SRAND)
    #define MICROTCL_RAND(tcl) ((float)pntr_app_random(_pntr_app_tcl_app(tcl), 0, 0x7FFFFF) / 8388608.0f)
    #define MICROTCL_SRAND(tcl, seed) pntr_app_random_set_seed(_pntr_app_tcl_app(tcl), (uint64_t)(int64_t)(seed))
#endif

static pntr_app_tcl_platform* _pntr_app_tcl_platform(TCL* tcl) {
    return (pntr_app_tcl_platform*)_pntr_app_tcl_app(tcl)->platform;
}

/**
 * Stops the script, with an error that main() knows isn't a failure. The command limit goes down
 * to one, so that the script can't catch being stopped and carry on: MicroTCL's command limit
 * stops it at the next command, which catch can't catch.
 */
static TCL_Result _pntr_app_tcl_stop(TCL* tcl) {
    _pntr_app_tcl_platform(tcl)->stopped = true;
    TCL_SetCommandLimit(tcl, 1);
    return TCL_Error(tcl, "the application stopped");
}

/**
 * Checks that the application can still run frames, for the commands that need them.
 */
static TCL_Result _pntr_app_tcl_check_open(TCL* tcl) {
    return _pntr_app_tcl_platform(tcl)->closed ? TCL_Error(tcl, "the application closed") : TCL_OK;
}

/**
 * Runs frames: update(), then roll the input state over now that update() has seen it. There are
 * no more once the application closes, so that a command that closes it still finishes.
 */
static void _pntr_app_tcl_frames(TCL* tcl, int count) {
    pntr_app* app = _pntr_app_tcl_app(tcl);
    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)app->platform;
    for (int i = 0; i < count && !platform->closed && !platform->stopped; i++) {
        pntr_app_platform_update_delta_time(app);
        if (app->update != NULL) {
            pntr_app_update_fps(app);
            if (!app->update(app, app->screen)) {
                // The application asked to close.
                platform->closed = true;
            }
        }
        pntr_app_record_frame(app);
        pntr_app_platform_render(app);
        pntr_app_pre_events(app);
        _pntr_app_tcl_sounds_frame(platform);
        platform->frame++;
    }
}

/**
 * An event of the given type, for the application, to fill in and process.
 */
static pntr_app_event _pntr_app_tcl_event_of(pntr_app* app, pntr_app_event_type type) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = type;
    return event;
}

static bool _pntr_app_tcl_is_modifier(pntr_app_key key) {
    return key >= PNTR_APP_KEY_LEFT_SHIFT && key <= PNTR_APP_KEY_RIGHT_SUPER;
}

/**
 * Which keys of a combination like "shift+down" to press or release.
 */
typedef enum _pntr_app_tcl_keys {
    _PNTR_APP_TCL_KEYS_ALL,
    _PNTR_APP_TCL_KEYS_MAIN, /** All but the modifiers, like down in "shift+down", or all of "shift". */
    _PNTR_APP_TCL_KEYS_MODIFIERS, /** The modifiers of another key, like shift in "shift+down". */
} _pntr_app_tcl_keys;

/**
 * Presses or releases a key combination like "shift+down". Modifiers are pressed first, and
 * released last.
 *
 * @return False if any of the keys are unknown, or there are more than 8, in which case nothing is pushed.
 */
static bool _pntr_app_tcl_push_keys(pntr_app* app, const char* combo, bool down, _pntr_app_tcl_keys which) {
    pntr_app_key keys[8];
    int count = 0;
    bool onlyModifiers = true;
    const char* start = combo;
    while (start != NULL && *start != '\0') {
        // More keys than can be held at once fails, rather than leaving some out.
        if (count == (int)(sizeof(keys) / sizeof(keys[0]))) {
            return false;
        }

        // Split on +, except for a lone "+".
        const char* plus = strchr(start + 1, '+');
        size_t length = (plus != NULL) ? (size_t)(plus - start) : strlen(start);
        char name[32];
        if (length == 0 || length >= sizeof(name)) {
            return false;
        }
        memcpy(name, start, length);
        name[length] = '\0';
        keys[count] = pntr_app_key_from_name(name);
        if (keys[count] == PNTR_APP_KEY_INVALID) {
            return false;
        }
        onlyModifiers = onlyModifiers && _pntr_app_tcl_is_modifier(keys[count]);
        count++;
        start = (plus != NULL) ? plus + 1 : NULL;
    }
    if (count == 0) {
        return false;
    }

    pntr_app_event event = _pntr_app_tcl_event_of(app, down ? PNTR_APP_EVENTTYPE_KEY_DOWN : PNTR_APP_EVENTTYPE_KEY_UP);
    for (int i = 0; i < count; i++) {
        event.key = keys[down ? i : count - 1 - i];
        bool modifier = !onlyModifiers && _pntr_app_tcl_is_modifier(event.key);
        if ((which == _PNTR_APP_TCL_KEYS_MAIN && modifier) || (which == _PNTR_APP_TCL_KEYS_MODIFIERS && !modifier)) {
            continue;
        }
        pntr_app_process_event(app, &event);
    }
    return true;
}

static void _pntr_app_tcl_push_mouse_move(pntr_app* app, float x, float y) {
    pntr_app_event event = _pntr_app_tcl_event_of(app, PNTR_APP_EVENTTYPE_MOUSE_MOVE);
    event.mouseX = x;
    event.mouseY = y;
    pntr_app_process_event(app, &event);
}

static void _pntr_app_tcl_push_mouse_button(pntr_app* app, pntr_app_mouse_button button, bool down) {
    pntr_app_event event = _pntr_app_tcl_event_of(app, down ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP);
    event.mouseButton = button;
    pntr_app_process_event(app, &event);
}

/**
 * A count from an argument, like a number of frames, which can't be below the minimum.
 */
static TCL_Result _pntr_app_tcl_count(TCL* tcl, const char* text, const char* name, int minimum, int* count) {
    if (pntr_tcl_get_int(tcl, text, count) != TCL_OK) {
        return TCL_ERROR;
    }
    if (*count < minimum) {
        return TCL_Error(tcl, (minimum > 0) ? "%s must be positive" : "%s can't be negative", name);
    }
    return TCL_OK;
}

/**
 * Moves the mouse to the position in two arguments, like x and y.
 */
static TCL_Result _pntr_app_tcl_point(TCL* tcl, const char* argv[]) {
    float x = 0.0f;
    float y = 0.0f;
    if (TCL_ParseFloat(tcl, argv[0], &x) != TCL_OK || TCL_ParseFloat(tcl, argv[1], &y) != TCL_OK) {
        return TCL_ERROR;
    }
    _pntr_app_tcl_push_mouse_move(_pntr_app_tcl_app(tcl), x, y);
    return TCL_OK;
}

/**
 * Presses or releases a key, mouse or gamepad input.
 */
static TCL_Result _pntr_app_tcl_push_input(TCL* tcl, const char* device, const char* name, int gamepad, bool down) {
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (strcmp(device, "key") == 0) {
        return _pntr_app_tcl_push_keys(app, name, down, _PNTR_APP_TCL_KEYS_ALL) ? TCL_OK : TCL_Error(tcl, "unknown key \"%s\"", name);
    }
    if (strcmp(device, "mouse") == 0) {
        pntr_app_mouse_button button = pntr_app_mouse_button_from_name(name);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return TCL_Error(tcl, "unknown mouse button \"%s\", use left, right, middle, x1 or x2", name);
        }
        _pntr_app_tcl_push_mouse_button(app, button, down);
        return TCL_OK;
    }

    pntr_app_gamepad_button button = pntr_app_gamepad_button_from_name(name);
    if (button == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
        return TCL_Error(tcl, "unknown gamepad button \"%s\"", name);
    }
    if (gamepad < 0 || gamepad >= PNTR_APP_MAX_GAMEPADS) {
        return TCL_Error(tcl, "gamepad index must be from 0 to %d", PNTR_APP_MAX_GAMEPADS - 1);
    }
    pntr_app_event event = _pntr_app_tcl_event_of(app, down ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP);
    event.gamepad = gamepad;
    event.gamepadButton = button;
    pntr_app_process_event(app, &event);
    return TCL_OK;
}

/**
 * Releases an input after a frame. Modifiers like shift stay held through that frame, so the
 * application sees "down released while shift is held" for "shift+down", and are released after. On
 * their own, they're released before it, like any other key.
 */
static TCL_Result _pntr_app_tcl_release(TCL* tcl, const char* device, const char* name, int gamepad) {
    if (strcmp(device, "key") == 0) {
        pntr_app* app = _pntr_app_tcl_app(tcl);
        _pntr_app_tcl_push_keys(app, name, false, _PNTR_APP_TCL_KEYS_MAIN);
        _pntr_app_tcl_frames(tcl, 1);
        _pntr_app_tcl_push_keys(app, name, false, _PNTR_APP_TCL_KEYS_MODIFIERS);
        return TCL_OK;
    }
    _pntr_app_tcl_push_input(tcl, device, name, gamepad, false);
    _pntr_app_tcl_frames(tcl, 1);
    return TCL_OK;
}

/**
 * Presses an input and runs the frames.
 */
static TCL_Result _pntr_app_tcl_press(TCL* tcl, const char* device, const char* name, int gamepad, int frames) {
    if (_pntr_app_tcl_check_open(tcl) != TCL_OK || _pntr_app_tcl_push_input(tcl, device, name, gamepad, true) != TCL_OK) {
        return TCL_ERROR;
    }
    _pntr_app_tcl_frames(tcl, frames);
    return TCL_OK;
}

/**
 * Taps an input: pressed for a frame, then released for a frame.
 */
static TCL_Result _pntr_app_tcl_tap(TCL* tcl, const char* device, const char* name, int gamepad) {
    if (_pntr_app_tcl_press(tcl, device, name, gamepad, 1) != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_release(tcl, device, name, gamepad);
}

// Frames

static TCL_Result _pntr_app_tcl_frame(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    int count = 1;
    if (TCL_CheckArgs(tcl, argc, 0, 1, "frame ?count?") != TCL_OK ||
        (argc > 1 && _pntr_app_tcl_count(tcl, argv[1], "count", 0, &count) != TCL_OK) ||
        (count > 0 && _pntr_app_tcl_check_open(tcl) != TCL_OK)) {
        return TCL_ERROR;
    }
    _pntr_app_tcl_frames(tcl, count);
    return TCL_SetResultInt(tcl, _pntr_app_tcl_platform(tcl)->frame);
}

static TCL_Result _pntr_app_tcl_fps(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app* app = _pntr_app_tcl_app(tcl);
    int fps = app->fps;
    if (TCL_CheckArgs(tcl, argc, 0, 1, "fps ?fps?") != TCL_OK ||
        (argc > 1 && _pntr_app_tcl_count(tcl, argv[1], "fps", 1, &fps) != TCL_OK)) {
        return TCL_ERROR;
    }
    app->fps = fps;
    return TCL_SetResultInt(tcl, app->fps);
}

static TCL_Result _pntr_app_tcl_size(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app* app = _pntr_app_tcl_app(tcl);
    int width = 0;
    int height = 0;
    pntr_color fill = PNTR_BLANK;
    if (argc > 1 && (TCL_CheckArgs(tcl, argc, 2, 3, "size ?width height ?color??") != TCL_OK ||
        _pntr_app_tcl_count(tcl, argv[1], "width", 1, &width) != TCL_OK ||
        _pntr_app_tcl_count(tcl, argv[2], "height", 1, &height) != TCL_OK ||
        (argc > 3 && pntr_tcl_get_color(tcl, argv[3], &fill) != TCL_OK))) {
        return TCL_ERROR;
    }

    // Not pntr_app_set_size(), which scales the screen's pixels. Like pntr_tcl's size, this keeps
    // them at the top left, resizing the canvas in place, so the image the script draws on stays
    // valid. The platform is still asked first, as pntr_app_set_size() does.
    if (argc > 1) {
        if (!pntr_app_platform_set_size(app, width, height) || !pntr_image_resize_canvas(app->screen, width, height, 0, 0, fill)) {
            return TCL_Error(tcl, "couldn't resize to %dx%d", width, height);
        }
        app->width = app->screen->width;
        app->height = app->screen->height;
    }
    return TCL_SetResultFormat(tcl, "%d %d", app->screen->width, app->screen->height);
}

/**
 * Whether an error is from a typo or a missing argument, which won't start passing by waiting.
 */
static bool _pntr_app_tcl_hopeless(const char* error) {
    return strncmp(error, "invalid command name", 20) == 0 || strncmp(error, "wrong # args", 12) == 0;
}

static TCL_Result _pntr_app_tcl_until(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    int frames = 0;
    if (TCL_CheckArgs(tcl, argc, 2, 2, "until frames script") != TCL_OK || _pntr_app_tcl_count(tcl, argv[1], "frames", 0, &frames) != TCL_OK) {
        return TCL_ERROR;
    }

    // The script passes when it succeeds without returning false, like {assert pixel 10 10 white}.
    char last[256];
    TCL_Result result = TCL_OK;
    pntr_app_tcl_platform* platform = _pntr_app_tcl_platform(tcl);
    for (int i = 0;; i++) {
        result = TCL_Eval(tcl, argv[2]);
        if (platform->stopped) {
            return _pntr_app_tcl_stop(tcl);
        }
        snprintf(last, sizeof(last), "%s", TCL_GetResult(tcl));
        int truth = 1;
        if (result == TCL_OK && (last[0] == '\0' || TCL_ParseBoolean(tcl, last, &truth) != TCL_OK || truth)) {
            return TCL_SetResult(tcl, "");
        }

        if ((result == TCL_ERROR && _pntr_app_tcl_hopeless(last)) || i == frames) {
            break;
        }
        if (platform->closed) {
            TCL_Eval(tcl, "");
            return _pntr_app_tcl_check_open(tcl);
        }
        _pntr_app_tcl_frames(tcl, 1);
    }

    // A failed evaluation keeps the line within the script it evaluated, so clear it, for the
    // error to be on the line of until.
    TCL_Eval(tcl, "");
    if (result != TCL_OK) {
        return _pntr_app_tcl_hopeless(last) ? TCL_Error(tcl, "%s", last) : TCL_Error(tcl, "still failing after %d frames: %s", frames, last);
    }
    return TCL_Error(tcl, "still false after %d frames", frames);
}

static TCL_Result _pntr_app_tcl_exit(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    int code = 0;
    if (TCL_CheckArgs(tcl, argc, 0, 1, "exit ?code?") != TCL_OK || (argc > 1 && pntr_tcl_get_int(tcl, argv[1], &code) != TCL_OK)) {
        return TCL_ERROR;
    }
    // The system only keeps the lowest 8 bits, so 256 would be a success.
    if (code < 0 || code > 255) {
        return TCL_Error(tcl, "exit code must be from 0 to 255");
    }
    _pntr_app_tcl_platform(tcl)->exitCode = code;
    return _pntr_app_tcl_stop(tcl);
}

// Keyboard

static TCL_Result _pntr_app_tcl_key_tap(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "key key") != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_tap(tcl, "key", argv[1], 0);
}

/**
 * keydown and keyup.
 */
static TCL_Result _pntr_app_tcl_keydown(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    bool down = strcmp(argv[0], "keydown") == 0;
    if (TCL_CheckArgs(tcl, argc, 1, 1, down ? "keydown key" : "keyup key") != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_push_input(tcl, "key", argv[1], 0, down);
}

/**
 * The key that types a character with shift held on a US keyboard, like 1 for !, or 0 for none.
 */
static char _pntr_app_tcl_shifted(char c) {
    static const char shifted[] = "!@#$%^&*()_+{}|:\"<>?~";
    static const char keys[] = "1234567890-=[]\\;',./`";
    for (int i = 0; shifted[i] != '\0'; i++) {
        if (shifted[i] == c) {
            return keys[i];
        }
    }
    return 0;
}

/**
 * The key that types a character, like "a", or "shift+1" for !, holding shift for capitals and
 * symbols like on a US keyboard.
 *
 * @return False when there's no key for it.
 */
static bool _pntr_app_tcl_type_key(char c, char name[8]) {
    char shifted = _pntr_app_tcl_shifted(c);
    if (shifted != 0 || (c >= 'A' && c <= 'Z')) {
        snprintf(name, 8, "shift+%c", (shifted != 0) ? shifted : c);
        return true;
    }
    name[0] = c;
    name[1] = '\0';
    return pntr_app_key_from_name(name) != PNTR_APP_KEY_INVALID;
}

static TCL_Result _pntr_app_tcl_type(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "type text") != TCL_OK) {
        return TCL_ERROR;
    }
    // Every character is checked first, so that nothing is typed when one of them can't be.
    char name[8];
    for (const char* c = argv[1]; *c != '\0'; c++) {
        if (!_pntr_app_tcl_type_key(*c, name)) {
            return TCL_Error(tcl, "there's no key for \"%c\"", *c);
        }
    }
    for (const char* c = argv[1]; *c != '\0'; c++) {
        _pntr_app_tcl_type_key(*c, name);
        // Closing partway through leaves characters that the application never gets, which fails.
        if (_pntr_app_tcl_tap(tcl, "key", name, 0) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

// Mouse

static TCL_Result _pntr_app_tcl_mouse(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (argc != 1 && (TCL_CheckArgs(tcl, argc, 2, 2, "mouse ?x y?") != TCL_OK || _pntr_app_tcl_point(tcl, argv + 1) != TCL_OK)) {
        return TCL_ERROR;
    }
    return TCL_SetResultFormat(tcl, "%d %d", (int)app->mouseX, (int)app->mouseY);
}

static TCL_Result _pntr_app_tcl_click(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 0, 3, "click ?x y? ?button?") != TCL_OK) {
        return TCL_ERROR;
    }

    // An optional position comes first, then the optional button.
    const char* button = (argc == 2) ? argv[1] : (argc == 4) ? argv[3] : "left";
    if (argc >= 3 && _pntr_app_tcl_point(tcl, argv + 1) != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_tap(tcl, "mouse", button, 0);
}

/**
 * mousedown and mouseup.
 */
static TCL_Result _pntr_app_tcl_mousedown(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    bool down = strcmp(argv[0], "mousedown") == 0;
    if (TCL_CheckArgs(tcl, argc, 0, 1, down ? "mousedown ?button?" : "mouseup ?button?") != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_push_input(tcl, "mouse", (argc > 1) ? argv[1] : "left", 0, down);
}

static TCL_Result _pntr_app_tcl_drag(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
    int frames = 10;
    if (TCL_CheckArgs(tcl, argc, 4, 6, "drag x1 y1 x2 y2 ?frames? ?button?") != TCL_OK ||
        TCL_ParseFloat(tcl, argv[1], &x1) != TCL_OK || TCL_ParseFloat(tcl, argv[2], &y1) != TCL_OK ||
        TCL_ParseFloat(tcl, argv[3], &x2) != TCL_OK || TCL_ParseFloat(tcl, argv[4], &y2) != TCL_OK ||
        (argc > 5 && _pntr_app_tcl_count(tcl, argv[5], "frames", 1, &frames) != TCL_OK)) {
        return TCL_ERROR;
    }
    const char* button = (argc > 6) ? argv[6] : "left";

    pntr_app* app = _pntr_app_tcl_app(tcl);
    _pntr_app_tcl_push_mouse_move(app, x1, y1);
    if (_pntr_app_tcl_press(tcl, "mouse", button, 0, 1) != TCL_OK) {
        return TCL_ERROR;
    }
    for (int i = 1; i <= frames; i++) {
        float t = (float)i / (float)frames;
        _pntr_app_tcl_push_mouse_move(app, x1 + (x2 - x1) * t, y1 + (y2 - y1) * t);
        _pntr_app_tcl_frames(tcl, 1);
    }
    return _pntr_app_tcl_release(tcl, "mouse", button, 0);
}

static TCL_Result _pntr_app_tcl_mouseshown(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argv;
    (void)userdata;
    if (argc != 1) {
        return TCL_WrongArgs(tcl, "mouseshown");
    }
    return TCL_SetResultInt(tcl, _pntr_app_tcl_platform(tcl)->mouseHidden ? 0 : 1);
}

static TCL_Result _pntr_app_tcl_wheel(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app_event event = _pntr_app_tcl_event_of(_pntr_app_tcl_app(tcl), PNTR_APP_EVENTTYPE_MOUSE_WHEEL);
    if (TCL_CheckArgs(tcl, argc, 1, 2, "wheel y ?x?") != TCL_OK || pntr_tcl_get_int(tcl, argv[1], &event.mouseWheel) != TCL_OK ||
        (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &event.mouseWheelX) != TCL_OK)) {
        return TCL_ERROR;
    }
    pntr_app_process_event(event.app, &event);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_cursor(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_color color = PNTR_WHITE;
    if (TCL_CheckArgs(tcl, argc, 0, 1, "cursor ?color?") != TCL_OK || (argc > 1 && pntr_tcl_get_color(tcl, argv[1], &color) != TCL_OK)) {
        return TCL_ERROR;
    }

    // An arrow pointing up and to the left, with a dark outline so it shows on any background,
    // unless the application hid it.
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (_pntr_app_tcl_platform(tcl)->mouseHidden) {
        return TCL_OK;
    }
    int x = (int)app->mouseX, y = (int)app->mouseY;
    pntr_draw_triangle_fill(app->screen, x, y, x, y + 12, x + 8, y + 9, color);
    pntr_draw_line(app->screen, x, y, x, y + 12, PNTR_BLACK);
    pntr_draw_line(app->screen, x, y + 12, x + 8, y + 9, PNTR_BLACK);
    pntr_draw_line(app->screen, x + 8, y + 9, x, y, PNTR_BLACK);
    return TCL_OK;
}

// Gamepad

/**
 * gamepad, gamepaddown and gamepadup.
 */
static TCL_Result _pntr_app_tcl_gamepad(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    char usage[32];
    snprintf(usage, sizeof(usage), "%s button ?index?", argv[0]);
    int gamepad = 0;
    if (TCL_CheckArgs(tcl, argc, 1, 2, usage) != TCL_OK || (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &gamepad) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (strcmp(argv[0], "gamepad") == 0) {
        return _pntr_app_tcl_tap(tcl, "gamepad", argv[1], gamepad);
    }
    return _pntr_app_tcl_push_input(tcl, "gamepad", argv[1], gamepad, strcmp(argv[0], "gamepaddown") == 0);
}

/**
 * Holds an input down for the frames, then releases it for a frame.
 */
static TCL_Result _pntr_app_tcl_hold(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    int frames = 0;
    int gamepad = 0;
    if (TCL_CheckArgs(tcl, argc, 3, 4, "hold key|mouse|gamepad name frames ?index?") != TCL_OK) {
        return TCL_ERROR;
    }
    const char* device = argv[1];
    if (strcmp(device, "key") != 0 && strcmp(device, "mouse") != 0 && strcmp(device, "gamepad") != 0) {
        return TCL_Error(tcl, "can't hold \"%s\", use key, mouse or gamepad", device);
    }
    if (_pntr_app_tcl_count(tcl, argv[3], "frames", 1, &frames) != TCL_OK || (argc > 4 && pntr_tcl_get_int(tcl, argv[4], &gamepad) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (_pntr_app_tcl_press(tcl, device, argv[2], gamepad, frames) != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_release(tcl, device, argv[2], gamepad);
}

// Events

/**
 * The path of a file, which is relative to the script, like pntr_tcl's own files are, or to the
 * working directory for commands from stdin.
 *
 * @return The path, to free with pntr_unload_memory(), or NULL without the memory for it.
 */
static char* _pntr_app_tcl_path(TCL* tcl, const char* file) {
    const char* script = pntr_tcl_get(tcl)->fileName;
    size_t directory = 0;
    if (script != NULL && file[0] != '/' && file[0] != '\\' && !(file[0] != '\0' && file[1] == ':')) {
        for (size_t i = 0; script[i] != '\0'; i++) {
            if (script[i] == '/' || script[i] == '\\') {
                directory = i + 1;
            }
        }
    }
    size_t size = strlen(file) + 1;
    char* path = (char*)pntr_load_memory(directory + size);
    if (path == NULL) {
        return NULL;
    }
    if (directory > 0) {
        memcpy(path, script, directory);
    }
    memcpy(path + directory, file, size);
    return path;
}

/**
 * Processes an event for a file, which is relative to the script.
 *
 * @return False if the file couldn't be saved or loaded.
 */
static bool _pntr_app_tcl_file_event(TCL* tcl, pntr_app_event_type type, const char* file) {
    char* path = _pntr_app_tcl_path(tcl, file);
    if (path == NULL) {
        return false;
    }

    pntr_app_event event = _pntr_app_tcl_event_of(_pntr_app_tcl_app(tcl), type);
    bool succeeded = true;
    if (type == PNTR_APP_EVENTTYPE_FILE_DROPPED) {
        event.fileDropped = path;
        pntr_app_process_event(event.app, &event);
    }
    else {
        succeeded = pntr_app_manual_save_load_data(event.app, &event, path);
    }
    pntr_unload_memory(path);
    return succeeded;
}

static TCL_Result _pntr_app_tcl_drop(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "drop file") != TCL_OK) {
        return TCL_ERROR;
    }
    if (!_pntr_app_tcl_file_event(tcl, PNTR_APP_EVENTTYPE_FILE_DROPPED, argv[1])) {
        return TCL_Error(tcl, "couldn't drop \"%s\"", argv[1]);
    }
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_save(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "save file") != TCL_OK) {
        return TCL_ERROR;
    }
    if (!_pntr_app_tcl_file_event(tcl, PNTR_APP_EVENTTYPE_SAVE, argv[1])) {
        return TCL_Error(tcl, "couldn't save \"%s\"", argv[1]);
    }
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_load(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "load file") != TCL_OK) {
        return TCL_ERROR;
    }
    if (!_pntr_app_tcl_file_event(tcl, PNTR_APP_EVENTTYPE_LOAD, argv[1])) {
        return TCL_Error(tcl, "couldn't load \"%s\"", argv[1]);
    }
    return TCL_OK;
}

/**
 * recordstart file: starts recording the frames to an animated GIF, beside the script.
 */
static TCL_Result _pntr_app_tcl_recordstart(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "recordstart file") != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (!pntr_app_has_feature(app, PNTR_APP_FEATURE_RECORDING)) {
        return TCL_Error(tcl, "recording was left out, with PNTR_APP_NO_GIF");
    }
    if (pntr_app_recording(app)) {
        return TCL_Error(tcl, "already recording");
    }
    size_t length = strlen(argv[1]);
    const char* extension = argv[1] + ((length < 4) ? 0 : length - 4);
    if (length < 4 || extension[0] != '.' || (extension[1] | 0x20) != 'g' || (extension[2] | 0x20) != 'i' || (extension[3] | 0x20) != 'f') {
        return TCL_Error(tcl, "can't record to \"%s\", use a .gif", argv[1]);
    }
    char* path = _pntr_app_tcl_path(tcl, argv[1]);
    bool started = path != NULL && pntr_app_start_recording(app, path);
    pntr_unload_memory(path);
    return started ? TCL_OK : TCL_Error(tcl, "couldn't record to \"%s\"", argv[1]);
}

/**
 * recordstop: stops recording, and saves the GIF.
 */
static TCL_Result _pntr_app_tcl_recordstop(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    (void)argv;
    if (argc != 1) {
        return TCL_WrongArgs(tcl, "recordstop");
    }
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (!pntr_app_recording(app)) {
        return TCL_Error(tcl, "not recording");
    }
    return pntr_app_stop_recording(app) ? TCL_OK : TCL_Error(tcl, "couldn't save the recording");
}

/**
 * reset and cheatreset, which have no arguments.
 */
static TCL_Result _pntr_app_tcl_reset(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (argc != 1) {
        return TCL_WrongArgs(tcl, argv[0]);
    }
    pntr_app_event_type type = (strcmp(argv[0], "reset") == 0) ? PNTR_APP_EVENTTYPE_RESET : PNTR_APP_EVENTTYPE_CHEAT_RESET;
    pntr_app_event event = _pntr_app_tcl_event_of(_pntr_app_tcl_app(tcl), type);
    pntr_app_process_event(event.app, &event);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_cheat(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app_event event = _pntr_app_tcl_event_of(_pntr_app_tcl_app(tcl), PNTR_APP_EVENTTYPE_CHEAT);
    if (TCL_CheckArgs(tcl, argc, 1, 3, "cheat code ?index? ?on|off?") != TCL_OK || (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &event.cheatIndex) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (argc > 3 && strcmp(argv[3], "on") != 0 && strcmp(argv[3], "off") != 0) {
        return TCL_Error(tcl, "use on or off, not \"%s\"", argv[3]);
    }
    event.cheat = argv[1];
    event.cheatEnabled = argc < 4 || strcmp(argv[3], "on") == 0;
    pntr_app_process_event(event.app, &event);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_clipboard(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (TCL_CheckArgs(tcl, argc, 0, 1, "clipboard ?text?") != TCL_OK) {
        return TCL_ERROR;
    }
    if (argc > 1) {
        pntr_app_set_clipboard(app, argv[1], 0);
    }
    const char* text = pntr_app_clipboard(app);
    return TCL_SetResult(tcl, (text != NULL) ? text : "");
}

static TCL_Result _pntr_app_tcl_title(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argv;
    (void)userdata;
    if (argc != 1) {
        return TCL_WrongArgs(tcl, "title");
    }
    const char* title = pntr_app_title(_pntr_app_tcl_app(tcl));
    return TCL_SetResult(tcl, (title != NULL) ? title : "");
}

static TCL_Result _pntr_app_tcl_seed(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    int seed = 0;
    if (TCL_CheckArgs(tcl, argc, 1, 1, "seed seed") != TCL_OK || pntr_tcl_get_int(tcl, argv[1], &seed) != TCL_OK) {
        return TCL_ERROR;
    }
    // Any integer is a seed, with negative ones wrapping around, like casting them would.
    pntr_app_random_set_seed(_pntr_app_tcl_app(tcl), (uint64_t)(int64_t)seed);
    return TCL_OK;
}

// Sound

static TCL_Result _pntr_app_tcl_sounds(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (TCL_CheckArgs(tcl, argc, 0, 0, argv[0]) != TCL_OK) {
        return TCL_ERROR;
    }
    if (strcmp(argv[0], "soundsplayed") == 0) {
        return TCL_SetResultInt(tcl, _pntr_app_tcl_platform(tcl)->soundsPlayed);
    }
    int playing = 0;
    for (pntr_app_tcl_sound* sound = _pntr_app_tcl_platform(tcl)->sounds; sound != NULL; sound = sound->next) {
        playing += sound->playing ? 1 : 0;
    }
    return TCL_SetResultInt(tcl, playing);
}

bool pntr_app_platform_init(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)pntr_load_memory(sizeof(pntr_app_tcl_platform));
    if (platform == NULL) {
        return false;
    }
    memset(platform, 0, sizeof(pntr_app_tcl_platform));

    pntr_tcl* tcl = pntr_load_tcl(app->screen);
    if (tcl == NULL) {
        pntr_unload_memory(platform);
        return false;
    }
    tcl->userData = app;
    platform->tcl = tcl;
    app->platform = platform;

    static const struct {
        const char* name;
        TCL_CommandFunc func;
    } commands[] = {
        // Frames
        {"frame", _pntr_app_tcl_frame},
        {"fps", _pntr_app_tcl_fps},
        {"until", _pntr_app_tcl_until},
        {"size", _pntr_app_tcl_size},
        {"exit", _pntr_app_tcl_exit},
        {"recordstart", _pntr_app_tcl_recordstart},
        {"recordstop", _pntr_app_tcl_recordstop},

        // Keyboard
        {"key", _pntr_app_tcl_key_tap},
        {"keydown", _pntr_app_tcl_keydown},
        {"keyup", _pntr_app_tcl_keydown},
        {"type", _pntr_app_tcl_type},

        // Mouse
        {"mouse", _pntr_app_tcl_mouse},
        {"click", _pntr_app_tcl_click},
        {"mousedown", _pntr_app_tcl_mousedown},
        {"mouseup", _pntr_app_tcl_mousedown},
        {"drag", _pntr_app_tcl_drag},
        {"wheel", _pntr_app_tcl_wheel},
        {"cursor", _pntr_app_tcl_cursor},
        {"mouseshown", _pntr_app_tcl_mouseshown},

        // Gamepad
        {"gamepad", _pntr_app_tcl_gamepad},
        {"gamepaddown", _pntr_app_tcl_gamepad},
        {"gamepadup", _pntr_app_tcl_gamepad},
        {"hold", _pntr_app_tcl_hold},

        // Events
        {"drop", _pntr_app_tcl_drop},
        {"save", _pntr_app_tcl_save},
        {"load", _pntr_app_tcl_load},
        {"reset", _pntr_app_tcl_reset},
        {"cheat", _pntr_app_tcl_cheat},
        {"cheatreset", _pntr_app_tcl_reset},
        {"clipboard", _pntr_app_tcl_clipboard},
        {"title", _pntr_app_tcl_title},
        {"seed", _pntr_app_tcl_seed},

        // Sound
        {"sounds", _pntr_app_tcl_sounds},
        {"soundsplayed", _pntr_app_tcl_sounds},
    };
    bool created = true;
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        created &= TCL_CreateCommand(tcl->tcl, commands[i].name, commands[i].func, NULL, NULL) == TCL_OK;
    }

    // seconds and record, in Tcl.
    created &= TCL_Eval(tcl->tcl,
        "proc seconds {seconds} {\n"
        "    if {!($seconds > 0)} { error \"seconds must be positive\" }\n"
        "    frame [expr {max(1, round($seconds * [fps]))}]\n"
        "}\n"
        "proc record {pattern frames} {\n"
        "    if {![string is integer -strict $frames]} { error \"expected integer but got \\\"$frames\\\"\" }\n"
        "    if {$frames < 0} { error \"frames can't be negative\" }\n"
        "    if {[string match -nocase *.gif $pattern]} {\n"
        "        recordstart $pattern\n"
        "        set failed [catch {frame $frames} message]\n"
        "        recordstop\n"
        "        if {$failed} { error $message }\n"
        "        return\n"
        "    }\n"
        "    for {set i 0} {$i < $frames} {incr i} {\n"
        "        frame\n"
        "        screenshot [format $pattern $i]\n"
        "    }\n"
        "}") == TCL_OK;
    if (!created) {
        pntr_unload_tcl(tcl);
        pntr_unload_memory(platform);
        app->platform = NULL;
        return false;
    }

    // The core's fixed random seed is kept, so runs are repeatable.
    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return;
    }
    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)app->platform;
    // Sounds that are still loaded can be unloaded after the platform.
    for (pntr_app_tcl_sound* sound = platform->sounds; sound != NULL; sound = sound->next) {
        sound->platform = NULL;
    }
    pntr_unload_tcl(platform->tcl);
    pntr_unload_memory(platform);
    app->platform = NULL;
}

/**
 * Writes puts to stderr, so that stdout only has the replies.
 */
static void _pntr_app_tcl_puts_stderr(TCL* tcl, const char* text, size_t length, void* userdata) {
    (void)tcl;
    (void)userdata;
    fwrite(text, 1, length, stderr);
}

/**
 * Writes a reply on its own line, with backslashes, newlines and carriage returns escaped, so
 * that a reply is always one line.
 */
static void _pntr_app_tcl_reply(const char* text) {
    for (const char* c = text; *c != '\0'; c++) {
        switch (*c) {
            case '\\': fputs("\\\\", stdout); break;
            case '\n': fputs("\\n", stdout); break;
            case '\r': fputs("\\r", stdout); break;
            default: putchar(*c); break;
        }
    }
    putchar('\n');
}

/**
 * Runs the commands from stdin, each once it's complete, so that another program can drive the
 * application. Each command replies with one line on stdout: its result, which can be empty, or
 * "error: stdin:3: ..." when it fails, which doesn't stop the commands after it. puts goes to
 * stderr, so that it can't be mistaken for a reply.
 *
 * @return False if any command failed.
 */
static bool _pntr_app_tcl_run_stdin(TCL* tcl, pntr_app_tcl_platform* platform) {
    bool succeeded = true;
    char line[4096];
    size_t length = 0;
    size_t capacity = 4096;
    char* command = (char*)malloc(capacity);
    if (command == NULL) {
        return false;
    }
    command[0] = '\0';
    TCL_SetOutput(tcl, _pntr_app_tcl_puts_stderr, NULL);
    int lines = 0;
    int start = 1;
    bool ended = false;
    while (!platform->stopped && !ended) {
        // A command that's unfinished when the input ends still runs, to fail with what it's missing.
        ended = fgets(line, sizeof(line), stdin) == NULL;
        if (ended && length == 0) {
            break;
        }
        size_t lineLength = ended ? 0 : strlen(line);
        if (length + lineLength + 1 > capacity) {
            capacity = (length + lineLength + 1) * 2;
            char* grown = (char*)realloc(command, capacity);
            if (grown == NULL) {
                succeeded = false;
                break;
            }
            command = grown;
        }
        memcpy(command + length, line, lineLength);
        length += lineLength;
        command[length] = '\0';

        // A line longer than the buffer comes in pieces, so it's only counted, and run, once it ends.
        if (lineLength == sizeof(line) - 1 && line[lineLength - 1] != '\n') {
            continue;
        }
        lines++;
        if (!ended && !pntr_tcl_is_complete(command)) {
            continue;
        }

        // Each command is named by the line it starts on, so an error says where it is in stdin, even
        // from a procedure defined by an earlier command. One in a sourced file says where it is in that.
        char name[32];
        snprintf(name, sizeof(name), "stdin:%d", start);
        if (TCL_EvalNamed(tcl, command, name) == TCL_OK) {
            _pntr_app_tcl_reply(TCL_GetResult(tcl));
        }
        else if (!platform->stopped) {
            succeeded = false;
            int errorLine = TCL_GetErrorLine(tcl);
            const char* errorName = TCL_GetErrorName(tcl);
            if (errorLine <= 0 || errorName[0] == '\0') {
                printf("error: stdin:%d: ", start);
            }
            else if (strncmp(errorName, "stdin:", 6) == 0) {
                printf("error: stdin:%ld: ", strtol(errorName + 6, NULL, 10) + errorLine - 1);
            }
            else {
                printf("error: %s:%d: ", errorName, errorLine);
            }
            _pntr_app_tcl_reply(TCL_GetResult(tcl));
        }
        fflush(stdout);
        length = 0;
        command[0] = '\0';
        start = lines + 1;
    }
    free(command);
    return succeeded;
}

/**
 * Whether an argument is a script, like "steps.tcl".
 */
static bool _pntr_app_tcl_is_script(const char* argument) {
    size_t length = strlen(argument);
    return argument[0] != '-' && length > 4 && strcmp(argument + length - 4, ".tcl") == 0;
}

/**
 * The main entry point of the application, which runs the script.
 *
 * @see PNTR_APP_MAIN
 */
int main(int argc, char* argv[]) {
    const char* fileName = NULL;
    bool update = false;
    long limit = 1000000;
    int scriptArgc = 0;
    char** scriptArgv = argv + argc;
    for (int i = 1; i < argc; i++) {
        bool script = fileName == NULL && _pntr_app_tcl_is_script(argv[i]);
        if (script || strcmp(argv[i], "--") == 0) {
            // The rest are the script's, so the application's arguments end here.
            int first = i + 1;
            if (script) {
                fileName = argv[i];
                first += (first < argc && strcmp(argv[first], "--") == 0) ? 1 : 0;
            }
            scriptArgc = argc - first;
            scriptArgv = argv + first;
            argv[i] = NULL;
            argc = i;
        }
        else if (strncmp(argv[i], "--script=", 9) == 0) {
            fileName = argv[i] + 9;
        }
        else if (strcmp(argv[i], "--update") == 0) {
            update = true;
        }
        else if (strncmp(argv[i], "--limit=", 8) == 0) {
            char* end = NULL;
            limit = strtol(argv[i] + 8, &end, 10);
            if (limit < 0 || limit > 2147483647L || end == argv[i] + 8 || *end != '\0') {
                fprintf(stderr, "--limit must be a number of commands, or 0 for no limit\n");
                return 1;
            }
        }
    }

    pntr_app app = PNTR_APP_MAIN(argc, argv);
    if (!pntr_app_init(&app, argc, argv)) {
        return 1;
    }

    pntr_tcl* tcl = pntr_app_tcl(&app);
    tcl->update = update;
    TCL_SetCommandLimit(tcl->tcl, (int)limit);

    // argv0, argv and argc, like Tcl's tclsh.
    char* args = TCL_MergeList(scriptArgc, (const char* const*)scriptArgv);
    if (args == NULL) {
        fprintf(stderr, "out of memory\n");
        pntr_app_close(&app);
        return 1;
    }
    TCL_SetVar(tcl->tcl, "argv0", (fileName != NULL) ? fileName : (argc > 0) ? argv[0] : "");
    TCL_SetVar(tcl->tcl, "argv", args);
    TCL_Free(args);
    TCL_SetVarInt(tcl->tcl, "argc", scriptArgc);

    // The script is in a file, or comes from stdin, where each command runs once it's complete.
    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)app.platform;
    bool succeeded = true;
    if (fileName != NULL) {
        succeeded = pntr_tcl_eval_file(tcl, fileName) || platform->stopped;
        if (!succeeded) {
            fflush(stdout);
            fprintf(stderr, "%s\n", pntr_tcl_error(tcl));
        }
    }
    else {
        succeeded = _pntr_app_tcl_run_stdin(tcl->tcl, platform);
    }

    // Closed before the exit code is decided, so that the application can still fail with exit.
    if (app.close != NULL) {
        app.close(&app);
        app.close = NULL;
    }

    // exit isn't a failure on its own, but doesn't hide the ones before it.
    int exitCode = (platform->exitCode != 0) ? platform->exitCode : (succeeded ? 0 : 1);
    pntr_app_close(&app);
    return exitCode;
}

#endif  // PNTR_APP_TCL_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_TCL
