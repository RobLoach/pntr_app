/**
 * pntr_app_script: Runs the application without a window, driven by script commands.
 *
 * Commands come one per line from stdin, or from the file given with --script=FILE. Nothing
 * advances on its own: update() only runs when a command asks for frames, so the same commands
 * always produce the same pixels. The commands, replies and errors are pntr_script's, from
 * pntr_script.h, with the screen as its image. The application's own logs go to stderr.
 *
 *     --script=FILE                      Read the commands from a file, rather than stdin. Errors
 *                                        then say where they are, like "error: steps.txt:12: ...".
 *     --fail-fast                        Stop at the first command that fails.
 *     --update                           Have assert image save the screen as the image instead.
 *
 * The exit code is 1 if any command failed. Along with pntr_script's drawing, image and script
 * commands, the application has:
 *
 * Frames
 *     frame [count]                      Run update() count times. Defaults to 1.
 *     seconds <seconds>                  Run update() for the given time, at the application's fps.
 *     fps <fps>                          Set the frames per second, which sets the time step.
 *     until <frames> <check>             Run frames until an assertion passes, like "until 120 pixel 10 10 white",
 *                                        failing if it still doesn't after the frames.
 *     size <width> <height> [color]      Resize the screen, keeping its pixels at the top left, like pntr_script.
 *     record <file> <frames>             Run the frames, saving each to a numbered file, like frame%03d.png.
 *
 * Keyboard
 *     key <key>                          Tap a key, like "enter", "a", or "shift+down". Takes two frames.
 *     keydown <key>                      Press a key, without running a frame.
 *     keyup <key>                        Release a key, without running a frame.
 *     type <text>                        Tap a key for each character. Takes two frames per character.
 *
 * Mouse
 *     mouse <x> <y>                      Move the mouse.
 *     click [x] [y] [button]             Tap a mouse button: left, right, middle, x1 or x2. Takes two frames.
 *     mousedown [button]                 Press a mouse button, without running a frame.
 *     mouseup [button]                   Release a mouse button, without running a frame.
 *     drag <x1> <y1> <x2> <y2> [frames] [button]
 *                                        Press at the start, move to the end over the frames, then release.
 *     wheel <y> [x]                      Scroll the mouse wheel.
 *     cursor [color]                     Draw a mouse pointer at the mouse position.
 *
 * Gamepad
 *     gamepad <button> [index]           Tap a gamepad button, like "a", "start", or "lb". Takes two frames.
 *     gamepaddown <button> [index]       Press a gamepad button, without running a frame.
 *     gamepadup <button> [index]         Release a gamepad button, without running a frame.
 *
 *     hold key <key> <frames>            Hold the input down for the frames, then release it.
 *     hold mouse <button> <frames>
 *     hold gamepad <button> <frames> [index]
 *
 * Events
 *     drop <file>                        Drop a file onto the application.
 *     save <file>                        Save the application's state to a file.
 *     load <file>                        Load the application's state from a file.
 *     reset                              Reset the application.
 *     cheat <code> [index] [on|off]      Enable or disable a cheat code.
 *     cheatreset                         Clear all cheats.
 *     clipboard <text>                   Set the clipboard text.
 *     seed <seed>                        Set the random seed.
 *
 * Values, with get <name> and assert <name> <value>
 *     mouse, frame, fps
 *
 * Applications add their own commands with pntr_app_script(), usually in init().
 *
 * @code
 * static const char* get_score(pntr_script* script) {
 *     return pntr_script_format(script, "%d", score);
 * }
 *
 * bool Init(pntr_app* app) {
 *     pntr_script* script = pntr_app_script(app);
 *     if (script != NULL) {
 *         pntr_script_add_value(script, "score", "assert score <score>", "The score.", get_score);
 *     }
 *     return true;
 * }
 * @endcode
 *
 * @code
 * printf 'frame\nkey down\nscreenshot out.png\n' | ./my_app_script
 * ./my_app_script --fail-fast --script=steps.txt
 * @endcode
 */
#ifdef PNTR_APP_SCRIPT
#ifndef PNTR_APP_SCRIPT_H__
#define PNTR_APP_SCRIPT_H__

