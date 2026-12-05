/**
 * pntr_app_headless: Runs the application without a window, driven by commands.
 *
 * Commands are read one per line from stdin, or from the file given with --script=FILE. Nothing
 * advances on its own: update() only runs when a command asks for frames, so the same commands
 * always produce the same pixels. Each command replies on stdout with "ok", "ok <value>", or
 * "error: <reason>", and the application's own logs go to stderr. Blank lines and lines starting
 * with # are ignored. The application closes at the end of the input, or when update() returns
 * false. The exit code is 1 if any command failed.
 *
 *     --script=FILE                      Read the commands from a file, rather than stdin. Errors
 *                                        then say where they are, like "error: steps.txt:12: ...".
 *     --fail-fast                        Close at the first command that fails.
 *     --update                           Have assert image save the screen as the image instead.
 *
 * Frames
 *     frame [count]                      Run update() count times. Defaults to 1.
 *     seconds <seconds>                  Run update() for the given time, at the application's fps.
 *
 * Keyboard
 *     key <key>                          Tap a key, like "enter", "a", or "shift+down". Takes two frames.
 *     keydown <key>                      Press a key, without running a frame.
 *     keyup <key>                        Release a key, without running a frame.
 *     type <text>                        Tap a key for each character. Takes two frames per character.
 *
 * Mouse
 *     mouse <x> <y>                      Move the mouse.
 *     click [x y] [button]               Tap a mouse button: left, right, middle, x1 or x2. Takes two frames.
 *     mousedown [button]                 Press a mouse button, without running a frame.
 *     mouseup [button]                   Release a mouse button, without running a frame.
 *     drag <x1> <y1> <x2> <y2> [frames] [button]
 *                                        Press at the start, move to the end over the frames, then release.
 *     wheel <y> [x]                      Scroll the mouse wheel.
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
 *
 * Screen
 *     size <width> <height>              Resize the screen.
 *     screenshot <file.png> [scale]      Save the screen, optionally scaled up.
 *     record <file%03d.png> <frames>     Run the frames, saving each as a numbered screenshot.
 *     ascii [columns]                    Print the screen as ASCII art, before the reply.
 *
 * Drawing, on top of the screen until the next frame. Colors are names like "red", or "#rrggbb[aa]".
 * Angles are in degrees, clockwise from the right.
 *     clear <color>
 *     pixel <x> <y> <color>
 *     rect <x> <y> <width> <height> <color> [thickness]
 *     fillrect <x> <y> <width> <height> <color>
 *     line <x1> <y1> <x2> <y2> <color> [thickness]
 *     polyline <color> [thickness] <x1> <y1> <x2> <y2> ...
 *     circle <x> <y> <radius> <color>
 *     fillcircle <x> <y> <radius> <color>
 *     arc <x> <y> <radius> <start> <end> <color> [thickness]
 *     text <x> <y> <color> <text>        Uses the default font.
 *     image <file> <x> <y>
 *     cursor [color]                     A mouse pointer at the mouse position.
 *
 * Assertions, which fail with what was found instead.
 *     assert image <file.png> [tolerance] [diff.png]
 *                                        The screen matches the image, within the tolerance for each
 *                                        color channel, optionally saving a diff of what's different.
 *                                        Run with --update to save the screen as the image instead.
 *     assert pixel <x> <y> <color> [tolerance]
 *     assert mouse <x> <y>
 *     assert size <width> <height>
 *     assert fps <fps>
 *     assert frame <frame>
 *
 * Script
 *     include <file>                     Run the commands in another file, relative to this one.
 *     echo <text>                        Reply with the text.
 *     get <mouse|size|fps|frame>         Reply with the value.
 *     seed <number>                      Set the random seed.
 *     fps <number>                       Set the frames per second, which sets the time step.
 *     quit                               Close the application.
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
// No sound, window title, icon or cursor.
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD
#define PNTR_APP_HAS_CHEAT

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

#ifndef PNTR_APP_HEADLESS_MAX_ARGS
    /**
     * The most arguments a command can take, like the points of a polyline.
     */
    #define PNTR_APP_HEADLESS_MAX_ARGS 64
#endif

#ifndef PNTR_APP_HEADLESS_MAX_INCLUDE_DEPTH
    /**
     * How deeply include commands can nest, to stop a script from including itself forever.
     */
    #define PNTR_APP_HEADLESS_MAX_INCLUDE_DEPTH 8
#endif

/**
 * Private state for the headless platform, stored in pntr_app::platform.
 */
typedef struct pntr_app_headless_platform {
    int frame; /** How many frames have run. */
    bool running; /** False once the application should close. */
    bool failed; /** Whether any command failed, for the exit code. */
    bool update; /** With --update, assert image saves the screen rather than comparing with it. */
    bool failFast; /** With --fail-fast, the first failed command closes the application. */
    const char* script; /** The script being run, or NULL for stdin. Includes are relative to it. */
    int includeDepth;
    pntr_font* font; /** The default font, loaded on the first draw text. */
} pntr_app_headless_platform;

