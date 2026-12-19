/**
 * pntr_app_tcl: Runs the application without a window, driven by a Tcl script.
 *
 * The script comes from the file given with --script=FILE, or from stdin. It's Tcl, run by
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
 *
 * A script file stops at the first error, unless it's caught with catch. From stdin, each command
 * runs as soon as it's complete, so another program can drive the application: each replies with
 * exactly one line, which is its result, or "error: stdin:3: ..." without stopping. Backslashes
 * and newlines in a reply are escaped as \\ and \n, and puts goes to stderr, so every line on
 * stdout is a reply. Either way, the exit code is 1 if anything failed. The application's
 * commands are:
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
 *     exit ?code?                        Stop the script, successfully unless the code says otherwise.
 *
 * Keyboard
 *     key key                            Tap a key, like enter, a, or shift+down. Takes two frames.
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
 *     cursor ?color?                     Draw a mouse pointer at the mouse position.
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
 * Events
 *     drop file                          Drop a file onto the application.
 *     save file                          Save the application's state to a file.
 *     load file                          Load the application's state from a file.
 *     reset                              Reset the application.
 *     cheat code ?index? ?on|off?        Enable or disable a cheat code.
 *     cheatreset                         Clear all cheats.
 *     clipboard ?text?                   Get or set the clipboard text.
 *     title                              Get the window title.
 *     seed seed                          Set the random seed.
 *
 * Applications add their own commands to pntr_app_tcl()'s interpreter, usually in init().
 *
 * @code
 * static TCL_Result get_score(TCL* tcl, int argc, const char* argv[], void* userdata) {
 *     return TCL_SetResultInt(tcl, score);
 * }
 *
 * bool Init(pntr_app* app) {
 *     pntr_tcl* tcl = pntr_app_tcl(app);
 *     if (tcl != NULL) {
 *         TCL_CreateCommand(tcl->tcl, "score", get_score, NULL, NULL);
 *     }
 *     return true;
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
// No sound, window title, icon or cursor.
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD
#define PNTR_APP_HAS_CHEAT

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
    bool stopped; /** The application closed, or the script called exit. */
    int exitCode; /** The exit code given to exit. */
} pntr_app_tcl_platform;

#endif  // PNTR_APP_TCL_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_TCL_IMPLEMENTATION_ONCE
#define PNTR_APP_TCL_IMPLEMENTATION_ONCE

#include <stdio.h> // fgets(), fopen(), printf()
#include <stdlib.h> // atoi(), strtol(), malloc()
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

PNTR_APP_API struct pntr_tcl* pntr_app_tcl(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return NULL;
    }
    return ((pntr_app_tcl_platform*)app->platform)->tcl;
}

static pntr_app* _pntr_app_tcl_app(TCL* tcl) {
    return (pntr_app*)pntr_tcl_get(tcl)->userData;
}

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
 * Runs frames: update(), then roll the input state over now that update() has seen it.
 *
 * @return TCL_OK, or an error that stops the script when the application asks to close.
 */
static TCL_Result _pntr_app_tcl_frames(TCL* tcl, int count) {
    pntr_app* app = _pntr_app_tcl_app(tcl);
    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)app->platform;
    for (int i = 0; i < count; i++) {
        if (platform->stopped) {
            return _pntr_app_tcl_stop(tcl);
        }
        pntr_app_platform_update_delta_time(app);
        if (app->update != NULL) {
            pntr_app_update_fps(app);
            if (!app->update(app, app->screen)) {
                // The application asked to close.
                platform->stopped = true;
            }
        }
        pntr_app_platform_render(app);
        pntr_app_pre_events(app);
        platform->frame++;
    }
    return platform->stopped ? _pntr_app_tcl_stop(tcl) : TCL_OK;
}