// Platform capabilities, reported by pntr_app_has_feature().
// No sound, window title, icon or cursor.
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD
#define PNTR_APP_HAS_CHEAT

// The script platform runs its own loop, reading commands between frames.
#ifndef PNTR_APP_NO_ENTRY
    #define PNTR_APP_NO_ENTRY
#endif

// pntr_script.h, from pntr. Its implementation is added after pntr's, in pntr_app.h.
#ifndef PNTR_APP_PNTR_SCRIPT_H
    #define PNTR_APP_PNTR_SCRIPT_H "pntr_script.h"
#endif
#include PNTR_APP_PNTR_SCRIPT_H

/**
 * Private state for the script platform, stored in pntr_app::platform.
 */
typedef struct pntr_app_script_platform {
    pntr_script* script; /** The script, with the screen as its image. */
    int frame; /** How many frames have run. */
} pntr_app_script_platform;

#endif  // PNTR_APP_SCRIPT_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_SCRIPT_IMPLEMENTATION_ONCE
#define PNTR_APP_SCRIPT_IMPLEMENTATION_ONCE

#include <stdio.h> // fgets(), fprintf()
#include <stdlib.h> // atoi(), strtoull()
#include <string.h> // strcmp(), strncmp()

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
    #define PNTR_APP_LOG pntr_app_script_log
    /**
     * Logs to stderr, keeping stdout for the command replies.
     */
    void pntr_app_script_log(pntr_app_log_type type, const char* message) {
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

PNTR_APP_API struct pntr_script* pntr_app_script(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return NULL;
    }
    return ((pntr_app_script_platform*)app->platform)->script;
}

static pntr_app* _pntr_app_script_app(pntr_script* script) {
    return (pntr_app*)script->userData;
}

/**
 * Runs frames: update(), then roll the input state over now that update() has seen it.
 */
static void _pntr_app_script_frames(pntr_app* app, int count) {
    pntr_app_script_platform* platform = (pntr_app_script_platform*)app->platform;
    for (int i = 0; i < count && !platform->script->stopped; i++) {
        pntr_app_platform_update_delta_time(app);
        if (app->update != NULL) {
            pntr_app_update_fps(app);
            if (!app->update(app, app->screen)) {
                // The application asked to close.
                platform->script->stopped = true;
            }
        }
        pntr_app_platform_render(app);
        pntr_app_pre_events(app);
        platform->frame++;
    }
}

static pntr_app_key _pntr_app_script_key(const char* name) {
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

static pntr_app_gamepad_button _pntr_app_script_gamepad_button(const char* name) {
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

static pntr_app_mouse_button _pntr_app_script_mouse_button(const char* name) {
    if (name == NULL || strcmp(name, "left") == 0) return PNTR_APP_MOUSE_BUTTON_LEFT;
    if (strcmp(name, "right") == 0) return PNTR_APP_MOUSE_BUTTON_RIGHT;
    if (strcmp(name, "middle") == 0) return PNTR_APP_MOUSE_BUTTON_MIDDLE;
    if (strcmp(name, "x1") == 0) return PNTR_APP_MOUSE_BUTTON_X1;
    if (strcmp(name, "x2") == 0) return PNTR_APP_MOUSE_BUTTON_X2;
    return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
}

static bool _pntr_app_script_is_modifier(pntr_app_key key) {
    return key >= PNTR_APP_KEY_LEFT_SHIFT && key <= PNTR_APP_KEY_RIGHT_SUPER;
}

/**
 * Which keys of a combination like "shift+down" to press or release.
 */
typedef enum _pntr_app_script_keys {
    _PNTR_APP_SCRIPT_KEYS_ALL,
    _PNTR_APP_SCRIPT_KEYS_MAIN, /** All but the modifiers, like down in "shift+down". */
    _PNTR_APP_SCRIPT_KEYS_MODIFIERS, /** Only the modifiers, like shift in "shift+down". */
} _pntr_app_script_keys;

/**
 * Presses or releases a key combination like "shift+down". Modifiers are pressed first, and
 * released last.
 *
 * @return False if any of the keys are unknown, in which case nothing is pushed.
 */
static bool _pntr_app_script_push_keys(pntr_app* app, const char* combo, bool down, _pntr_app_script_keys which) {
    pntr_app_key keys[8];
    int count = 0;
    const char* start = combo;
    while (start != NULL && *start != '\0' && count < 8) {
        // Split on +, except for a lone "+".
        const char* plus = strchr(start + 1, '+');
        size_t length = (plus != NULL) ? (size_t)(plus - start) : strlen(start);
        char name[32];
        if (length == 0 || length >= sizeof(name)) {
            return false;
        }
        memcpy(name, start, length);
        name[length] = '\0';
        keys[count] = _pntr_app_script_key(name);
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
        bool modifier = _pntr_app_script_is_modifier(event.key);
        if ((which == _PNTR_APP_SCRIPT_KEYS_MAIN && modifier) || (which == _PNTR_APP_SCRIPT_KEYS_MODIFIERS && !modifier)) {
            continue;
        }
        pntr_app_process_event(app, &event);
    }
    return true;
}

static void _pntr_app_script_push_mouse_move(pntr_app* app, float x, float y) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
    event.mouseX = x;
    event.mouseY = y;
    pntr_app_process_event(app, &event);
}

static void _pntr_app_script_push_mouse_button(pntr_app* app, pntr_app_mouse_button button, bool down) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
    event.mouseButton = button;
    pntr_app_process_event(app, &event);
}

