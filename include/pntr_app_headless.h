/**
 * pntr_app_headless: Runs the application without a window, driven by commands.
 *
 * Commands are read one per line from stdin, or from the file given with --script=FILE. Nothing
 * advances on its own: update() only runs when a command asks for frames, so the same commands
 * always produce the same pixels. Each command replies "ok" or "error: <reason>" on stdout, and
 * the application's own logs go to stderr.
 *
 *     frame [count]              Run update() count times. Defaults to 1.
 *     key <key>                  Tap a key, like "enter", "a", or "shift+down". Takes two frames.
 *     keydown <key>              Press a key, without running a frame.
 *     keyup <key>                Release a key, without running a frame.
 *     text <text>                Tap a key for each character. Takes two frames per character.
 *     mouse <x> <y>              Move the mouse.
 *     click [x y] [button]       Tap a mouse button: left, right, middle, x1 or x2. Takes two frames.
 *     mousedown [button]         Press a mouse button, without running a frame.
 *     mouseup [button]           Release a mouse button, without running a frame.
 *     wheel <y> [x]              Scroll the mouse wheel.
 *     gamepad <button> [index]   Tap a gamepad button, like "a", "start", or "lb". Takes two frames.
 *     gamepaddown <button> [index]
 *     gamepadup <button> [index]
 *     size <width> <height>      Resize the screen.
 *     screenshot <file.png>      Save the screen as it was after the last frame.
 *     quit                       Close the application.
 *
 * Blank lines and lines starting with # are ignored. The application closes at the end of the
 * input, or when update() returns false. The exit code is 1 if any command failed.
 *
 * @code
 * printf 'frame\nkey down\nscreenshot out.png\n' | ./my_app_headless
 * ./my_app_headless --script=steps.txt
 * @endcode
 */
#ifdef PNTR_APP_HEADLESS
#ifndef PNTR_APP_HEADLESS_H__
#define PNTR_APP_HEADLESS_H__

// Platform capabilities, reported by pntr_app_has_feature().
// No sound, clipboard, window title, icon, cursor, file drop, save state or cheats.
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD

// The headless platform runs its own loop, reading commands between frames.
#ifndef PNTR_APP_NO_ENTRY
    #define PNTR_APP_NO_ENTRY
#endif

#ifndef PNTR_APP_HEADLESS_LINE_LENGTH
    /**
     * The longest command line that can be read.
     */
    #define PNTR_APP_HEADLESS_LINE_LENGTH 1024
#endif

#endif  // PNTR_APP_HEADLESS_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_HEADLESS_IMPLEMENTATION_ONCE
#define PNTR_APP_HEADLESS_IMPLEMENTATION_ONCE

#include <stdio.h> // fopen(), fgets(), printf()
#include <stdlib.h> // atoi()
#include <string.h> // strcmp(), strncmp(), strtok()

bool pntr_app_platform_events(pntr_app* app) {
    // Input is pushed by the commands, between frames.
    return app != NULL;
}

bool pntr_app_platform_render(pntr_app* app) {
    // There's no display. The screen is kept as-is, for the screenshot command.
    return app != NULL && app->screen != NULL;
}

bool pntr_app_platform_init(pntr_app* app) {
    // The core's fixed random seed is kept, so runs are repeatable.
    return app != NULL;
}

void pntr_app_platform_close(pntr_app* app) {
    (void)app;
}

bool pntr_app_platform_update_delta_time(pntr_app* app) {
    // A fixed time step, rather than the clock, so that runs are repeatable.
    app->deltaTime = 1.0f / (float)(app->fps > 0 ? app->fps : 60);
    return true;
}

bool pntr_app_platform_set_size(pntr_app* app, int width, int height) {
    (void)app;
    (void)width;
    (void)height;
    return true;
}