static pntr_app_key _pntr_app_tcl_key(const char* name) {
    if (name == NULL || name[0] == '\0') {
        return PNTR_APP_KEY_INVALID;
    }

    // A single character: letters, digits and punctuation map to their own key.
    if (name[1] == '\0') {
        char c = name[0];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        switch (c) {
            case ' ': case '\'': case ',': case '-': case '.': case '/': case ';': case '=':
            case '[': case '\\': case ']': case '`':
                return (pntr_app_key)c;
            default:
                if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
                    return (pntr_app_key)c;
                }
                return PNTR_APP_KEY_INVALID;
        }
    }

    // Function keys
    if ((name[0] == 'f' || name[0] == 'F') && name[1] >= '1' && name[1] <= '9') {
        int number = atoi(name + 1);
        if (number >= 1 && number <= 25) {
            return (pntr_app_key)(PNTR_APP_KEY_F1 + number - 1);
        }
    }

    static const struct {
        const char* name;
        pntr_app_key key;
    } keys[] = {
        {"space", PNTR_APP_KEY_SPACE},
        {"escape", PNTR_APP_KEY_ESCAPE},
        {"esc", PNTR_APP_KEY_ESCAPE},
        {"enter", PNTR_APP_KEY_ENTER},
        {"return", PNTR_APP_KEY_ENTER},
        {"tab", PNTR_APP_KEY_TAB},
        {"backspace", PNTR_APP_KEY_BACKSPACE},
        {"insert", PNTR_APP_KEY_INSERT},
        {"delete", PNTR_APP_KEY_DELETE},
        {"right", PNTR_APP_KEY_RIGHT},
        {"left", PNTR_APP_KEY_LEFT},
        {"down", PNTR_APP_KEY_DOWN},
        {"up", PNTR_APP_KEY_UP},
        {"pageup", PNTR_APP_KEY_PAGE_UP},
        {"pagedown", PNTR_APP_KEY_PAGE_DOWN},
        {"home", PNTR_APP_KEY_HOME},
        {"end", PNTR_APP_KEY_END},
        {"shift", PNTR_APP_KEY_LEFT_SHIFT},
        {"ctrl", PNTR_APP_KEY_LEFT_CONTROL},
        {"control", PNTR_APP_KEY_LEFT_CONTROL},
        {"alt", PNTR_APP_KEY_LEFT_ALT},
        {"super", PNTR_APP_KEY_LEFT_SUPER},
        {"rshift", PNTR_APP_KEY_RIGHT_SHIFT},
        {"rctrl", PNTR_APP_KEY_RIGHT_CONTROL},
        {"ralt", PNTR_APP_KEY_RIGHT_ALT},
        {"rsuper", PNTR_APP_KEY_RIGHT_SUPER},
        {"menu", PNTR_APP_KEY_MENU},
    };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (strcmp(name, keys[i].name) == 0) {
            return keys[i].key;
        }
    }

    return PNTR_APP_KEY_INVALID;
}

static pntr_app_gamepad_button _pntr_app_tcl_gamepad_button(const char* name) {
    static const struct {
        const char* name;
        pntr_app_gamepad_button button;
    } buttons[] = {
        {"up", PNTR_APP_GAMEPAD_BUTTON_UP},
        {"right", PNTR_APP_GAMEPAD_BUTTON_RIGHT},
        {"down", PNTR_APP_GAMEPAD_BUTTON_DOWN},
        {"left", PNTR_APP_GAMEPAD_BUTTON_LEFT},
        {"y", PNTR_APP_GAMEPAD_BUTTON_Y},
        {"b", PNTR_APP_GAMEPAD_BUTTON_B},
        {"a", PNTR_APP_GAMEPAD_BUTTON_A},
        {"x", PNTR_APP_GAMEPAD_BUTTON_X},
        {"lb", PNTR_APP_GAMEPAD_BUTTON_LEFT_SHOULDER},
        {"lt", PNTR_APP_GAMEPAD_BUTTON_LEFT_TRIGGER},
        {"rb", PNTR_APP_GAMEPAD_BUTTON_RIGHT_SHOULDER},
        {"rt", PNTR_APP_GAMEPAD_BUTTON_RIGHT_TRIGGER},
        {"select", PNTR_APP_GAMEPAD_BUTTON_SELECT},
        {"menu", PNTR_APP_GAMEPAD_BUTTON_MENU},
        {"start", PNTR_APP_GAMEPAD_BUTTON_START},
        {"l3", PNTR_APP_GAMEPAD_BUTTON_LEFT_THUMB},
        {"r3", PNTR_APP_GAMEPAD_BUTTON_RIGHT_THUMB},
    };
    for (size_t i = 0; name != NULL && i < sizeof(buttons) / sizeof(buttons[0]); i++) {
        if (strcmp(name, buttons[i].name) == 0) {
            return buttons[i].button;
        }
    }
    return PNTR_APP_GAMEPAD_BUTTON_UNKNOWN;
}