#endif  // PNTR_APP_HEADLESS_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_HEADLESS_IMPLEMENTATION_ONCE
#define PNTR_APP_HEADLESS_IMPLEMENTATION_ONCE

#include <stdio.h> // fopen(), fgets(), printf()
#include <stdlib.h> // atoi(), atof(), strtoull()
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
    if (app == NULL) {
        return false;
    }

    app->platform = pntr_load_memory(sizeof(pntr_app_headless_platform));
    if (app->platform == NULL) {
        return false;
    }
    memset(app->platform, 0, sizeof(pntr_app_headless_platform));
    ((pntr_app_headless_platform*)app->platform)->running = true;

    // The core's fixed random seed is kept, so runs are repeatable.
    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return;
    }

    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;
    pntr_unload_font(platform->font);
    pntr_unload_memory(app->platform);
    app->platform = NULL;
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
 * Runs frames: update(), then roll the input state over now that update() has seen it.
 */
static void pntr_app_headless_frames(pntr_app* app, int count) {
    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;
    for (int i = 0; i < count && platform->running; i++) {
        pntr_app_platform_update_delta_time(app);
        if (app->update != NULL) {
            pntr_app_update_fps(app);
            if (!app->update(app, app->screen)) {
                platform->running = false;
            }
        }
        pntr_app_platform_render(app);
        pntr_app_pre_events(app);
        platform->frame++;
    }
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
 * Parses a color name like "red", or a hex color like "#ff0000" or "#ff000080".
 */
static bool pntr_app_headless_color(const char* text, pntr_color* color) {
    if (text == NULL) {
        return false;
    }

    if (text[0] == '#') {
        size_t length = strlen(text + 1);
        if (length != 6 && length != 8) {
            return false;
        }
        unsigned char channels[4] = {0, 0, 0, 255};
        for (size_t i = 0; i < length; i++) {
            char c = text[1 + i];
            int digit;
            if (c >= '0' && c <= '9') digit = c - '0';
            else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            else return false;
            channels[i / 2] = (unsigned char)(channels[i / 2] * (i % 2 == 0 ? 0 : 16) + digit);
        }
        *color = pntr_new_color(channels[0], channels[1], channels[2], channels[3]);
        return true;
    }

    // Not static, as the pntr colors aren't constant expressions.
    const struct {
        const char* name;
        pntr_color color;
    } colors[] = {
        {"black", PNTR_BLACK},
        {"white", PNTR_WHITE},
        {"gray", PNTR_GRAY},
        {"red", PNTR_RED},
        {"orange", PNTR_ORANGE},
        {"yellow", PNTR_YELLOW},
        {"green", PNTR_GREEN},
        {"blue", PNTR_BLUE},
        {"purple", PNTR_PURPLE},
        {"pink", PNTR_PINK},
        {"magenta", PNTR_MAGENTA},
        {"brown", PNTR_BROWN},
        {"blank", PNTR_BLANK},
    };
    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
        if (strcmp(text, colors[i].name) == 0) {
            *color = colors[i].color;
            return true;
        }
    }
    return false;
}

/**
 * Whether the two colors are within the tolerance of each other, for every channel.
 */
static bool pntr_app_headless_colors_match(pntr_color a, pntr_color b, int tolerance) {
    int dr = (int)a.rgba.r - (int)b.rgba.r;
    int dg = (int)a.rgba.g - (int)b.rgba.g;
    int db = (int)a.rgba.b - (int)b.rgba.b;
    int da = (int)a.rgba.a - (int)b.rgba.a;
    return dr <= tolerance && -dr <= tolerance && dg <= tolerance && -dg <= tolerance &&
        db <= tolerance && -db <= tolerance && da <= tolerance && -da <= tolerance;
}

/**
 * Fills in a file name pattern like "frame%03d.png" with the number. Only a single %d, optionally
 * zero padded, is allowed, so the pattern is never handed to printf().
 */