#ifndef PNTR_APP_LOG
    #define PNTR_APP_LOG pntr_app_headless_log
    /**
     * Logs to stderr, keeping stdout for the command replies.
     */
    void pntr_app_headless_log(pntr_app_log_type type, const char* message) {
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

/**
 * Runs one frame: update(), then roll the input state over now that update() has seen it.
 *
 * @return False when the application asked to close.
 */
static bool pntr_app_headless_frame(pntr_app* app) {
    pntr_app_platform_update_delta_time(app);
    if (app->update != NULL) {
        pntr_app_update_fps(app);
        if (!app->update(app, app->screen)) {
            return false;
        }
    }
    pntr_app_platform_render(app);
    pntr_app_pre_events(app);
    return true;
}

static pntr_app_key pntr_app_headless_key(const char* name) {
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

static pntr_app_gamepad_button pntr_app_headless_gamepad_button(const char* name) {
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

static pntr_app_mouse_button pntr_app_headless_mouse_button(const char* name) {
    if (name == NULL || strcmp(name, "left") == 0) return PNTR_APP_MOUSE_BUTTON_LEFT;
    if (strcmp(name, "right") == 0) return PNTR_APP_MOUSE_BUTTON_RIGHT;
    if (strcmp(name, "middle") == 0) return PNTR_APP_MOUSE_BUTTON_MIDDLE;
    if (strcmp(name, "x1") == 0) return PNTR_APP_MOUSE_BUTTON_X1;
    if (strcmp(name, "x2") == 0) return PNTR_APP_MOUSE_BUTTON_X2;
    return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
}

/**
 * Presses or releases a key combination like "shift+down". Modifiers are pressed first, and
 * released last.
 *
 * @return False if any of the keys are unknown, in which case nothing is pushed.
 */
static bool pntr_app_headless_push_keys(pntr_app* app, const char* combo, bool down) {
    pntr_app_key keys[8];
    int count = 0;
    const char* start = combo;
    while (start != NULL && *start != '\0' && count < 8) {
        // Split on +, except for a lone "+" or a trailing one like "shift++".
        const char* plus = strchr(start + 1, '+');
        size_t length = (plus != NULL) ? (size_t)(plus - start) : strlen(start);
        char name[32];
        if (length == 0 || length >= sizeof(name)) {
            return false;
        }
        memcpy(name, start, length);
        name[length] = '\0';
        keys[count] = pntr_app_headless_key(name);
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
        pntr_app_process_event(app, &event);
    }
    return true;
}

static void pntr_app_headless_push_mouse_button(pntr_app* app, pntr_app_mouse_button button, bool down) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
    event.mouseButton = button;
    pntr_app_process_event(app, &event);
}

static void pntr_app_headless_push_gamepad_button(pntr_app* app, int gamepad, pntr_app_gamepad_button button, bool down) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = down ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
    event.gamepad = gamepad;
    event.gamepadButton = button;
    pntr_app_process_event(app, &event);
}

/**
 * Runs a single command line.
 *
 * @param running Set to false when the application should close.
 *
 * @return NULL on success, or the reason the command failed.
 */
static const char* pntr_app_headless_command(pntr_app* app, char* line, bool* running) {
    // Split the command from the rest of the line, which text uses as-is.
    char* command = line;
    char* rest = line + strcspn(line, " \t");
    if (*rest != '\0') {
        *rest++ = '\0';
        rest += strspn(rest, " \t");
    }
    char text[PNTR_APP_HEADLESS_LINE_LENGTH];
    strncpy(text, rest, sizeof(text) - 1);
    text[sizeof(text) - 1] = '\0';
    char* arg1 = strtok(rest, " \t");
    char* arg2 = strtok(NULL, " \t");
    char* arg3 = strtok(NULL, " \t");

    if (strcmp(command, "frame") == 0) {
        int count = (arg1 != NULL) ? atoi(arg1) : 1;
        if (count <= 0) {
            return "frame count must be positive";
        }
        for (int i = 0; i < count && *running; i++) {
            *running = pntr_app_headless_frame(app);
        }
        return NULL;
    }

    if (strcmp(command, "key") == 0 || strcmp(command, "keydown") == 0 || strcmp(command, "keyup") == 0) {
        if (arg1 == NULL) {
            return "missing key";
        }
        bool tap = strcmp(command, "key") == 0;
        bool down = tap || strcmp(command, "keydown") == 0;
        if (!pntr_app_headless_push_keys(app, arg1, down)) {
            return "unknown key";
        }
        if (tap) {
            *running = pntr_app_headless_frame(app);
            pntr_app_headless_push_keys(app, arg1, false);
            *running = *running && pntr_app_headless_frame(app);
        }
        return NULL;
    }

    if (strcmp(command, "text") == 0) {
        if (text[0] == '\0') {
            return "missing text";
        }
        for (char* c = text; *c != '\0'; c++) {
            char name[2] = {*c, '\0'};
            if (pntr_app_headless_key(name) == PNTR_APP_KEY_INVALID) {
                return "text has a character without a key";
            }
        }
        for (char* c = text; *c != '\0' && *running; c++) {
            bool upper = *c >= 'A' && *c <= 'Z';
            char name[2] = {*c, '\0'};
            pntr_app_key key = pntr_app_headless_key(name);
            pntr_app_event event = {0};
            event.app = app;
            event.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
            if (upper) {
                event.key = PNTR_APP_KEY_LEFT_SHIFT;
                pntr_app_process_event(app, &event);
            }
            event.key = key;
            pntr_app_process_event(app, &event);
            *running = pntr_app_headless_frame(app);
            event.type = PNTR_APP_EVENTTYPE_KEY_UP;
            pntr_app_process_event(app, &event);
            if (upper) {
                event.key = PNTR_APP_KEY_LEFT_SHIFT;
                pntr_app_process_event(app, &event);
            }
            *running = *running && pntr_app_headless_frame(app);
        }
        return NULL;
    }

    if (strcmp(command, "mouse") == 0) {
        if (arg1 == NULL || arg2 == NULL) {
            return "missing position";
        }
        pntr_app_event event = {0};
        event.app = app;
        event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
        event.mouseX = (float)atof(arg1);
        event.mouseY = (float)atof(arg2);
        pntr_app_process_event(app, &event);
        return NULL;
    }

    if (strcmp(command, "click") == 0) {
        // An optional position comes first, then the optional button.
        const char* buttonName = arg1;
        if (arg1 != NULL && arg2 != NULL) {
            pntr_app_event event = {0};
            event.app = app;
            event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
            event.mouseX = (float)atof(arg1);
            event.mouseY = (float)atof(arg2);
            pntr_app_process_event(app, &event);
            buttonName = arg3;
        }
        pntr_app_mouse_button button = pntr_app_headless_mouse_button(buttonName);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return "unknown mouse button";
        }
        pntr_app_headless_push_mouse_button(app, button, true);
        *running = pntr_app_headless_frame(app);
        pntr_app_headless_push_mouse_button(app, button, false);
        *running = *running && pntr_app_headless_frame(app);
        return NULL;
    }

    if (strcmp(command, "mousedown") == 0 || strcmp(command, "mouseup") == 0) {
        pntr_app_mouse_button button = pntr_app_headless_mouse_button(arg1);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return "unknown mouse button";
        }
        pntr_app_headless_push_mouse_button(app, button, strcmp(command, "mousedown") == 0);
        return NULL;
    }

    if (strcmp(command, "wheel") == 0) {
        if (arg1 == NULL) {
            return "missing wheel amount";
        }
        pntr_app_event event = {0};
        event.app = app;
        event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
        event.mouseWheel = atoi(arg1);
        event.mouseWheelX = (arg2 != NULL) ? atoi(arg2) : 0;
        pntr_app_process_event(app, &event);
        return NULL;
    }

    if (strcmp(command, "gamepad") == 0 || strcmp(command, "gamepaddown") == 0 || strcmp(command, "gamepadup") == 0) {
        pntr_app_gamepad_button button = pntr_app_headless_gamepad_button(arg1);
        if (button == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
            return "unknown gamepad button";
        }
        int gamepad = (arg2 != NULL) ? atoi(arg2) : 0;
        if (gamepad < 0 || gamepad >= PNTR_APP_MAX_GAMEPADS) {
            return "gamepad index out of range";
        }
        bool tap = strcmp(command, "gamepad") == 0;
        pntr_app_headless_push_gamepad_button(app, gamepad, button, tap || strcmp(command, "gamepaddown") == 0);
        if (tap) {
            *running = pntr_app_headless_frame(app);
            pntr_app_headless_push_gamepad_button(app, gamepad, button, false);
            *running = *running && pntr_app_headless_frame(app);
        }
        return NULL;
    }

    if (strcmp(command, "size") == 0) {
        if (arg1 == NULL || arg2 == NULL) {
            return "missing size";
        }
        if (!pntr_app_set_size(app, atoi(arg1), atoi(arg2))) {
            return "could not resize";
        }
        return NULL;
    }

    if (strcmp(command, "screenshot") == 0) {
        if (arg1 == NULL) {
            return "missing file name";
        }
        if (!pntr_save_image(app->screen, arg1)) {
            return "could not save the screenshot";
        }
        return NULL;
    }

    if (strcmp(command, "quit") == 0) {
        *running = false;
        return NULL;
    }

    return "unknown command";
}