static pntr_app_mouse_button _pntr_app_tcl_mouse_button(const char* name) {
    if (name == NULL || strcmp(name, "left") == 0) return PNTR_APP_MOUSE_BUTTON_LEFT;
    if (strcmp(name, "right") == 0) return PNTR_APP_MOUSE_BUTTON_RIGHT;
    if (strcmp(name, "middle") == 0) return PNTR_APP_MOUSE_BUTTON_MIDDLE;
    if (strcmp(name, "x1") == 0) return PNTR_APP_MOUSE_BUTTON_X1;
    if (strcmp(name, "x2") == 0) return PNTR_APP_MOUSE_BUTTON_X2;
    return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
}

static bool _pntr_app_tcl_is_modifier(pntr_app_key key) {
    return key >= PNTR_APP_KEY_LEFT_SHIFT && key <= PNTR_APP_KEY_RIGHT_SUPER;
}

/**
 * Which keys of a combination like "shift+down" to press or release.
 */
typedef enum _pntr_app_tcl_keys {
    _PNTR_APP_TCL_KEYS_ALL,
    _PNTR_APP_TCL_KEYS_MAIN, /** All but the modifiers, like down in "shift+down". */
    _PNTR_APP_TCL_KEYS_MODIFIERS, /** Only the modifiers, like shift in "shift+down". */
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
        keys[count] = _pntr_app_tcl_key(name);
        if (keys[count] == PNTR_APP_KEY_INVALID) {
            return false;
        }
        count++;
        start = (plus != NULL) ? plus + 1 : NULL;
    }
    if (count == 0) {
        return false;
    }

    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_KEY_DOWN : PNTR_APP_EVENTTYPE_KEY_UP;
    for (int i = 0; i < count; i++) {
        event.key = keys[down ? i : count - 1 - i];
        bool modifier = _pntr_app_tcl_is_modifier(event.key);
        if ((which == _PNTR_APP_TCL_KEYS_MAIN && modifier) || (which == _PNTR_APP_TCL_KEYS_MODIFIERS && !modifier)) {
            continue;
        }
        pntr_app_process_event(app, &event);
    }
    return true;
}

static void _pntr_app_tcl_push_mouse_move(pntr_app* app, float x, float y) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
    event.mouseX = x;
    event.mouseY = y;
    pntr_app_process_event(app, &event);
}

static void _pntr_app_tcl_push_mouse_button(pntr_app* app, pntr_app_mouse_button button, bool down) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
    event.mouseButton = button;
    pntr_app_process_event(app, &event);
}

/**
 * Checks how many arguments a command has, failing with its usage otherwise.
 */