/**
 * Presses or releases a key, mouse or gamepad input.
 *
 * @return NULL on success, or the reason it failed.
 */
static const char* _pntr_app_script_push_input(pntr_script* script, const char* device, const char* name, int gamepad, bool down) {
    pntr_app* app = _pntr_app_script_app(script);
    if (strcmp(device, "key") == 0) {
        return _pntr_app_script_push_keys(app, name, down, _PNTR_APP_SCRIPT_KEYS_ALL) ? NULL : pntr_script_error(script, "unknown key \"%s\"", name);
    }
    if (strcmp(device, "mouse") == 0) {
        pntr_app_mouse_button button = _pntr_app_script_mouse_button(name);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return pntr_script_error(script, "unknown mouse button \"%s\", use left, right, middle, x1 or x2", name);
        }
        _pntr_app_script_push_mouse_button(app, button, down);
        return NULL;
    }

    pntr_app_gamepad_button button = _pntr_app_script_gamepad_button(name);
    if (button == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
        return pntr_script_error(script, "unknown gamepad button \"%s\"", name);
    }
    if (gamepad < 0 || gamepad >= PNTR_APP_MAX_GAMEPADS) {
        return pntr_script_error(script, "gamepad index must be from 0 to %d", PNTR_APP_MAX_GAMEPADS - 1);
    }
    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
    event.gamepad = gamepad;
    event.gamepadButton = button;
    pntr_app_process_event(app, &event);
    return NULL;
}

/**
 * Releases an input after a frame. Modifiers like shift stay held through that frame, so the
 * application sees "down released while shift is held" for "shift+down", and are released after.
 */
static void _pntr_app_script_release(pntr_script* script, const char* device, const char* name, int gamepad) {
    pntr_app* app = _pntr_app_script_app(script);
    if (strcmp(device, "key") == 0) {
        _pntr_app_script_push_keys(app, name, false, _PNTR_APP_SCRIPT_KEYS_MAIN);
        _pntr_app_script_frames(app, 1);
        _pntr_app_script_push_keys(app, name, false, _PNTR_APP_SCRIPT_KEYS_MODIFIERS);
        return;
    }
    _pntr_app_script_push_input(script, device, name, gamepad, false);
    _pntr_app_script_frames(app, 1);
}

/**
 * Taps an input: pressed for a frame, then released for a frame.
 */
static const char* _pntr_app_script_tap(pntr_script* script, const char* device, const char* name, int gamepad) {
    const char* error = _pntr_app_script_push_input(script, device, name, gamepad, true);
    if (error != NULL) {
        return error;
    }
    _pntr_app_script_frames(_pntr_app_script_app(script), 1);
    _pntr_app_script_release(script, device, name, gamepad);
    return NULL;
}

/**
 * A positive count from an argument, like a number of frames.
 */