static bool pntr_app_headless_file_pattern(char* out, size_t size, const char* pattern, int number) {
    const char* percent = strchr(pattern, '%');
    if (percent == NULL) {
        return false;
    }
    const char* end = percent + 1;
    int width = 0;
    while (*end >= '0' && *end <= '9') {
        width = width * 10 + (*end - '0');
        end++;
    }
    if (*end != 'd' || strchr(end, '%') != NULL || width > 16) {
        return false;
    }

    char digits[32];
    int length = snprintf(digits, sizeof(digits), "%0*d", width, number);
    size_t prefix = (size_t)(percent - pattern);
    size_t suffix = strlen(end + 1);
    if (length < 0 || prefix + (size_t)length + suffix + 1 > size) {
        return false;
    }
    memcpy(out, pattern, prefix);
    memcpy(out + prefix, digits, (size_t)length);
    memcpy(out + prefix + (size_t)length, end + 1, suffix + 1);
    return true;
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

static void pntr_app_headless_push_mouse_move(pntr_app* app, float x, float y) {
    pntr_app_event event = {0};
    event.app = app;
    event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
    event.mouseX = x;
    event.mouseY = y;
    pntr_app_process_event(app, &event);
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
 * Presses or releases a key, mouse or gamepad input, as used by the hold command.
 *
 * @return NULL on success, or the reason it failed.
 */
static const char* pntr_app_headless_push_input(pntr_app* app, const char* device, const char* name, int gamepad, bool down) {
    if (device == NULL || name == NULL) {
        return "missing input";
    }
    if (strcmp(device, "key") == 0) {
        return pntr_app_headless_push_keys(app, name, down) ? NULL : "unknown key";
    }
    if (strcmp(device, "mouse") == 0) {
        pntr_app_mouse_button button = pntr_app_headless_mouse_button(name);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return "unknown mouse button";
        }
        pntr_app_headless_push_mouse_button(app, button, down);
        return NULL;
    }
    if (strcmp(device, "gamepad") == 0) {
        pntr_app_gamepad_button button = pntr_app_headless_gamepad_button(name);
        if (button == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
            return "unknown gamepad button";
        }
        if (gamepad < 0 || gamepad >= PNTR_APP_MAX_GAMEPADS) {
            return "gamepad index out of range";
        }
        pntr_app_headless_push_gamepad_button(app, gamepad, button, down);
        return NULL;
    }
    return "unknown input device, use key, mouse or gamepad";
}

/**
 * Returns the raw text after skipping the given number of whitespace separated words.
 */
static const char* pntr_app_headless_text_after(const char* text, int words) {
    text += strspn(text, " \t");
    for (int i = 0; i < words; i++) {
        text += strcspn(text, " \t");
        text += strspn(text, " \t");
    }
    return text;
}

/**
 * Prints the screen as ASCII art, the given number of characters wide.
 */
static bool pntr_app_headless_ascii(pntr_app* app, int columns) {
    // Characters are about twice as tall as they are wide.
    int rows = columns * app->screen->height / app->screen->width / 2;
    if (rows <= 0) {
        rows = 1;
    }
    pntr_image* scaled = pntr_image_resize(app->screen, columns, rows, PNTR_FILTER_BILINEAR);
    if (scaled == NULL) {
        return false;
    }
    unsigned char* gray = (unsigned char*)pntr_image_to_pixelformat(scaled, NULL, PNTR_PIXELFORMAT_GRAYSCALE);
    pntr_unload_image(scaled);
    if (gray == NULL) {
        return false;
    }

    const char* characters = " .'`^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < columns; x++) {
            putchar(characters[gray[y * columns + x] * 69 / 255]);
        }
        putchar('\n');
    }
    pntr_unload_memory(gray);
    return true;
}

/**
 * Compares the screen with an image, optionally saving a diff that highlights what's different.
 *
 * @return The number of pixels that differ, or -1 if the image couldn't be loaded or is a different size.
 */
static int pntr_app_headless_compare(pntr_app* app, const char* fileName, int tolerance, const char* diffFileName) {
    pntr_image* expected = pntr_load_image(fileName);
    if (expected == NULL) {
        return -1;
    }
    if (expected->width != app->screen->width || expected->height != app->screen->height) {
        pntr_unload_image(expected);
        return -1;
    }

    pntr_image* diff = (diffFileName != NULL) ? pntr_gen_image_color(expected->width, expected->height, PNTR_BLACK) : NULL;
    int different = 0;
    for (int y = 0; y < expected->height; y++) {
        for (int x = 0; x < expected->width; x++) {
            pntr_color actual = pntr_image_get_color(app->screen, x, y);
            if (!pntr_app_headless_colors_match(actual, pntr_image_get_color(expected, x, y), tolerance)) {
                different++;
                if (diff != NULL) {
                    pntr_draw_point(diff, x, y, PNTR_MAGENTA);
                }
            }
            else if (diff != NULL) {
                // Matching pixels are dimmed, so the differences stand out.
                pntr_draw_point(diff, x, y, pntr_new_color((unsigned char)(actual.rgba.r / 3), (unsigned char)(actual.rgba.g / 3), (unsigned char)(actual.rgba.b / 3), 255));
            }
        }
    }

    if (diff != NULL) {
        pntr_save_image(diff, diffFileName);
        pntr_unload_image(diff);
    }
    pntr_unload_image(expected);
    return different;
}

/**
 * Resolves a path relative to the directory of the given script, like C's #include. Absolute
 * paths, and paths from stdin, are kept as they are.
 */
static bool pntr_app_headless_relative_path(char* out, size_t size, const char* script, const char* path) {
    bool absolute = path[0] == '/' || path[0] == '\\' || (path[0] != '\0' && path[1] == ':');
    size_t directory = 0;
    if (script != NULL && !absolute) {
        for (size_t i = 0; script[i] != '\0'; i++) {
            if (script[i] == '/' || script[i] == '\\') {
                directory = i + 1;
            }
        }
    }
    int length = snprintf(out, size, "%.*s%s", (int)directory, script != NULL ? script : "", path);
    return length >= 0 && (size_t)length < size;
}

/**
 * Returned by pntr_app_headless_draw() when the command isn't a drawing command.
 */
static const char PNTR_APP_HEADLESS_NOT_DRAWN[] = "not a drawing command";