static TCL_Result _pntr_app_tcl_args(TCL* tcl, int argc, int minimum, int maximum, const char* usage) {
    if (argc - 1 < minimum || argc - 1 > maximum) {
        return TCL_WrongArgs(tcl, usage);
    }
    return TCL_OK;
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
 * Presses or releases a key, mouse or gamepad input.
 */
static TCL_Result _pntr_app_tcl_push_input(TCL* tcl, const char* device, const char* name, int gamepad, bool down) {
    pntr_app* app = _pntr_app_tcl_app(tcl);
    if (strcmp(device, "key") == 0) {
        return _pntr_app_tcl_push_keys(app, name, down, _PNTR_APP_TCL_KEYS_ALL) ? TCL_OK : TCL_Error(tcl, "unknown key \"%s\"", name);
    }
    if (strcmp(device, "mouse") == 0) {
        pntr_app_mouse_button button = _pntr_app_tcl_mouse_button(name);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return TCL_Error(tcl, "unknown mouse button \"%s\", use left, right, middle, x1 or x2", name);
        }
        _pntr_app_tcl_push_mouse_button(app, button, down);
        return TCL_OK;
    }

    pntr_app_gamepad_button button = _pntr_app_tcl_gamepad_button(name);
    if (button == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
        return TCL_Error(tcl, "unknown gamepad button \"%s\"", name);
    }
    if (gamepad < 0 || gamepad >= PNTR_APP_MAX_GAMEPADS) {
        return TCL_Error(tcl, "gamepad index must be from 0 to %d", PNTR_APP_MAX_GAMEPADS - 1);
    }
    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
    event.gamepad = gamepad;
    event.gamepadButton = button;
    pntr_app_process_event(app, &event);
    return TCL_OK;
}

/**
 * Releases an input after a frame. Modifiers like shift stay held through that frame, so the
 * application sees "down released while shift is held" for "shift+down", and are released after.
 */
static TCL_Result _pntr_app_tcl_release(TCL* tcl, const char* device, const char* name, int gamepad) {
    if (strcmp(device, "key") == 0) {
        pntr_app* app = _pntr_app_tcl_app(tcl);
        _pntr_app_tcl_push_keys(app, name, false, _PNTR_APP_TCL_KEYS_MAIN);
        TCL_Result result = _pntr_app_tcl_frames(tcl, 1);
        _pntr_app_tcl_push_keys(app, name, false, _PNTR_APP_TCL_KEYS_MODIFIERS);
        return result;
    }
    _pntr_app_tcl_push_input(tcl, device, name, gamepad, false);
    return _pntr_app_tcl_frames(tcl, 1);
}

/**
 * Presses an input and runs the frames. If the application stops before they're done, the input
 * is released, so that it isn't left held down when the application closes.
 */
static TCL_Result _pntr_app_tcl_press(TCL* tcl, const char* device, const char* name, int gamepad, int frames) {
    if (_pntr_app_tcl_push_input(tcl, device, name, gamepad, true) != TCL_OK) {
        return TCL_ERROR;
    }
    if (_pntr_app_tcl_frames(tcl, frames) != TCL_OK) {
        _pntr_app_tcl_push_input(tcl, device, name, gamepad, false);
        return TCL_ERROR;
    }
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
    if (_pntr_app_tcl_args(tcl, argc, 0, 1, "frame ?count?") != TCL_OK ||
        (argc > 1 && _pntr_app_tcl_count(tcl, argv[1], "count", 0, &count) != TCL_OK) ||
        _pntr_app_tcl_frames(tcl, count) != TCL_OK) {
        return TCL_ERROR;
    }
    return TCL_SetResultInt(tcl, _pntr_app_tcl_platform(tcl)->frame);
}

static TCL_Result _pntr_app_tcl_seconds(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    float seconds = 0.0f;
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "seconds seconds") != TCL_OK || TCL_ParseFloat(tcl, argv[1], &seconds) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_app* app = _pntr_app_tcl_app(tcl);
    float frames = seconds * (float)(app->fps > 0 ? app->fps : 60) + 0.5f;
    if (!(frames >= 1.0f)) {
        return TCL_Error(tcl, "seconds must be positive");
    }
    // As many frames as the frame command can run.
    if (frames > (float)PNTR_TCL_MAX_INT) {
        return TCL_Error(tcl, "seconds can be at most %d frames", PNTR_TCL_MAX_INT);
    }
    return _pntr_app_tcl_frames(tcl, (int)frames);
}