static int _pntr_app_script_count(pntr_script* script, const char* arg, const char* name) {
    int count = pntr_script_int(script, arg, name);
    if (pntr_script_get_error(script) == NULL && count <= 0) {
        pntr_script_error(script, "%s must be positive", name);
    }
    return count;
}

// Frames

static const char* _pntr_app_script_frame(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    int count = (argc > 0) ? _pntr_app_script_count(script, argv[0], "count") : 1;
    if (pntr_script_get_error(script) == NULL) {
        _pntr_app_script_frames(_pntr_app_script_app(script), count);
    }
    return NULL;
}

static const char* _pntr_app_script_seconds(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    pntr_app* app = _pntr_app_script_app(script);
    float seconds = pntr_script_float(script, argv[0], "seconds");
    int frames = (int)(seconds * (float)(app->fps > 0 ? app->fps : 60) + 0.5f);
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }
    if (frames <= 0) {
        return "seconds must be positive";
    }
    _pntr_app_script_frames(app, frames);
    return NULL;
}

static const char* _pntr_app_script_fps(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    int fps = _pntr_app_script_count(script, argv[0], "fps");
    if (pntr_script_get_error(script) == NULL) {
        _pntr_app_script_app(script)->fps = fps;
    }
    return NULL;
}

static const char* _pntr_app_script_size(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    int width = _pntr_app_script_count(script, argv[0], "width");
    int height = _pntr_app_script_count(script, argv[1], "height");
    pntr_color fill = (argc > 2) ? pntr_script_color(script, argv[2], "color") : PNTR_BLANK;
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }

    // Like pntr_script's size, the canvas is resized in place, then the application is told.
    pntr_app* app = _pntr_app_script_app(script);
    if (!pntr_image_resize_canvas(app->screen, width, height, 0, 0, fill)) {
        return pntr_script_error(script, "could not resize to %dx%d", width, height);
    }
    app->width = app->screen->width;
    app->height = app->screen->height;
    return NULL;
}

static const char* _pntr_app_script_until(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    int frames = _pntr_app_script_count(script, argv[0], "frames");
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }

    // The check is an assertion, like "pixel 10 10 white" for "assert pixel 10 10 white".
    char check[PNTR_SCRIPT_LINE_LENGTH];
    const char* rest = text + strspn(text, " \t");
    rest += strcspn(rest, " \t");
    snprintf(check, sizeof(check), "assert %s", rest + strspn(rest, " \t"));

    pntr_app* app = _pntr_app_script_app(script);
    const char* error = pntr_script_check(script, check);

    // A typo or a missing argument won't start passing, so don't wait for it.
    if (error != NULL && (strncmp(error, "unknown command", 15) == 0 || strncmp(error, "usage: ", 7) == 0)) {
        return pntr_script_error(script, "%s", error);
    }

    for (int i = 0; i < frames && error != NULL && !script->stopped; i++) {
        _pntr_app_script_frames(app, 1);
        error = pntr_script_check(script, check);
    }
    if (error != NULL) {
        return pntr_script_error(script, "still failing after %d frames: %s", frames, error);
    }
    return NULL;
}

static const char* _pntr_app_script_record(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    int frames = _pntr_app_script_count(script, argv[1], "frames");
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }

    // Only a single %d, optionally zero padded, so the name is never handed to printf() as is.
    const char* percent = strchr(argv[0], '%');
    const char* end = (percent != NULL) ? percent + 1 : NULL;
    int width = 0;
    while (end != NULL && *end >= '0' && *end <= '9') {
        width = width * 10 + (*end - '0');
        end++;
    }
    if (end == NULL || *end != 'd' || strchr(end, '%') != NULL || width > 16) {
        return "the file name needs a single %d, like frame%03d.png";
    }

    pntr_app* app = _pntr_app_script_app(script);
    for (int i = 0; i < frames && !script->stopped; i++) {
        _pntr_app_script_frames(app, 1);
        char fileName[PNTR_SCRIPT_LINE_LENGTH];
        snprintf(fileName, sizeof(fileName), "%.*s%0*d%s", (int)(percent - argv[0]), argv[0], width, i, end + 1);
        if (!pntr_save_image(app->screen, fileName)) {
            return pntr_script_error(script, "could not save %s", fileName);
        }
    }
    return NULL;
}

// Keyboard