/**
 * Runs a drawing command, which draws on top of the screen until the next frame.
 *
 * @return NULL on success, the reason it failed, or PNTR_APP_HEADLESS_NOT_DRAWN.
 */
static const char* pntr_app_headless_draw(pntr_app* app, const char* command, char** args, int count, const char* raw) {
    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;
    pntr_image* screen = app->screen;
    pntr_color color;

    if (strcmp(command, "clear") == 0) {
        if (count < 1 || !pntr_app_headless_color(args[0], &color)) {
            return "usage: clear <color>";
        }
        pntr_clear_background(screen, color);
        return NULL;
    }

    if (strcmp(command, "pixel") == 0) {
        if (count < 3 || !pntr_app_headless_color(args[2], &color)) {
            return "usage: pixel <x> <y> <color>";
        }
        pntr_draw_point(screen, atoi(args[0]), atoi(args[1]), color);
        return NULL;
    }

    if (strcmp(command, "rect") == 0 || strcmp(command, "fillrect") == 0) {
        if (count < 5 || !pntr_app_headless_color(args[4], &color)) {
            return "usage: rect <x> <y> <width> <height> <color> [thickness]";
        }
        int x = atoi(args[0]), y = atoi(args[1]), width = atoi(args[2]), height = atoi(args[3]);
        if (command[0] == 'f') {
            pntr_draw_rectangle_fill(screen, x, y, width, height, color);
        }
        else {
            pntr_draw_rectangle_thick(screen, x, y, width, height, count > 5 ? atoi(args[5]) : 1, color);
        }
        return NULL;
    }

    if (strcmp(command, "line") == 0) {
        if (count < 5 || !pntr_app_headless_color(args[4], &color)) {
            return "usage: line <x1> <y1> <x2> <y2> <color> [thickness]";
        }
        pntr_draw_line_thick(screen, atoi(args[0]), atoi(args[1]), atoi(args[2]), atoi(args[3]), count > 5 ? atoi(args[5]) : 1, color);
        return NULL;
    }

    if (strcmp(command, "circle") == 0 || strcmp(command, "fillcircle") == 0) {
        if (count < 4 || !pntr_app_headless_color(args[3], &color)) {
            return "usage: circle <x> <y> <radius> <color>";
        }
        if (command[0] == 'f') {
            pntr_draw_circle_fill(screen, atoi(args[0]), atoi(args[1]), atoi(args[2]), color);
        }
        else {
            pntr_draw_circle(screen, atoi(args[0]), atoi(args[1]), atoi(args[2]), color);
        }
        return NULL;
    }

    if (strcmp(command, "arc") == 0) {
        if (count < 6 || !pntr_app_headless_color(args[5], &color)) {
            return "usage: arc <x> <y> <radius> <start> <end> <color> [thickness]";
        }
        float radius = (float)atof(args[2]);
        float start = (float)atof(args[3]);
        float end = (float)atof(args[4]);

        // About one segment per two pixels along the arc. pntr stops a segment short of the end
        // angle, so one more segment is added past it.
        float sweep = (end > start) ? end - start : start - end;
        int segments = (int)(radius * sweep * 3.14159265f / 180.0f / 2.0f) + 4;
        float step = (end - start) / (float)segments;
        pntr_draw_arc_thick(screen, atoi(args[0]), atoi(args[1]), radius, start, end + step, segments + 1, count > 6 ? atoi(args[6]) : 1, color);
        return NULL;
    }

    if (strcmp(command, "polyline") == 0) {
        // The color, then an optional thickness, then pairs of points.
        if (count < 1 || !pntr_app_headless_color(args[0], &color)) {
            return "usage: polyline <color> [thickness] <x1> <y1> <x2> <y2> ...";
        }
        int first = (count % 2 == 0) ? 2 : 1;
        int thickness = (first == 2) ? atoi(args[1]) : 1;
        int points = (count - first) / 2;
        if (points < 2) {
            return "usage: polyline <color> [thickness] <x1> <y1> <x2> <y2> ...";
        }
        pntr_vector vectors[PNTR_APP_HEADLESS_MAX_ARGS / 2];
        for (int i = 0; i < points; i++) {
            vectors[i].x = atoi(args[first + i * 2]);
            vectors[i].y = atoi(args[first + i * 2 + 1]);
        }
        pntr_draw_polyline_thick(screen, vectors, points, thickness, color);
        return NULL;
    }

    if (strcmp(command, "text") == 0) {
        if (count < 4 || !pntr_app_headless_color(args[2], &color)) {
            return "usage: text <x> <y> <color> <text>";
        }
        if (platform->font == NULL) {
            platform->font = pntr_load_font_default();
            if (platform->font == NULL) {
                return "no default font, define PNTR_ENABLE_DEFAULT_FONT";
            }
        }
        pntr_draw_text(screen, platform->font, pntr_app_headless_text_after(raw, 3), atoi(args[0]), atoi(args[1]), color);
        return NULL;
    }

    if (strcmp(command, "image") == 0) {
        if (count < 3) {
            return "usage: image <file> <x> <y>";
        }
        pntr_image* image = pntr_load_image(args[0]);
        if (image == NULL) {
            return "could not load the image";
        }
        pntr_draw_image(screen, image, atoi(args[1]), atoi(args[2]));
        pntr_unload_image(image);
        return NULL;
    }

    if (strcmp(command, "cursor") == 0) {
        color = PNTR_WHITE;
        if (count > 0 && !pntr_app_headless_color(args[0], &color)) {
            return "usage: cursor [color]";
        }
        // An arrow pointing up and to the left, with a dark outline so it shows on any background.
        int x = (int)app->mouseX, y = (int)app->mouseY;
        pntr_draw_triangle_fill(screen, x, y, x, y + 12, x + 8, y + 9, color);
        pntr_draw_line(screen, x, y, x, y + 12, PNTR_BLACK);
        pntr_draw_line(screen, x, y + 12, x + 8, y + 9, PNTR_BLACK);
        pntr_draw_line(screen, x + 8, y + 9, x, y, PNTR_BLACK);
        return NULL;
    }

    return PNTR_APP_HEADLESS_NOT_DRAWN;
}