static TCL_Result _pntr_app_tcl_fps(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app* app = _pntr_app_tcl_app(tcl);
    int fps = app->fps;
    if (_pntr_app_tcl_args(tcl, argc, 0, 1, "fps ?fps?") != TCL_OK ||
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
    if (argc > 1 && (_pntr_app_tcl_args(tcl, argc, 2, 3, "size ?width height ?color??") != TCL_OK ||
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
    if (_pntr_app_tcl_args(tcl, argc, 2, 2, "until frames script") != TCL_OK || _pntr_app_tcl_count(tcl, argv[1], "frames", 0, &frames) != TCL_OK) {
        return TCL_ERROR;
    }

    // The script passes when it succeeds without returning false, like {assert pixel 10 10 white}.
    char last[256];
    TCL_Result result = TCL_OK;
    for (int i = 0;; i++) {
        result = TCL_Eval(tcl, argv[2]);
        snprintf(last, sizeof(last), "%s", TCL_GetResult(tcl));
        int truth = 1;
        if (result == TCL_OK && (last[0] == '\0' || TCL_ParseBoolean(tcl, last, &truth) != TCL_OK || truth)) {
            return TCL_SetResult(tcl, "");
        }

        if ((result == TCL_ERROR && _pntr_app_tcl_hopeless(last)) || i == frames || _pntr_app_tcl_frames(tcl, 1) != TCL_OK) {
            if (_pntr_app_tcl_platform(tcl)->stopped) {
                return _pntr_app_tcl_stop(tcl);
            }
            break;
        }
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
    if (_pntr_app_tcl_args(tcl, argc, 0, 1, "exit ?code?") != TCL_OK || (argc > 1 && pntr_tcl_get_int(tcl, argv[1], &code) != TCL_OK)) {
        return TCL_ERROR;
    }
    _pntr_app_tcl_platform(tcl)->exitCode = code;
    return _pntr_app_tcl_stop(tcl);
}

// Keyboard

static TCL_Result _pntr_app_tcl_key_tap(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "key key") != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_tap(tcl, "key", argv[1], 0);
}

static TCL_Result _pntr_app_tcl_keydown(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, (userdata != NULL) ? "keydown key" : "keyup key") != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_push_input(tcl, "key", argv[1], 0, userdata != NULL);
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

static TCL_Result _pntr_app_tcl_type(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "type text") != TCL_OK) {
        return TCL_ERROR;
    }
    const char* text = argv[1];
    for (const char* c = text; *c != '\0'; c++) {
        char name[2] = {*c, '\0'};
        if (_pntr_app_tcl_key(name) == PNTR_APP_KEY_INVALID && _pntr_app_tcl_shifted(*c) == 0) {
            return TCL_Error(tcl, "there's no key for \"%c\"", *c);
        }
    }
    for (const char* c = text; *c != '\0'; c++) {
        // Uppercase letters, and symbols like ! and :, are typed with shift held, like on a US keyboard.
        char name[8] = {*c, '\0'};
        if (*c >= 'A' && *c <= 'Z') {
            snprintf(name, sizeof(name), "shift+%c", *c);
        }
        else if (_pntr_app_tcl_shifted(*c) != 0) {
            snprintf(name, sizeof(name), "shift+%c", _pntr_app_tcl_shifted(*c));
        }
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
    if (argc != 1) {
        float x = 0.0f;
        float y = 0.0f;
        if (_pntr_app_tcl_args(tcl, argc, 2, 2, "mouse ?x y?") != TCL_OK || TCL_ParseFloat(tcl, argv[1], &x) != TCL_OK || TCL_ParseFloat(tcl, argv[2], &y) != TCL_OK) {
            return TCL_ERROR;
        }
        _pntr_app_tcl_push_mouse_move(app, x, y);
    }
    return TCL_SetResultFormat(tcl, "%d %d", (int)app->mouseX, (int)app->mouseY);
}

static TCL_Result _pntr_app_tcl_click(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (_pntr_app_tcl_args(tcl, argc, 0, 3, "click ?x y? ?button?") != TCL_OK) {
        return TCL_ERROR;
    }

    // An optional position comes first, then the optional button.
    const char* button = (argc == 2) ? argv[1] : (argc == 4) ? argv[3] : "left";
    if (argc >= 3) {
        float x = 0.0f;
        float y = 0.0f;
        if (TCL_ParseFloat(tcl, argv[1], &x) != TCL_OK || TCL_ParseFloat(tcl, argv[2], &y) != TCL_OK) {
            return TCL_ERROR;
        }
        _pntr_app_tcl_push_mouse_move(_pntr_app_tcl_app(tcl), x, y);
    }
    return _pntr_app_tcl_tap(tcl, "mouse", button, 0);
}

static TCL_Result _pntr_app_tcl_mousedown(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (_pntr_app_tcl_args(tcl, argc, 0, 1, (userdata != NULL) ? "mousedown ?button?" : "mouseup ?button?") != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_app_tcl_push_input(tcl, "mouse", (argc > 1) ? argv[1] : "left", 0, userdata != NULL);
}

static TCL_Result _pntr_app_tcl_drag(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
    int frames = 10;
    if (_pntr_app_tcl_args(tcl, argc, 4, 6, "drag x1 y1 x2 y2 ?frames? ?button?") != TCL_OK ||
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
        if (_pntr_app_tcl_frames(tcl, 1) != TCL_OK) {
            _pntr_app_tcl_push_input(tcl, "mouse", button, 0, false);
            return TCL_ERROR;
        }
    }
    _pntr_app_tcl_push_input(tcl, "mouse", button, 0, false);
    return _pntr_app_tcl_frames(tcl, 1);
}

static TCL_Result _pntr_app_tcl_wheel(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app_event event = {0};
    event.app = _pntr_app_tcl_app(tcl);
    event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
    if (_pntr_app_tcl_args(tcl, argc, 1, 2, "wheel y ?x?") != TCL_OK || pntr_tcl_get_int(tcl, argv[1], &event.mouseWheel) != TCL_OK ||
        (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &event.mouseWheelX) != TCL_OK)) {
        return TCL_ERROR;
    }
    pntr_app_process_event(event.app, &event);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_cursor(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_color color = PNTR_WHITE;
    if (_pntr_app_tcl_args(tcl, argc, 0, 1, "cursor ?color?") != TCL_OK || (argc > 1 && pntr_tcl_get_color(tcl, argv[1], &color) != TCL_OK)) {
        return TCL_ERROR;
    }

    // An arrow pointing up and to the left, with a dark outline so it shows on any background.
    pntr_app* app = _pntr_app_tcl_app(tcl);
    int x = (int)app->mouseX, y = (int)app->mouseY;
    pntr_draw_triangle_fill(app->screen, x, y, x, y + 12, x + 8, y + 9, color);
    pntr_draw_line(app->screen, x, y, x, y + 12, PNTR_BLACK);
    pntr_draw_line(app->screen, x, y + 12, x + 8, y + 9, PNTR_BLACK);
    pntr_draw_line(app->screen, x + 8, y + 9, x, y, PNTR_BLACK);
    return TCL_OK;
}

// Gamepad

/**
 * What the gamepad commands do with the button.
 */
typedef enum _pntr_app_tcl_gamepad_action {
    _PNTR_APP_TCL_GAMEPAD_TAP,
    _PNTR_APP_TCL_GAMEPAD_DOWN,
    _PNTR_APP_TCL_GAMEPAD_UP,
} _pntr_app_tcl_gamepad_action;

/**
 * gamepad, gamepaddown and gamepadup, with the userdata saying which.
 */
static TCL_Result _pntr_app_tcl_gamepad(TCL* tcl, int argc, const char* argv[], void* userdata) {
    _pntr_app_tcl_gamepad_action action = *(const _pntr_app_tcl_gamepad_action*)userdata;
    static const char* usages[] = {"gamepad button ?index?", "gamepaddown button ?index?", "gamepadup button ?index?"};
    int gamepad = 0;
    if (_pntr_app_tcl_args(tcl, argc, 1, 2, usages[action]) != TCL_OK ||
        (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &gamepad) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (action == _PNTR_APP_TCL_GAMEPAD_TAP) {
        return _pntr_app_tcl_tap(tcl, "gamepad", argv[1], gamepad);
    }
    return _pntr_app_tcl_push_input(tcl, "gamepad", argv[1], gamepad, action == _PNTR_APP_TCL_GAMEPAD_DOWN);
}

/**
 * Holds an input down for the frames, then releases it for a frame.
 */
static TCL_Result _pntr_app_tcl_hold(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    int frames = 0;
    int gamepad = 0;
    if (_pntr_app_tcl_args(tcl, argc, 3, 4, "hold key|mouse|gamepad name frames ?index?") != TCL_OK) {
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

static TCL_Result _pntr_app_tcl_drop(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "drop file") != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_app_event event = {0};
    event.app = _pntr_app_tcl_app(tcl);
    event.type = PNTR_APP_EVENTTYPE_FILE_DROPPED;
    event.fileDropped = argv[1];
    pntr_app_process_event(event.app, &event);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_save(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "save file") != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_app_event event = {0};
    event.app = _pntr_app_tcl_app(tcl);
    event.type = PNTR_APP_EVENTTYPE_SAVE;
    pntr_app_manual_save_load_data(event.app, &event, argv[1]);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_load(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "load file") != TCL_OK) {
        return TCL_ERROR;
    }
    FILE* file = fopen(argv[1], "rb");
    if (file == NULL) {
        return TCL_Error(tcl, "couldn't open \"%s\"", argv[1]);
    }
    fclose(file);

    pntr_app_event event = {0};
    event.app = _pntr_app_tcl_app(tcl);
    event.type = PNTR_APP_EVENTTYPE_LOAD;
    pntr_app_manual_save_load_data(event.app, &event, argv[1]);
    return TCL_OK;
}

/**
 * reset and cheatreset, which have no arguments, with the event type as the userdata.
 */
static TCL_Result _pntr_app_tcl_event(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (argc != 1) {
        return TCL_WrongArgs(tcl, argv[0]);
    }
    pntr_app_event event = {0};
    event.app = _pntr_app_tcl_app(tcl);
    event.type = *(const pntr_app_event_type*)userdata;
    pntr_app_process_event(event.app, &event);
    return TCL_OK;
}

static TCL_Result _pntr_app_tcl_cheat(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    pntr_app_event event = {0};
    event.app = _pntr_app_tcl_app(tcl);
    event.type = PNTR_APP_EVENTTYPE_CHEAT;
    if (_pntr_app_tcl_args(tcl, argc, 1, 3, "cheat code ?index? ?on|off?") != TCL_OK || (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &event.cheatIndex) != TCL_OK)) {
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
    if (_pntr_app_tcl_args(tcl, argc, 0, 1, "clipboard ?text?") != TCL_OK) {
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
    if (_pntr_app_tcl_args(tcl, argc, 1, 1, "seed seed") != TCL_OK || pntr_tcl_get_int(tcl, argv[1], &seed) != TCL_OK) {
        return TCL_ERROR;
    }
    // Any integer is a seed, with negative ones wrapping around, like casting them would.
    pntr_app_random_set_seed(_pntr_app_tcl_app(tcl), (uint64_t)(int64_t)seed);
    return TCL_OK;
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

    static const pntr_app_event_type reset = PNTR_APP_EVENTTYPE_RESET;
    static const pntr_app_event_type cheatReset = PNTR_APP_EVENTTYPE_CHEAT_RESET;
    static const int down = 1;
    static const _pntr_app_tcl_gamepad_action gamepadTap = _PNTR_APP_TCL_GAMEPAD_TAP;
    static const _pntr_app_tcl_gamepad_action gamepadDown = _PNTR_APP_TCL_GAMEPAD_DOWN;
    static const _pntr_app_tcl_gamepad_action gamepadUp = _PNTR_APP_TCL_GAMEPAD_UP;
    static const struct {
        const char* name;
        TCL_CommandFunc func;
        const void* userdata;
    } commands[] = {
        // Frames
        {"frame", _pntr_app_tcl_frame, NULL},
        {"seconds", _pntr_app_tcl_seconds, NULL},
        {"fps", _pntr_app_tcl_fps, NULL},
        {"until", _pntr_app_tcl_until, NULL},
        {"size", _pntr_app_tcl_size, NULL},
        {"exit", _pntr_app_tcl_exit, NULL},

        // Keyboard
        {"key", _pntr_app_tcl_key_tap, NULL},
        {"keydown", _pntr_app_tcl_keydown, &down},
        {"keyup", _pntr_app_tcl_keydown, NULL},
        {"type", _pntr_app_tcl_type, NULL},

        // Mouse
        {"mouse", _pntr_app_tcl_mouse, NULL},
        {"click", _pntr_app_tcl_click, NULL},
        {"mousedown", _pntr_app_tcl_mousedown, &down},
        {"mouseup", _pntr_app_tcl_mousedown, NULL},
        {"drag", _pntr_app_tcl_drag, NULL},
        {"wheel", _pntr_app_tcl_wheel, NULL},
        {"cursor", _pntr_app_tcl_cursor, NULL},

        // Gamepad
        {"gamepad", _pntr_app_tcl_gamepad, &gamepadTap},
        {"gamepaddown", _pntr_app_tcl_gamepad, &gamepadDown},
        {"gamepadup", _pntr_app_tcl_gamepad, &gamepadUp},
        {"hold", _pntr_app_tcl_hold, NULL},

        // Events
        {"drop", _pntr_app_tcl_drop, NULL},
        {"save", _pntr_app_tcl_save, NULL},
        {"load", _pntr_app_tcl_load, NULL},
        {"reset", _pntr_app_tcl_event, &reset},
        {"cheat", _pntr_app_tcl_cheat, NULL},
        {"cheatreset", _pntr_app_tcl_event, &cheatReset},
        {"clipboard", _pntr_app_tcl_clipboard, NULL},
        {"title", _pntr_app_tcl_title, NULL},
        {"seed", _pntr_app_tcl_seed, NULL},
    };
    bool created = true;
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        created &= TCL_CreateCommand(tcl->tcl, commands[i].name, commands[i].func, (void*)commands[i].userdata, NULL) == TCL_OK;
    }

    // record, in Tcl.
    created &= TCL_Eval(tcl->tcl,
        "proc record {pattern frames} {\n"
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
    while (!platform->stopped && fgets(line, sizeof(line), stdin) != NULL) {
        lines++;
        size_t lineLength = strlen(line);
        if (length + lineLength + 1 > capacity) {
            capacity = (length + lineLength + 1) * 2;
            char* grown = (char*)realloc(command, capacity);
            if (grown == NULL) {
                succeeded = false;
                break;
            }
            command = grown;
        }
        memcpy(command + length, line, lineLength + 1);
        length += lineLength;
        if (!pntr_tcl_is_complete(command)) {
            continue;
        }

        if (TCL_Eval(tcl, command) == TCL_OK) {
            _pntr_app_tcl_reply(TCL_GetResult(tcl));
        }
        else if (!platform->stopped) {
            succeeded = false;
            int errorLine = TCL_GetErrorLine(tcl);
            printf("error: stdin:%d: ", start + ((errorLine > 0) ? errorLine - 1 : 0));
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
 * The main entry point of the application, which runs the script.
 *
 * @see PNTR_APP_MAIN
 */
int main(int argc, char* argv[]) {
    const char* fileName = NULL;
    bool update = false;
    long limit = 1000000;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--script=", 9) == 0) {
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

    // The script is in a file, or comes from stdin, where each command runs once it's complete.
    pntr_app_tcl_platform* platform = (pntr_app_tcl_platform*)app.platform;
    bool succeeded = true;
    if (fileName != NULL) {
        succeeded = pntr_tcl_eval_file(tcl, fileName);
        if (!succeeded && !platform->stopped) {
            fflush(stdout);
            fprintf(stderr, "%s\n", pntr_tcl_error(tcl));
        }
    }
    else {
        succeeded = _pntr_app_tcl_run_stdin(tcl->tcl, platform);
    }

    // Stopping, from exit or the application closing, isn't a failure.
    int exitCode = platform->stopped ? platform->exitCode : (succeeded ? 0 : 1);
    pntr_app_close(&app);
    return exitCode;
}

#endif  // PNTR_APP_TCL_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_TCL