static const char* _pntr_app_script_key_tap(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    return _pntr_app_script_tap(script, "key", argv[0], 0);
}

static const char* _pntr_app_script_keydown(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    return _pntr_app_script_push_input(script, "key", argv[0], 0, true);
}

static const char* _pntr_app_script_keyup(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    return _pntr_app_script_push_input(script, "key", argv[0], 0, false);
}

static const char* _pntr_app_script_type(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)argv;
    for (const char* c = text; *c != '\0'; c++) {
        char name[2] = {*c, '\0'};
        if (_pntr_app_script_key(name) == PNTR_APP_KEY_INVALID) {
            return pntr_script_error(script, "there's no key for \"%c\"", *c);
        }
    }
    for (const char* c = text; *c != '\0' && !script->stopped; c++) {
        // Uppercase letters are typed with shift held.
        char name[8] = {*c, '\0'};
        if (*c >= 'A' && *c <= 'Z') {
            snprintf(name, sizeof(name), "shift+%c", *c);
        }
        _pntr_app_script_tap(script, "key", name, 0);
    }
    return NULL;
}

// Mouse

static const char* _pntr_app_script_mouse(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    float x = pntr_script_float(script, argv[0], "x");
    float y = pntr_script_float(script, argv[1], "y");
    if (pntr_script_get_error(script) == NULL) {
        _pntr_app_script_push_mouse_move(_pntr_app_script_app(script), x, y);
    }
    return NULL;
}

static const char* _pntr_app_script_click(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;

    // An optional position comes first, then the optional button.
    const char* button = (argc > 0) ? argv[0] : "left";
    if (argc >= 2) {
        float x = pntr_script_float(script, argv[0], "x");
        float y = pntr_script_float(script, argv[1], "y");
        if (pntr_script_get_error(script) != NULL) {
            return NULL;
        }
        _pntr_app_script_push_mouse_move(_pntr_app_script_app(script), x, y);
        button = (argc > 2) ? argv[2] : "left";
    }
    return _pntr_app_script_tap(script, "mouse", button, 0);
}

static const char* _pntr_app_script_mousedown(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    return _pntr_app_script_push_input(script, "mouse", (argc > 0) ? argv[0] : "left", 0, true);
}

static const char* _pntr_app_script_mouseup(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    return _pntr_app_script_push_input(script, "mouse", (argc > 0) ? argv[0] : "left", 0, false);
}

static const char* _pntr_app_script_drag(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    float x1 = pntr_script_float(script, argv[0], "x1");
    float y1 = pntr_script_float(script, argv[1], "y1");
    float x2 = pntr_script_float(script, argv[2], "x2");
    float y2 = pntr_script_float(script, argv[3], "y2");
    int frames = (argc > 4) ? _pntr_app_script_count(script, argv[4], "frames") : 10;
    const char* button = (argc > 5) ? argv[5] : "left";
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }

    pntr_app* app = _pntr_app_script_app(script);
    _pntr_app_script_push_mouse_move(app, x1, y1);
    const char* error = _pntr_app_script_push_input(script, "mouse", button, 0, true);
    if (error != NULL) {
        return error;
    }
    _pntr_app_script_frames(app, 1);
    for (int i = 1; i <= frames; i++) {
        float t = (float)i / (float)frames;
        _pntr_app_script_push_mouse_move(app, x1 + (x2 - x1) * t, y1 + (y2 - y1) * t);
        _pntr_app_script_frames(app, 1);
    }
    _pntr_app_script_push_input(script, "mouse", button, 0, false);
    _pntr_app_script_frames(app, 1);
    return NULL;
}

static const char* _pntr_app_script_wheel(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
    event.mouseWheel = pntr_script_int(script, argv[0], "y");
    event.mouseWheelX = (argc > 1) ? pntr_script_int(script, argv[1], "x") : 0;
    if (pntr_script_get_error(script) == NULL) {
        pntr_app_process_event(event.app, &event);
    }
    return NULL;
}