/**
 * Writes a value about the application, as used by get and assert.
 *
 * @return False if the name isn't known.
 */
static bool pntr_app_headless_get(pntr_app* app, const char* name, char* out, size_t size) {
    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;
    if (strcmp(name, "mouse") == 0) {
        snprintf(out, size, "%d %d", (int)app->mouseX, (int)app->mouseY);
    }
    else if (strcmp(name, "size") == 0) {
        snprintf(out, size, "%d %d", app->width, app->height);
    }
    else if (strcmp(name, "fps") == 0) {
        snprintf(out, size, "%d", app->fps);
    }
    else if (strcmp(name, "frame") == 0) {
        snprintf(out, size, "%d", platform->frame);
    }
    else {
        return false;
    }
    return true;
}

/**
 * Checks the screen or the application's state, failing with what was found instead.
 */
static const char* pntr_app_headless_assert(pntr_app* app, char** args, int count, char* reply, size_t replySize) {
    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;
    const char* name = (count > 0) ? args[0] : "";

    if (strcmp(name, "image") == 0) {
        if (count < 2) {
            return "usage: assert image <file.png> [tolerance] [diff.png]";
        }
        if (platform->update) {
            return pntr_save_image(app->screen, args[1]) ? NULL : "could not save the image";
        }
        int different = pntr_app_headless_compare(app, args[1], (count > 2) ? atoi(args[2]) : 0, args[3]);
        if (different < 0) {
            return "could not load the image, or it's a different size";
        }
        if (different > 0) {
            snprintf(reply, replySize, "%d pixels differ", different);
            return reply;
        }
        return NULL;
    }

    if (strcmp(name, "pixel") == 0) {
        pntr_color expected;
        if (count < 4 || !pntr_app_headless_color(args[3], &expected)) {
            return "usage: assert pixel <x> <y> <color> [tolerance]";
        }
        int x = atoi(args[1]), y = atoi(args[2]);
        if (x < 0 || y < 0 || x >= app->screen->width || y >= app->screen->height) {
            return "pixel is outside of the screen";
        }
        pntr_color actual = pntr_image_get_color(app->screen, x, y);
        if (!pntr_app_headless_colors_match(actual, expected, (count > 4) ? atoi(args[4]) : 0)) {
            snprintf(reply, replySize, "pixel is #%02x%02x%02x%02x", actual.rgba.r, actual.rgba.g, actual.rgba.b, actual.rgba.a);
            return reply;
        }
        return NULL;
    }

    // Values from get, compared word by word.
    char actual[64];
    if (!pntr_app_headless_get(app, name, actual, sizeof(actual))) {
        return "unknown assertion, use image, pixel, mouse, size, fps or frame";
    }
    char expected[64] = {0};
    for (int i = 1; i < count; i++) {
        size_t length = strlen(expected);
        snprintf(expected + length, sizeof(expected) - length, (i > 1) ? " %s" : "%s", args[i]);
    }
    if (strcmp(actual, expected) != 0) {
        snprintf(reply, replySize, "%s is %s", name, actual);
        return reply;
    }
    return NULL;
}

static bool pntr_app_headless_run(pntr_app* app, FILE* input, const char* script);

/**
 * Runs a single command line.
 *
 * @param reply Set to a value to reply with, after "ok".
 *
 * @return NULL on success, or the reason the command failed.
 */