/**
 * The main entry point of the application, which runs the commands.
 *
 * @see PNTR_APP_MAIN
 */
int main(int argc, char* argv[]) {
    // Commands come from --script=FILE, or stdin.
    FILE* input = stdin;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--script=", 9) == 0) {
            input = fopen(argv[i] + 9, "r");
            if (input == NULL) {
                fprintf(stderr, "Could not open the script %s\n", argv[i] + 9);
                return 1;
            }
        }
    }

    pntr_app app = PNTR_APP_MAIN(argc, argv);
    if (!pntr_app_init(&app, argc, argv)) {
        if (input != stdin) {
            fclose(input);
        }
        return 1;
    }

    int result = 0;
    bool running = true;
    char line[PNTR_APP_HEADLESS_LINE_LENGTH];
    while (running && fgets(line, sizeof(line), input) != NULL) {
        // Trim the line ending and leading whitespace.
        line[strcspn(line, "\r\n")] = '\0';
        char* start = line + strspn(line, " \t");
        if (start[0] == '\0' || start[0] == '#') {
            continue;
        }

        const char* error = pntr_app_headless_command(&app, start, &running);
        if (error != NULL) {
            printf("error: %s\n", error);
            result = 1;
        }
        else {
            printf("ok\n");
        }
        fflush(stdout);
    }

    if (input != stdin) {
        fclose(input);
    }

    pntr_app_close(&app);

    return result;
}

#endif  // PNTR_APP_HEADLESS_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_HEADLESS