static const char* _pntr_app_script_cursor(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    pntr_color color = (argc > 0) ? pntr_script_color(script, argv[0], "color") : PNTR_WHITE;
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }

    // An arrow pointing up and to the left, with a dark outline so it shows on any background.
    pntr_app* app = _pntr_app_script_app(script);
    int x = (int)app->mouseX, y = (int)app->mouseY;
    pntr_draw_triangle_fill(app->screen, x, y, x, y + 12, x + 8, y + 9, color);
    pntr_draw_line(app->screen, x, y, x, y + 12, PNTR_BLACK);
    pntr_draw_line(app->screen, x, y + 12, x + 8, y + 9, PNTR_BLACK);
    pntr_draw_line(app->screen, x + 8, y + 9, x, y, PNTR_BLACK);
    return NULL;
}

// Gamepad

static const char* _pntr_app_script_gamepad(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    int gamepad = (argc > 1) ? pntr_script_int(script, argv[1], "index") : 0;
    return (pntr_script_get_error(script) != NULL) ? NULL : _pntr_app_script_tap(script, "gamepad", argv[0], gamepad);
}

static const char* _pntr_app_script_gamepaddown(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    int gamepad = (argc > 1) ? pntr_script_int(script, argv[1], "index") : 0;
    return (pntr_script_get_error(script) != NULL) ? NULL : _pntr_app_script_push_input(script, "gamepad", argv[0], gamepad, true);
}

static const char* _pntr_app_script_gamepadup(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    int gamepad = (argc > 1) ? pntr_script_int(script, argv[1], "index") : 0;
    return (pntr_script_get_error(script) != NULL) ? NULL : _pntr_app_script_push_input(script, "gamepad", argv[0], gamepad, false);
}

/**
 * Holds an input down for the frames, then releases it for a frame.
 */
static const char* _pntr_app_script_hold(pntr_script* script, const char* device, int argc, char** argv) {
    int frames = _pntr_app_script_count(script, argv[1], "frames");
    int gamepad = (argc > 2) ? pntr_script_int(script, argv[2], "index") : 0;
    if (pntr_script_get_error(script) != NULL) {
        return NULL;
    }
    const char* error = _pntr_app_script_push_input(script, device, argv[0], gamepad, true);
    if (error != NULL) {
        return error;
    }
    _pntr_app_script_frames(_pntr_app_script_app(script), frames);
    _pntr_app_script_release(script, device, argv[0], gamepad);
    return NULL;
}

static const char* _pntr_app_script_hold_key(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    return _pntr_app_script_hold(script, "key", argc, argv);
}

static const char* _pntr_app_script_hold_mouse(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    return _pntr_app_script_hold(script, "mouse", argc, argv);
}

static const char* _pntr_app_script_hold_gamepad(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    return _pntr_app_script_hold(script, "gamepad", argc, argv);
}

// Events

static const char* _pntr_app_script_drop(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)argv;
    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_FILE_DROPPED;
    event.fileDropped = text;
    pntr_app_process_event(event.app, &event);
    return NULL;
}

static const char* _pntr_app_script_save(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_SAVE;
    pntr_app_manual_save_load_data(event.app, &event, argv[0]);
    return NULL;
}

static const char* _pntr_app_script_load(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    FILE* file = fopen(argv[0], "rb");
    if (file == NULL) {
        return pntr_script_error(script, "could not open %s", argv[0]);
    }
    fclose(file);

    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_LOAD;
    pntr_app_manual_save_load_data(event.app, &event, argv[0]);
    return NULL;
}

static const char* _pntr_app_script_reset(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)argv;
    (void)text;
    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_RESET;
    pntr_app_process_event(event.app, &event);
    return NULL;
}

static const char* _pntr_app_script_cheat(pntr_script* script, int argc, char** argv, const char* text) {
    (void)text;
    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_CHEAT;
    event.cheat = argv[0];
    event.cheatIndex = (argc > 1) ? pntr_script_int(script, argv[1], "index") : 0;
    event.cheatEnabled = (argc < 3) || strcmp(argv[2], "off") != 0;
    if (argc > 2 && strcmp(argv[2], "on") != 0 && strcmp(argv[2], "off") != 0) {
        return pntr_script_error(script, "use on or off, not \"%s\"", argv[2]);
    }
    if (pntr_script_get_error(script) == NULL) {
        pntr_app_process_event(event.app, &event);
    }
    return NULL;
}