static const char* pntr_app_headless_command(pntr_app* app, char* line, char* reply, size_t replySize) {
    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;

    // Keep the raw text after the command, for commands that take text with spaces.
    char raw[PNTR_APP_HEADLESS_LINE_LENGTH];
    snprintf(raw, sizeof(raw), "%s", pntr_app_headless_text_after(line, 1));

    char* command = strtok(line, " \t");
    char* args[PNTR_APP_HEADLESS_MAX_ARGS];
    int count = 0;
    char* arg;
    while (count < PNTR_APP_HEADLESS_MAX_ARGS && (arg = strtok(NULL, " \t")) != NULL) {
        args[count++] = arg;
    }
    for (int i = count; i < PNTR_APP_HEADLESS_MAX_ARGS; i++) {
        args[i] = NULL;
    }

    // Frames
    if (strcmp(command, "frame") == 0) {
        int frames = (count > 0) ? atoi(args[0]) : 1;
        if (frames <= 0) {
            return "frame count must be positive";
        }
        pntr_app_headless_frames(app, frames);
        return NULL;
    }

    if (strcmp(command, "seconds") == 0) {
        float seconds = (count > 0) ? (float)atof(args[0]) : 0.0f;
        int frames = (int)(seconds * (float)(app->fps > 0 ? app->fps : 60) + 0.5f);
        if (frames <= 0) {
            return "seconds must be positive";
        }
        pntr_app_headless_frames(app, frames);
        return NULL;
    }

    // Keyboard
    if (strcmp(command, "key") == 0 || strcmp(command, "keydown") == 0 || strcmp(command, "keyup") == 0) {
        if (count < 1) {
            return "missing key";
        }
        bool tap = strcmp(command, "key") == 0;
        if (!pntr_app_headless_push_keys(app, args[0], tap || strcmp(command, "keydown") == 0)) {
            return "unknown key";
        }
        if (tap) {
            pntr_app_headless_frames(app, 1);
            pntr_app_headless_push_keys(app, args[0], false);
            pntr_app_headless_frames(app, 1);
        }
        return NULL;
    }

    if (strcmp(command, "type") == 0) {
        if (raw[0] == '\0') {
            return "missing text";
        }
        for (const char* c = raw; *c != '\0'; c++) {
            char name[2] = {*c, '\0'};
            if (pntr_app_headless_key(name) == PNTR_APP_KEY_INVALID) {
                return "text has a character without a key";
            }
        }
        for (const char* c = raw; *c != '\0' && platform->running; c++) {
            // Uppercase letters are typed with shift held.
            char name[8] = {*c, '\0'};
            if (*c >= 'A' && *c <= 'Z') {
                snprintf(name, sizeof(name), "shift+%c", *c);
            }
            pntr_app_headless_push_keys(app, name, true);
            pntr_app_headless_frames(app, 1);
            pntr_app_headless_push_keys(app, name, false);
            pntr_app_headless_frames(app, 1);
        }
        return NULL;
    }

    // Mouse
    if (strcmp(command, "mouse") == 0) {
        if (count < 2) {
            return "missing position";
        }
        pntr_app_headless_push_mouse_move(app, (float)atof(args[0]), (float)atof(args[1]));
        return NULL;
    }

    if (strcmp(command, "click") == 0) {
        // An optional position comes first, then the optional button.
        const char* buttonName = args[0];
        if (count >= 2) {
            pntr_app_headless_push_mouse_move(app, (float)atof(args[0]), (float)atof(args[1]));
            buttonName = args[2];
        }
        pntr_app_mouse_button button = pntr_app_headless_mouse_button(buttonName);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return "unknown mouse button";
        }
        pntr_app_headless_push_mouse_button(app, button, true);
        pntr_app_headless_frames(app, 1);
        pntr_app_headless_push_mouse_button(app, button, false);
        pntr_app_headless_frames(app, 1);
        return NULL;
    }

    if (strcmp(command, "mousedown") == 0 || strcmp(command, "mouseup") == 0) {
        pntr_app_mouse_button button = pntr_app_headless_mouse_button(args[0]);
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return "unknown mouse button";
        }
        pntr_app_headless_push_mouse_button(app, button, strcmp(command, "mousedown") == 0);
        return NULL;
    }

    if (strcmp(command, "drag") == 0) {
        if (count < 4) {
            return "usage: drag <x1> <y1> <x2> <y2> [frames] [button]";
        }
        float x1 = (float)atof(args[0]), y1 = (float)atof(args[1]);
        float x2 = (float)atof(args[2]), y2 = (float)atof(args[3]);
        int frames = (count > 4) ? atoi(args[4]) : 10;
        pntr_app_mouse_button button = pntr_app_headless_mouse_button(args[5]);
        if (frames <= 0) {
            return "frame count must be positive";
        }
        if (button == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
            return "unknown mouse button";
        }
        pntr_app_headless_push_mouse_move(app, x1, y1);
        pntr_app_headless_push_mouse_button(app, button, true);
        pntr_app_headless_frames(app, 1);
        for (int i = 1; i <= frames; i++) {
            float t = (float)i / (float)frames;
            pntr_app_headless_push_mouse_move(app, x1 + (x2 - x1) * t, y1 + (y2 - y1) * t);
            pntr_app_headless_frames(app, 1);
        }
        pntr_app_headless_push_mouse_button(app, button, false);
        pntr_app_headless_frames(app, 1);
        return NULL;
    }

    if (strcmp(command, "wheel") == 0) {
        if (count < 1) {
            return "missing wheel amount";
        }
        pntr_app_event event = {0};
        event.app = app;
        event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
        event.mouseWheel = atoi(args[0]);
        event.mouseWheelX = (count > 1) ? atoi(args[1]) : 0;
        pntr_app_process_event(app, &event);
        return NULL;
    }

    // Gamepad
    if (strcmp(command, "gamepad") == 0 || strcmp(command, "gamepaddown") == 0 || strcmp(command, "gamepadup") == 0) {
        bool tap = strcmp(command, "gamepad") == 0;
        int gamepad = (count > 1) ? atoi(args[1]) : 0;
        const char* error = pntr_app_headless_push_input(app, "gamepad", args[0], gamepad, tap || strcmp(command, "gamepaddown") == 0);
        if (error != NULL) {
            return error;
        }
        if (tap) {
            pntr_app_headless_frames(app, 1);
            pntr_app_headless_push_input(app, "gamepad", args[0], gamepad, false);
            pntr_app_headless_frames(app, 1);
        }
        return NULL;
    }

    if (strcmp(command, "hold") == 0) {
        if (count < 3) {
            return "usage: hold <key|mouse|gamepad> <name> <frames> [index]";
        }
        int frames = atoi(args[2]);
        int gamepad = (count > 3) ? atoi(args[3]) : 0;
        if (frames <= 0) {
            return "frame count must be positive";
        }
        const char* error = pntr_app_headless_push_input(app, args[0], args[1], gamepad, true);
        if (error != NULL) {
            return error;
        }
        pntr_app_headless_frames(app, frames);
        pntr_app_headless_push_input(app, args[0], args[1], gamepad, false);
        pntr_app_headless_frames(app, 1);
        return NULL;
    }

    // Events
    if (strcmp(command, "drop") == 0) {
        if (raw[0] == '\0') {
            return "missing file";
        }
        pntr_app_event event = {0};
        event.app = app;
        event.type = PNTR_APP_EVENTTYPE_FILE_DROPPED;
        event.fileDropped = raw;
        pntr_app_process_event(app, &event);
        return NULL;
    }

    if (strcmp(command, "save") == 0 || strcmp(command, "load") == 0) {
        if (count < 1) {
            return "missing file";
        }
        bool save = strcmp(command, "save") == 0;
        if (!save) {
            FILE* file = fopen(args[0], "rb");
            if (file == NULL) {
                return "could not open the file";
            }
            fclose(file);
        }
        pntr_app_event event = {0};
        event.app = app;
        event.type = save ? PNTR_APP_EVENTTYPE_SAVE : PNTR_APP_EVENTTYPE_LOAD;
        pntr_app_manual_save_load_data(app, &event, args[0]);
        return NULL;
    }

    if (strcmp(command, "reset") == 0 || strcmp(command, "cheatreset") == 0) {
        pntr_app_event event = {0};
        event.app = app;
        event.type = (command[0] == 'r') ? PNTR_APP_EVENTTYPE_RESET : PNTR_APP_EVENTTYPE_CHEAT_RESET;
        pntr_app_process_event(app, &event);
        return NULL;
    }

    if (strcmp(command, "cheat") == 0) {
        if (count < 1) {
            return "missing cheat code";
        }
        pntr_app_event event = {0};
        event.app = app;
        event.type = PNTR_APP_EVENTTYPE_CHEAT;
        event.cheat = args[0];
        event.cheatIndex = (count > 1) ? atoi(args[1]) : 0;
        event.cheatEnabled = (count < 3) || strcmp(args[2], "off") != 0;
        pntr_app_process_event(app, &event);
        return NULL;
    }

    if (strcmp(command, "clipboard") == 0) {
        pntr_app_set_clipboard(app, raw, 0);
        return NULL;
    }

    // Screen
    if (strcmp(command, "size") == 0) {
        if (count < 2) {
            return "missing size";
        }
        if (!pntr_app_set_size(app, atoi(args[0]), atoi(args[1]))) {
            return "could not resize";
        }
        return NULL;
    }

    if (strcmp(command, "screenshot") == 0) {
        if (count < 1) {
            return "missing file name";
        }
        int scale = (count > 1) ? atoi(args[1]) : 1;
        if (scale <= 0) {
            return "scale must be positive";
        }
        pntr_image* image = (scale == 1) ? app->screen : pntr_image_scale(app->screen, (float)scale, (float)scale, PNTR_FILTER_NEARESTNEIGHBOR);
        bool saved = image != NULL && pntr_save_image(image, args[0]);
        if (image != app->screen) {
            pntr_unload_image(image);
        }
        return saved ? NULL : "could not save the screenshot";
    }

    if (strcmp(command, "record") == 0) {
        if (count < 2) {
            return "usage: record <file%03d.png> <frames>";
        }
        int frames = atoi(args[1]);
        if (frames <= 0) {
            return "frame count must be positive";
        }
        char fileName[PNTR_APP_HEADLESS_LINE_LENGTH];
        if (!pntr_app_headless_file_pattern(fileName, sizeof(fileName), args[0], 0)) {
            return "the file name needs a single %d, like frame%03d.png";
        }
        for (int i = 0; i < frames && platform->running; i++) {
            pntr_app_headless_frames(app, 1);
            pntr_app_headless_file_pattern(fileName, sizeof(fileName), args[0], i);
            if (!pntr_save_image(app->screen, fileName)) {
                return "could not save the screenshot";
            }
        }
        return NULL;
    }

    if (strcmp(command, "ascii") == 0) {
        int columns = (count > 0) ? atoi(args[0]) : 80;
        if (columns <= 0) {
            return "columns must be positive";
        }
        return pntr_app_headless_ascii(app, columns) ? NULL : "could not convert the screen";
    }

    if (strcmp(command, "assert") == 0) {
        return pntr_app_headless_assert(app, args, count, reply, replySize);
    }

    // Script
    if (strcmp(command, "include") == 0) {
        if (count < 1) {
            return "missing file";
        }
        if (platform->includeDepth >= PNTR_APP_HEADLESS_MAX_INCLUDE_DEPTH) {
            return "includes are nested too deeply";
        }
        char path[PNTR_APP_HEADLESS_LINE_LENGTH];
        if (!pntr_app_headless_relative_path(path, sizeof(path), platform->script, args[0])) {
            return "the file path is too long";
        }
        FILE* file = fopen(path, "r");
        if (file == NULL) {
            return "could not open the file";
        }
        const char* script = platform->script;
        platform->includeDepth++;
        bool succeeded = pntr_app_headless_run(app, file, path);
        platform->includeDepth--;
        platform->script = script;
        fclose(file);
        return succeeded ? NULL : "a command in the included file failed";
    }

    if (strcmp(command, "echo") == 0) {
        snprintf(reply, replySize, "%s", raw);
        return NULL;
    }

    if (strcmp(command, "get") == 0) {
        return pntr_app_headless_get(app, (count > 0) ? args[0] : "", reply, replySize) ? NULL : "unknown value, use mouse, size, fps or frame";
    }

    if (strcmp(command, "seed") == 0) {
        if (count < 1) {
            return "missing seed";
        }
        pntr_app_random_set_seed(app, (uint64_t)strtoull(args[0], NULL, 10));
        return NULL;
    }

    if (strcmp(command, "fps") == 0) {
        int fps = (count > 0) ? atoi(args[0]) : 0;
        if (fps <= 0) {
            return "fps must be positive";
        }
        app->fps = fps;
        return NULL;
    }

    if (strcmp(command, "quit") == 0) {
        platform->running = false;
        return NULL;
    }

    // Drawing
    const char* drawn = pntr_app_headless_draw(app, command, args, count, raw);
    return (drawn != PNTR_APP_HEADLESS_NOT_DRAWN) ? drawn : "unknown command";
}