static const char* _pntr_app_script_cheatreset(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)argv;
    (void)text;
    pntr_app_event event = {0};
    event.app = _pntr_app_script_app(script);
    event.type = PNTR_APP_EVENTTYPE_CHEAT_RESET;
    pntr_app_process_event(event.app, &event);
    return NULL;
}

static const char* _pntr_app_script_clipboard(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)argv;
    pntr_app_set_clipboard(_pntr_app_script_app(script), text, 0);
    return NULL;
}

static const char* _pntr_app_script_seed(pntr_script* script, int argc, char** argv, const char* text) {
    (void)argc;
    (void)text;
    char* end = NULL;
    unsigned long long seed = strtoull(argv[0], &end, 10);
    if (end == argv[0] || *end != '\0') {
        return pntr_script_error(script, "seed must be a whole number, got \"%s\"", argv[0]);
    }
    pntr_app_random_set_seed(_pntr_app_script_app(script), (uint64_t)seed);
    return NULL;
}

// Values

static const char* _pntr_app_script_get_mouse(pntr_script* script) {
    pntr_app* app = _pntr_app_script_app(script);
    return pntr_script_format(script, "%d %d", (int)app->mouseX, (int)app->mouseY);
}

static const char* _pntr_app_script_get_frame(pntr_script* script) {
    pntr_app* app = _pntr_app_script_app(script);
    return pntr_script_format(script, "%d", ((pntr_app_script_platform*)app->platform)->frame);
}

static const char* _pntr_app_script_get_fps(pntr_script* script) {
    return pntr_script_format(script, "%d", _pntr_app_script_app(script)->fps);
}

bool pntr_app_platform_init(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    pntr_app_script_platform* platform = (pntr_app_script_platform*)pntr_load_memory(sizeof(pntr_app_script_platform));
    if (platform == NULL) {
        return false;
    }
    memset(platform, 0, sizeof(pntr_app_script_platform));

    pntr_script* script = pntr_load_script(app->screen);
    if (script == NULL) {
        pntr_unload_memory(platform);
        return false;
    }
    script->userData = app;
    platform->script = script;
    app->platform = platform;

    // Frames
    pntr_script_add_command(script, "frame [count]", "Run update() count times.", _pntr_app_script_frame);
    pntr_script_add_command(script, "seconds <seconds>", "Run update() for the given time, at the application's fps.", _pntr_app_script_seconds);
    pntr_script_add_command(script, "fps <fps>", "Set the frames per second, which sets the time step.", _pntr_app_script_fps);
    pntr_script_add_command(script, "until <frames> <check>", "Run frames until an assertion passes, like until 120 pixel 10 10 white.", _pntr_app_script_until);
    pntr_script_add_command(script, "size <width> <height> [color]", "Resize the screen, keeping its pixels at the top left.", _pntr_app_script_size);
    pntr_script_add_command(script, "record <file> <frames>", "Run the frames, saving each to a numbered file, like frame%03d.png.", _pntr_app_script_record);

    // Keyboard
    pntr_script_add_command(script, "key <key>", "Tap a key, like enter, a, or shift+down. Takes two frames.", _pntr_app_script_key_tap);
    pntr_script_add_command(script, "keydown <key>", "Press a key, without running a frame.", _pntr_app_script_keydown);
    pntr_script_add_command(script, "keyup <key>", "Release a key, without running a frame.", _pntr_app_script_keyup);
    pntr_script_add_command(script, "type <text>", "Tap a key for each character. Takes two frames per character.", _pntr_app_script_type);

    // Mouse
    pntr_script_add_command(script, "mouse <x> <y>", "Move the mouse.", _pntr_app_script_mouse);
    pntr_script_add_command(script, "click [x] [y] [button]", "Tap a mouse button: left, right, middle, x1 or x2. Takes two frames.", _pntr_app_script_click);
    pntr_script_add_command(script, "mousedown [button]", "Press a mouse button, without running a frame.", _pntr_app_script_mousedown);
    pntr_script_add_command(script, "mouseup [button]", "Release a mouse button, without running a frame.", _pntr_app_script_mouseup);
    pntr_script_add_command(script, "drag <x1> <y1> <x2> <y2> [frames] [button]", "Press at the start, move to the end over the frames, then release.", _pntr_app_script_drag);
    pntr_script_add_command(script, "wheel <y> [x]", "Scroll the mouse wheel.", _pntr_app_script_wheel);
    pntr_script_add_command(script, "cursor [color]", "Draw a mouse pointer at the mouse position.", _pntr_app_script_cursor);

    // Gamepad
    pntr_script_add_command(script, "gamepad <button> [index]", "Tap a gamepad button, like a, start, or lb. Takes two frames.", _pntr_app_script_gamepad);
    pntr_script_add_command(script, "gamepaddown <button> [index]", "Press a gamepad button, without running a frame.", _pntr_app_script_gamepaddown);
    pntr_script_add_command(script, "gamepadup <button> [index]", "Release a gamepad button, without running a frame.", _pntr_app_script_gamepadup);
    pntr_script_add_command(script, "hold key <key> <frames>", "Hold a key down for the frames, then release it.", _pntr_app_script_hold_key);
    pntr_script_add_command(script, "hold mouse <button> <frames>", "Hold a mouse button down for the frames, then release it.", _pntr_app_script_hold_mouse);
    pntr_script_add_command(script, "hold gamepad <button> <frames> [index]", "Hold a gamepad button down for the frames, then release it.", _pntr_app_script_hold_gamepad);

    // Events
    pntr_script_add_command(script, "drop <file>", "Drop a file onto the application.", _pntr_app_script_drop);
    pntr_script_add_command(script, "save <file>", "Save the application's state to a file.", _pntr_app_script_save);
    pntr_script_add_command(script, "load <file>", "Load the application's state from a file.", _pntr_app_script_load);
    pntr_script_add_command(script, "reset", "Reset the application.", _pntr_app_script_reset);
    pntr_script_add_command(script, "cheat <code> [index] [on|off]", "Enable or disable a cheat code.", _pntr_app_script_cheat);
    pntr_script_add_command(script, "cheatreset", "Clear all cheats.", _pntr_app_script_cheatreset);
    pntr_script_add_command(script, "clipboard <text>", "Set the clipboard text.", _pntr_app_script_clipboard);
    pntr_script_add_command(script, "seed <seed>", "Set the random seed.", _pntr_app_script_seed);

    // Values
    pntr_script_add_value(script, "mouse", "assert mouse <x> <y>", "The mouse position.", _pntr_app_script_get_mouse);
    pntr_script_add_value(script, "frame", "assert frame <frame>", "How many frames have run.", _pntr_app_script_get_frame);
    pntr_script_add_value(script, "fps", "assert fps <fps>", "The frames per second.", _pntr_app_script_get_fps);

    // The core's fixed random seed is kept, so runs are repeatable.
    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return;
    }
    pntr_app_script_platform* platform = (pntr_app_script_platform*)app->platform;
    pntr_unload_script(platform->script);
    pntr_unload_memory(platform);
    app->platform = NULL;
}

/**
 * The main entry point of the application, which runs the commands.
 *
 * @see PNTR_APP_MAIN
 */
int main(int argc, char* argv[]) {
    const char* fileName = NULL;
    bool update = false;
    bool failFast = false;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--script=", 9) == 0) {
            fileName = argv[i] + 9;
        }
        else if (strcmp(argv[i], "--update") == 0) {
            update = true;
        }
        else if (strcmp(argv[i], "--fail-fast") == 0) {
            failFast = true;
        }
    }

    pntr_app app = PNTR_APP_MAIN(argc, argv);
    if (!pntr_app_init(&app, argc, argv)) {
        return 1;
    }

    pntr_script* script = pntr_app_script(&app);
    script->update = update;
    script->failFast = failFast;

    // Commands come from the script, or from stdin.
    if (fileName != NULL) {
        pntr_script_run_file(script, fileName);
    }
    else {
        char line[PNTR_SCRIPT_LINE_LENGTH];
        while (!script->stopped && fgets(line, sizeof(line), stdin) != NULL) {
            script->line++;
            pntr_script_run_line(script, line);
        }
    }

    bool failed = script->failed;
    pntr_app_close(&app);
    return failed ? 1 : 0;
}

#endif  // PNTR_APP_SCRIPT_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_SCRIPT