/**
 * Runs each command in the input, replying to each. Errors from a script say where they are.
 *
 * @param script The file name of the input, or NULL for stdin.
 *
 * @return False if any of the commands failed.
 */
static bool pntr_app_headless_run(pntr_app* app, FILE* input, const char* script) {
    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app->platform;
    bool succeeded = true;
    int lineNumber = 0;
    char line[PNTR_APP_HEADLESS_LINE_LENGTH];
    while (platform->running && fgets(line, sizeof(line), input) != NULL) {
        lineNumber++;

        // Trim the line ending and leading whitespace.
        line[strcspn(line, "\r\n")] = '\0';
        char* start = line + strspn(line, " \t");
        if (start[0] == '\0' || start[0] == '#') {
            continue;
        }

        // Includes run within the command, so set the script for every command.
        platform->script = script;
        char reply[PNTR_APP_HEADLESS_LINE_LENGTH] = {0};
        const char* error = pntr_app_headless_command(app, start, reply, sizeof(reply));
        if (error != NULL) {
            if (script != NULL) {
                printf("error: %s:%d: %s\n", script, lineNumber, error);
            }
            else {
                printf("error: %s\n", error);
            }
            succeeded = false;
            platform->failed = true;
            if (platform->failFast) {
                platform->running = false;
            }
        }
        else if (reply[0] != '\0') {
            printf("ok %s\n", reply);
        }
        else {
            printf("ok\n");
        }
        fflush(stdout);
    }
    return succeeded;
}

/**
 * The main entry point of the application, which runs the commands.
 *
 * @see PNTR_APP_MAIN
 */
int main(int argc, char* argv[]) {
    // Commands come from --script=FILE, or stdin.
    FILE* input = stdin;
    const char* script = NULL;
    bool update = false;
    bool failFast = false;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--script=", 9) == 0) {
            script = argv[i] + 9;
            input = fopen(script, "r");
            if (input == NULL) {
                fprintf(stderr, "Could not open the script %s\n", argv[i] + 9);
                return 1;
            }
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
        if (input != stdin) {
            fclose(input);
        }
        return 1;
    }

    pntr_app_headless_platform* platform = (pntr_app_headless_platform*)app.platform;
    platform->update = update;
    platform->failFast = failFast;
    pntr_app_headless_run(&app, input, script);
    bool failed = platform->failed;

    if (input != stdin) {
        fclose(input);
    }

    pntr_app_close(&app);

    return failed ? 1 : 0;
}

#endif  // PNTR_APP_HEADLESS_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_HEADLESS
