/**********************************************************************************************
*
*   pntr_app - Manage a pntr application for a number of different platforms.
*
*   Copyright 2023 Rob Loach (@RobLoach)
*
*   DEPENDENCIES:
*       pntr https://github.com/robloach/pntr
*
*   CONFIGURATION:
*       PNTR_APP_CLI
*       PNTR_APP_ESP32
*       PNTR_APP_TCL
*       PNTR_APP_SDL
*       PNTR_APP_LIBRETRO
*       PNTR_APP_RAYLIB
*       PNTR_APP_RGFW
*       PNTR_APP_WEB
*       PNTR_APP_GIF_FPS: The frames per second of a recording, 30 by default
*       PNTR_APP_NO_GIF: Leave out recording, and the GIF encoder with it, as libretro and ESP32 do
*       PNTR_APP_ENABLE_GIF: Have recording on libretro and ESP32 too
*
*   LICENSE: zlib/libpng
*
*   pntr_app is licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software:
*
*   This software is provided "as-is", without any express or implied warranty. In no event
*   will the authors be held liable for any damages arising from the use of this software.
*
*   Permission is granted to anyone to use this software for any purpose, including commercial
*   applications, and to alter it and redistribute it freely, subject to the following restrictions:
*
*     1. The origin of this software must not be misrepresented; you must not claim that you
*     wrote the original software. If you use this software in a product, an acknowledgment
*     in the product documentation would be appreciated but is not required.
*
*     2. Altered source versions must be plainly marked as such, and must not be misrepresented
*     as being the original software.
*
*     3. This notice may not be removed or altered from any source distribution.
*
**********************************************************************************************/

#ifndef PNTR_APP_H__
#define PNTR_APP_H__

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Platform Detection
#include "pntr_app_platform.h"

// pntr.h
#ifndef PNTR_APP_PNTR_H
    #define PNTR_APP_PNTR_H "pntr.h"
#endif
#ifdef PNTR_IMPLEMENTATION
    // The PNTR_IMPLEMENTATION is handled later on in with PNTR_APP_IMPLEMENTATION.
    #undef PNTR_IMPLEMENTATION
#endif
#include PNTR_APP_PNTR_H

#include <stdint.h> // uint64_t

// Random Number Generator
#include "external/prand.h"

#ifndef PNTR_APP_API
    #define PNTR_APP_API PNTR_API
#endif

/**
 * Key code.
 */
typedef enum pntr_app_key {
    PNTR_APP_KEY_INVALID          = 0,
    PNTR_APP_KEY_FIRST            = 32,
    PNTR_APP_KEY_SPACE            = 32,
    PNTR_APP_KEY_APOSTROPHE       = 39,  /* ' */
    PNTR_APP_KEY_COMMA            = 44,  /* , */
    PNTR_APP_KEY_MINUS            = 45,  /* - */
    PNTR_APP_KEY_PERIOD           = 46,  /* . */
    PNTR_APP_KEY_SLASH            = 47,  /* / */
    PNTR_APP_KEY_0                = 48,
    PNTR_APP_KEY_1                = 49,
    PNTR_APP_KEY_2                = 50,
    PNTR_APP_KEY_3                = 51,
    PNTR_APP_KEY_4                = 52,
    PNTR_APP_KEY_5                = 53,
    PNTR_APP_KEY_6                = 54,
    PNTR_APP_KEY_7                = 55,
    PNTR_APP_KEY_8                = 56,
    PNTR_APP_KEY_9                = 57,
    PNTR_APP_KEY_SEMICOLON        = 59,  /* ; */
    PNTR_APP_KEY_EQUAL            = 61,  /* = */
    PNTR_APP_KEY_A                = 65,
    PNTR_APP_KEY_B                = 66,
    PNTR_APP_KEY_C                = 67,
    PNTR_APP_KEY_D                = 68,
    PNTR_APP_KEY_E                = 69,
    PNTR_APP_KEY_F                = 70,
    PNTR_APP_KEY_G                = 71,
    PNTR_APP_KEY_H                = 72,
    PNTR_APP_KEY_I                = 73,
    PNTR_APP_KEY_J                = 74,
    PNTR_APP_KEY_K                = 75,
    PNTR_APP_KEY_L                = 76,
    PNTR_APP_KEY_M                = 77,
    PNTR_APP_KEY_N                = 78,
    PNTR_APP_KEY_O                = 79,
    PNTR_APP_KEY_P                = 80,
    PNTR_APP_KEY_Q                = 81,
    PNTR_APP_KEY_R                = 82,
    PNTR_APP_KEY_S                = 83,
    PNTR_APP_KEY_T                = 84,
    PNTR_APP_KEY_U                = 85,
    PNTR_APP_KEY_V                = 86,
    PNTR_APP_KEY_W                = 87,
    PNTR_APP_KEY_X                = 88,
    PNTR_APP_KEY_Y                = 89,
    PNTR_APP_KEY_Z                = 90,
    PNTR_APP_KEY_LEFT_BRACKET     = 91,  /* [ */
    PNTR_APP_KEY_BACKSLASH        = 92,  /* \ */
    PNTR_APP_KEY_RIGHT_BRACKET    = 93,  /* ] */
    PNTR_APP_KEY_GRAVE_ACCENT     = 96,  /* ` */
    PNTR_APP_KEY_WORLD_1          = 161, /* non-US #1 */
    PNTR_APP_KEY_WORLD_2          = 162, /* non-US #2 */
    PNTR_APP_KEY_ESCAPE           = 256,
    PNTR_APP_KEY_ENTER            = 257,
    PNTR_APP_KEY_TAB              = 258,
    PNTR_APP_KEY_BACKSPACE        = 259,
    PNTR_APP_KEY_INSERT           = 260,
    PNTR_APP_KEY_DELETE           = 261,
    PNTR_APP_KEY_RIGHT            = 262,
    PNTR_APP_KEY_LEFT             = 263,
    PNTR_APP_KEY_DOWN             = 264,
    PNTR_APP_KEY_UP               = 265,
    PNTR_APP_KEY_PAGE_UP          = 266,
    PNTR_APP_KEY_PAGE_DOWN        = 267,
    PNTR_APP_KEY_HOME             = 268,
    PNTR_APP_KEY_END              = 269,
    PNTR_APP_KEY_CAPS_LOCK        = 280,
    PNTR_APP_KEY_SCROLL_LOCK      = 281,
    PNTR_APP_KEY_NUM_LOCK         = 282,
    PNTR_APP_KEY_PRINT_SCREEN     = 283,
    PNTR_APP_KEY_PAUSE            = 284,
    PNTR_APP_KEY_F1               = 290,
    PNTR_APP_KEY_F2               = 291,
    PNTR_APP_KEY_F3               = 292,
    PNTR_APP_KEY_F4               = 293,
    PNTR_APP_KEY_F5               = 294,
    PNTR_APP_KEY_F6               = 295,
    PNTR_APP_KEY_F7               = 296,
    PNTR_APP_KEY_F8               = 297,
    PNTR_APP_KEY_F9               = 298,
    PNTR_APP_KEY_F10              = 299,
    PNTR_APP_KEY_F11              = 300,
    PNTR_APP_KEY_F12              = 301,
    PNTR_APP_KEY_F13              = 302,
    PNTR_APP_KEY_F14              = 303,
    PNTR_APP_KEY_F15              = 304,
    PNTR_APP_KEY_F16              = 305,
    PNTR_APP_KEY_F17              = 306,
    PNTR_APP_KEY_F18              = 307,
    PNTR_APP_KEY_F19              = 308,
    PNTR_APP_KEY_F20              = 309,
    PNTR_APP_KEY_F21              = 310,
    PNTR_APP_KEY_F22              = 311,
    PNTR_APP_KEY_F23              = 312,
    PNTR_APP_KEY_F24              = 313,
    PNTR_APP_KEY_F25              = 314,
    PNTR_APP_KEY_KP_0             = 320,
    PNTR_APP_KEY_KP_1             = 321,
    PNTR_APP_KEY_KP_2             = 322,
    PNTR_APP_KEY_KP_3             = 323,
    PNTR_APP_KEY_KP_4             = 324,
    PNTR_APP_KEY_KP_5             = 325,
    PNTR_APP_KEY_KP_6             = 326,
    PNTR_APP_KEY_KP_7             = 327,
    PNTR_APP_KEY_KP_8             = 328,
    PNTR_APP_KEY_KP_9             = 329,
    PNTR_APP_KEY_KP_DECIMAL       = 330,
    PNTR_APP_KEY_KP_DIVIDE        = 331,
    PNTR_APP_KEY_KP_MULTIPLY      = 332,
    PNTR_APP_KEY_KP_SUBTRACT      = 333,
    PNTR_APP_KEY_KP_ADD           = 334,
    PNTR_APP_KEY_KP_ENTER         = 335,
    PNTR_APP_KEY_KP_EQUAL         = 336,
    PNTR_APP_KEY_LEFT_SHIFT       = 340,
    PNTR_APP_KEY_LEFT_CONTROL     = 341,
    PNTR_APP_KEY_LEFT_ALT         = 342,
    PNTR_APP_KEY_LEFT_SUPER       = 343,
    PNTR_APP_KEY_RIGHT_SHIFT      = 344,
    PNTR_APP_KEY_RIGHT_CONTROL    = 345,
    PNTR_APP_KEY_RIGHT_ALT        = 346,
    PNTR_APP_KEY_RIGHT_SUPER      = 347,
    PNTR_APP_KEY_MENU             = 348,
    PNTR_APP_KEY_LAST
} pntr_app_key;

#ifndef PNTR_APP_MAX_GAMEPADS
/**
 * The maximum number of supported gamepads
 */
#define PNTR_APP_MAX_GAMEPADS 4
#endif

/**
 * Gamepad button.
 */
typedef enum pntr_app_gamepad_button {
    PNTR_APP_GAMEPAD_BUTTON_UNKNOWN = 0,        // Unknown button, just for error checking
    PNTR_APP_GAMEPAD_BUTTON_FIRST = 1,
    PNTR_APP_GAMEPAD_BUTTON_UP = 1,             // Gamepad left DPAD up button
    PNTR_APP_GAMEPAD_BUTTON_RIGHT,              // Gamepad left DPAD right button
    PNTR_APP_GAMEPAD_BUTTON_DOWN,               // Gamepad left DPAD down button
    PNTR_APP_GAMEPAD_BUTTON_LEFT,               // Gamepad left DPAD left button
    PNTR_APP_GAMEPAD_BUTTON_Y,                  // Gamepad right button up (i.e. PS3: Triangle, Xbox: Y)
    PNTR_APP_GAMEPAD_BUTTON_B,                  // Gamepad right button right (i.e. PS3: Square, Xbox: X)
    PNTR_APP_GAMEPAD_BUTTON_A,                  // Gamepad right button down (i.e. PS3: Cross, Xbox: A)
    PNTR_APP_GAMEPAD_BUTTON_X,                  // Gamepad right button left (i.e. PS3: Circle, Xbox: B)
    PNTR_APP_GAMEPAD_BUTTON_LEFT_SHOULDER,      // Gamepad top/back trigger left (first), it could be a trailing button
    PNTR_APP_GAMEPAD_BUTTON_LEFT_TRIGGER,       // Gamepad top/back trigger left (second), it could be a trailing button
    PNTR_APP_GAMEPAD_BUTTON_RIGHT_SHOULDER,     // Gamepad top/back trigger right (one), it could be a trailing button
    PNTR_APP_GAMEPAD_BUTTON_RIGHT_TRIGGER,      // Gamepad top/back trigger right (second), it could be a trailing button
    PNTR_APP_GAMEPAD_BUTTON_SELECT,             // Gamepad center buttons, left one (i.e. PS3: Select)
    PNTR_APP_GAMEPAD_BUTTON_MENU,               // Gamepad center buttons, middle one (i.e. PS3: PS, Xbox: XBOX)
    PNTR_APP_GAMEPAD_BUTTON_START,              // Gamepad center buttons, right one (i.e. PS3: Start)
    PNTR_APP_GAMEPAD_BUTTON_LEFT_THUMB,         // Gamepad joystick pressed button left
    PNTR_APP_GAMEPAD_BUTTON_RIGHT_THUMB,        // Gamepad joystick pressed button right
    PNTR_APP_GAMEPAD_BUTTON_LAST
} pntr_app_gamepad_button;

/**
 * Mouse button.
 */
typedef enum pntr_app_mouse_button {
    PNTR_APP_MOUSE_BUTTON_UNKNOWN = 0,
    PNTR_APP_MOUSE_BUTTON_FIRST = 1,
    PNTR_APP_MOUSE_BUTTON_LEFT = 1,
    PNTR_APP_MOUSE_BUTTON_RIGHT = 2,
    PNTR_APP_MOUSE_BUTTON_MIDDLE = 3,
    PNTR_APP_MOUSE_BUTTON_X1 = 4,
    PNTR_APP_MOUSE_BUTTON_X2 = 5,
    PNTR_APP_MOUSE_BUTTON_LAST
} pntr_app_mouse_button;

/**
 * A list of events that are passed through pntr_app::event.
 *
 * @see pntr_app::event
 * @see pntr_app_event
 */
typedef enum pntr_app_event_type {
    PNTR_APP_EVENTTYPE_UNKNOWN = 0,
    PNTR_APP_EVENTTYPE_KEY_DOWN,
    PNTR_APP_EVENTTYPE_KEY_UP,
    PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN,
    PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP,
    PNTR_APP_EVENTTYPE_MOUSE_MOVE,
    PNTR_APP_EVENTTYPE_MOUSE_WHEEL,
    PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN,
    PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP,

    /**
     * Evoked when a file is drag and dropped onto the application.
     *
     * @see pntr_app_event::fileDropped
     */
    PNTR_APP_EVENTTYPE_FILE_DROPPED,

    /**
     * Evoked when a cheat is entered into, or toggled in, the application.
     *
     * @see pntr_app_event::cheat
     * @see pntr_app_event::cheatIndex
     * @see pntr_app_event::cheatEnabled
     * TODO: Add cheat support to CLI, raylib, SDL, web.
     */
    PNTR_APP_EVENTTYPE_CHEAT,

    /**
     * Evoked when the application is requested to save its current state.
     *
     * The `pntr_app_event::save` `void*` variable will point to a zeroed memory bucket where the
     * state is to be written, and `pntr_app_event::save_size` holds its capacity. Set
     * `pntr_app_event::save_size` to the number of bytes actually written. Left unchanged, the
     * whole buffer is saved.
     *
     * @see pntr_app_event::save
     * @see pntr_app_set_save_size()
     * @see pntr_app_event::save_size
     */
    PNTR_APP_EVENTTYPE_SAVE,

    /**
     * The application requests to load the active state from the from the `pntr_app_event::save` variable.
     *
     * The `pntr_app_event::save` `void*` variable will point to the memory bucket where the save data is to be loaded from,
     * and `pntr_app_event::save_size` holds the number of bytes that were saved. States written before the
     * length was recorded report the whole buffer instead.
     *
     * @see pntr_app_event::save
     * @see pntr_app_event::save_size
     */
    PNTR_APP_EVENTTYPE_LOAD,

    /**
     * Evoked when the application is requested to reset, like pressing the reset button on a console.
     *
     * TODO: Add reset support to CLI, raylib, SDL, web.
     */
    PNTR_APP_EVENTTYPE_RESET,

    /**
     * Evoked when all active cheats are to be cleared.
     *
     * The frontend will follow up with a `PNTR_APP_EVENTTYPE_CHEAT` event for each cheat that should be re-applied.
     *
     * @see PNTR_APP_EVENTTYPE_CHEAT
     * TODO: Add cheat support to CLI, raylib, SDL, web.
     */
    PNTR_APP_EVENTTYPE_CHEAT_RESET,

    /**
     * Evoked when the user has changed one or more of the application's options.
     *
     * Read the new values with pntr_app_option(). Only platforms with a settings UI of their
     * own, such as libretro, push this.
     *
     * @see pntr_app::options
     * @see pntr_app_option()
     */
    PNTR_APP_EVENTTYPE_OPTIONS_CHANGED,

    /**
     * The last event type in the list.
     */
    PNTR_APP_EVENTTYPE_LAST
} pntr_app_event_type;

typedef enum pntr_app_sound_type {
    PNTR_APP_SOUND_TYPE_UNKNOWN = 0,
    PNTR_APP_SOUND_TYPE_WAV,
    PNTR_APP_SOUND_TYPE_OGG
} pntr_app_sound_type;

/**
 * Priority level for logging.
 *
 * @see pntr_app_log()
 */
typedef enum pntr_app_log_type {
    PNTR_APP_LOG_DEBUG = 0,
    PNTR_APP_LOG_INFO,
    PNTR_APP_LOG_WARNING,
    PNTR_APP_LOG_ERROR
} pntr_app_log_type;

typedef struct pntr_app pntr_app;

/**
 * An option the application exposes to the user, such as a libretro core option.
 *
 * @see pntr_app::options
 * @see pntr_app_option()
 */
typedef struct pntr_app_option_definition {
    const char* key; /** Unique identifier for the option. Example: "myapp_difficulty" */
    const char* description; /** Human readable label. Example: "Difficulty" */
    const char* values; /** Possible values, separated by a |. The first is the default. Example: "normal|hard|easy" */
} pntr_app_option_definition;

typedef struct pntr_app_event {
    pntr_app* app; /** The application associated with the event. */
    pntr_app_event_type type; /** The type of the event that has been pushed. */
    pntr_app_key key; /** With `PNTR_APP_EVENTTYPE_KEY_DOWN` or `PNTR_APP_EVENTTYPE_KEY_UP`, will determine the key that was affected. */

    // Mouse
    pntr_app_mouse_button mouseButton; /** `PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN` or `PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP` */
    float mouseX;
    float mouseY;
    float mouseDeltaX;
    float mouseDeltaY;
    int mouseWheel; /** When type is PNTR_APP_EVENTTYPE_MOUSE_WHEEL, mouseWheel will be 1 when the mouse wheel is scrolling up, -1 when scrolling down, and 0 when only scrolling horizontally. */
    int mouseWheelX; /** When type is PNTR_APP_EVENTTYPE_MOUSE_WHEEL, mouseWheelX will be 1 when the mouse wheel is scrolling right, -1 when scrolling left, and 0 when only scrolling vertically. */

    // Gamepad
    pntr_app_gamepad_button gamepadButton;
    int gamepad;

    /**
     * Invoked when a file is drag and dropped on the application, this contains the path to the file.
     *
     * @see PNTR_APP_EVENTTYPE_FILE_DROPPED
     */
    const char* fileDropped;

    /**
     * Cheat code that has been entered.
     *
     * @see PNTR_APP_EVENTTYPE_CHEAT
     */
    const char* cheat;

    /**
     * The index of the cheat, as identified by the frontend.
     *
     * @see PNTR_APP_EVENTTYPE_CHEAT
     */
    int cheatIndex;

    /**
     * Whether the cheat is being enabled, or disabled.
     *
     * @see PNTR_APP_EVENTTYPE_CHEAT
     */
    bool cheatEnabled;

    /**
     * The unserialized save data.
     *
     * @see PNTR_APP_EVENTTYPE_SAVE
     * @see PNTR_APP_EVENTTYPE_LOAD
     */
    void* save;

    /**
     * The size of the save data.
     *
     * On save, the capacity of the buffer, which the application may lower to the number of bytes it
     * wrote. On load, the number of bytes available.
     *
     * @see PNTR_APP_EVENTTYPE_SAVE
     * @see PNTR_APP_EVENTTYPE_LOAD
     */
    size_t save_size;
} pntr_app_event;

/**
 * Application definition.
 */
struct pntr_app {
    int width;                      // The pixel width of the application.
    int height;                     // The pixel height of the application.
    const char* title;              // The name of the application, which will usually become the window title.
    bool (*init)(pntr_app* app);
    bool (*update)(pntr_app* app, pntr_image* screen);
    void (*close)(pntr_app* app);
    void (*event)(pntr_app* app, pntr_app_event* event);
    int fps;                        // The desired framerate. Use 0 for a variable framerate.
    int actualFPS;                  // The actual calculated FPS. @see pntr_app_fps()
    int fpsFrameCount;              // Frame counter for smooth FPS calculation.
    float fpsTimer;                 // Elapsed time accumulator for FPS calculation.
    void* userData;                 // A pointer to a custom state in memory that is passed across all pntr_app callbacks.
    pntr_image* screen;             // The screen buffer to render to.
    void* platform;                 // Custom data that is specific to the platform.
    float deltaTime;                /** The amount of seconds between the previous frame and the current one. @see pntr_app_delta_time() */
    unsigned int deltaTimeCounter;  // TODO: Move deltaTimeCounter to pntr_app_web platform data.

    // Input state

    // Input edges (the *Pressed and *Released state) are recorded as the events arrive, and
    // cleared in pntr_app_pre_events(). A press and release that both land between two update()
    // calls is then reported as both pressed and released for that update, while down is false.

    // Keyboard
    bool keysChanged;
    bool keysDown[PNTR_APP_KEY_LAST];
    bool keysPressed[PNTR_APP_KEY_LAST];
    bool keysReleased[PNTR_APP_KEY_LAST];

    // Gamepad
    int gamepadButtonState[PNTR_APP_MAX_GAMEPADS];
    int gamepadButtonPressed[PNTR_APP_MAX_GAMEPADS];
    int gamepadButtonReleased[PNTR_APP_MAX_GAMEPADS];

    // Mouse
    float mouseX;
    float mouseY;
    float mouseDeltaX;
    float mouseDeltaY;
    int mouseWheel;
    int mouseWheelX;
    bool mouseWheelChanged;
    bool mouseChanged;
    bool mouseButtonsDown[PNTR_APP_MOUSE_BUTTON_LAST];
    bool mouseButtonsPressed[PNTR_APP_MOUSE_BUTTON_LAST];
    bool mouseButtonsReleased[PNTR_APP_MOUSE_BUTTON_LAST];
    bool mouseButtonsChanged;

    // Command Line Arguments
    const char* argFile; /** The first argument passed to the command line argument. @see pntr_app_load_arg_file() */
    void* argFileData; /** The file data from argFile. @see pntr_app_load_arg_file() */
    unsigned int argFileDataSize; /** The file size of the argFile. @see pntr_app_load_arg_file() */
    bool argFileDataDoNotUnload; /** When true, will indicate that argFile should NOT be unloaded on exit. @see pntr_app_load_arg_file() */

    /**
     * Random Number Generator
     *
     * @see pntr_app_random()
     * @see pntr_app_random_float()
     * @see pntr_app_random_seed()
     */
    prand_t prand;

    /**
     * The seed the random number generator was given, as seeding it changes prand_t::seed.
     *
     * @see pntr_app_random_seed()
     * @see pntr_app_random_set_seed()
     */
    uint64_t randomSeed;

    /**
     * The managed clipboard data.
     *
     * @see pntr_app_set_clipboard()
     * @see pntr_app_clipboard()
     */
    char* clipboard;

    /**
     * The audio system user data, if needed.
     */
    void* audioData;

    /**
     * A list of valid extensions that can be loaded with the application, seperated by a |.
     *
     * Example: txt|md
     *
     * Can be NULL.
     */
    const char* extensions;

    /**
     * The options the application exposes to the user, which must outlive the application.
     *
     * Set these from Main(), as libretro registers them with the frontend before the
     * application is initialized.
     *
     * @see pntr_app_option()
     * @see PNTR_APP_EVENTTYPE_OPTIONS_CHANGED
     */
    const pntr_app_option_definition* options;

    /**
     * The number of entries in options.
     */
    int optionsCount;

    /**
     * Cached default values of the options, parsed from their values.
     *
     * @internal
     */
    char* optionDefaults;

    /**
     * The size of the save state buffer, in bytes. 0 uses PNTR_APP_SAVE_SIZE.
     *
     * @see pntr_app_set_save_size()
     * @see pntr_app_save_size()
     */
    size_t saveSize;

    /**
     * The recording in progress, or NULL when there isn't one.
     *
     * @see pntr_app_start_recording()
     * @see pntr_app_stop_recording()
     */
    void* recording;
};

typedef void pntr_sound;

/**
 * Load a sound from the given path. Supports .wav or .ogg files.
 *
 * @param app The application to load the sound for, which must be initialized.
 * @param fileName The filename of the sound file to load.
 *
 * @return The loaded sound, or NULL on failure.
 */
PNTR_APP_API pntr_sound* pntr_load_sound(pntr_app* app, const char* fileName);

/**
 * Load a sound from memory. Supports .wav or .ogg files.
 *
 * Will take ownership of the data and clear it when the sound is unloaded.
 *
 * @param app The application to load the sound for, which must be initialized.
 * @param type The type of sound that we'll be loading (PNTR_APP_SOUND_TYPE_WAV, PNTR_APP_SOUND_TYPE_OGG, etc).
 * @param data The file data.
 * @param dataSize The size of the data in memory.
 *
 * @return The loaded sound, or NULL on failure.
 * @see PNTR_APP_SOUND_TYPE_WAV
 * @see PNTR_APP_SOUND_TYPE_OGG
 */
PNTR_APP_API pntr_sound* pntr_load_sound_from_memory(pntr_app* app, pntr_app_sound_type type, unsigned char* data, unsigned int dataSize);

/**
 * Unload the given sound.
 *
 * @param sound The sound to unload.
 */
PNTR_APP_API void pntr_unload_sound(pntr_sound* sound);

/**
 * Play the given sound.
 *
 * @see pntr_set_volume()
 *
 * @param sound The sound to play.
 * @param loop Whether or not to loop back to the beginning when the sound finishes.
 */
PNTR_APP_API void pntr_play_sound(pntr_sound* sound, bool loop);

/**
 * Stop playing the given sound.
 *
 * @param sound The sound to stop playing.
 */
PNTR_APP_API void pntr_stop_sound(pntr_sound* sound);

/**
 * Sets the volume, or loudness, of the given sound.
 *
 * @param sound The sound to change the volume for.
 * @param volume The sound from 0.0f to 1.0f.
 */
PNTR_APP_API void pntr_set_volume(pntr_sound* sound, float volume);

/**
 * Get whether or not the given sound is actively playing.
 *
 * @param sound The sound to check if playing.
 * @return True if the sound is actively playing, false otherwise.
 */
PNTR_APP_API bool pntr_sound_playing(pntr_sound* sound);

/**
 * Get the sound type of the given file from its file path.
 */
PNTR_APP_API pntr_app_sound_type pntr_app_get_file_sound_type(const char* fileName);

/**
 * Get the user data associated with the application.
 *
 * @param app The application.
 *
 * @return A pointer to the user data associated with the application.
 */
PNTR_APP_API void* pntr_app_userdata(pntr_app* app);

/**
 * Sets the user data for the application.
 */
PNTR_APP_API void pntr_app_set_userdata(pntr_app* app, void* userData);

/**
 * Get the screen width of the application.
 */
PNTR_APP_API int pntr_app_width(pntr_app* app);

/**
 * Get the screen height of the application.
 */
PNTR_APP_API int pntr_app_height(pntr_app* app);

/**
 * Retrieves the change in time in seconds since the last update run.
 */
PNTR_APP_API float pntr_app_delta_time(pntr_app* app);

/**
 * Get the current actual FPS.
 */
PNTR_APP_API int pntr_app_fps(pntr_app* app);

/**
 * Get a random value between min and max.
 *
 * @param min The minimum value.
 * @param max The maximum value.
 *
 * @return A random integer between the min and max.
 */
PNTR_APP_API int pntr_app_random(pntr_app* app, int min, int max);

/**
 * Get a random float value between min and max.
 *
 * @param min The minimum value.
 * @param max The maximum value.
 *
 * @return A random floatvalue between the min and max.
 */
PNTR_APP_API float pntr_app_random_float(pntr_app* app, float min, float max);

/**
 * Sets the random number generator seed.
 *
 * @note This is automatically called when the application is loading.
 *
 * @param seed The seed to use for the random number generator. If set to 0, will let the platform decide which seed to use.
 */
PNTR_APP_API void pntr_app_random_set_seed(pntr_app* app, uint64_t seed);

/**
 * Get the seed that the random number generator was last given, which repeats its numbers when given again.
 */
PNTR_APP_API uint64_t pntr_app_random_seed(pntr_app* app);

/**
 * Log a message.
 *
 * @param type The type of message to be logged.
 * @param message The message.
 *
 * @see pntr_app_log_type
 */
PNTR_APP_API void pntr_app_log(pntr_app_log_type type, const char* message);
PNTR_APP_API bool pntr_app_key_pressed(pntr_app* app, pntr_app_key key);
PNTR_APP_API bool pntr_app_key_down(pntr_app* app, pntr_app_key key);
PNTR_APP_API bool pntr_app_key_released(pntr_app* app, pntr_app_key key);
PNTR_APP_API bool pntr_app_key_up(pntr_app* app, pntr_app_key key);
PNTR_APP_API bool pntr_app_gamepad_button_pressed(pntr_app* app, int gamepad, pntr_app_gamepad_button key);
PNTR_APP_API bool pntr_app_gamepad_button_down(pntr_app* app, int gamepad, pntr_app_gamepad_button key);
PNTR_APP_API bool pntr_app_gamepad_button_released(pntr_app* app, int gamepad, pntr_app_gamepad_button key);
PNTR_APP_API float pntr_app_mouse_x(pntr_app* app);
PNTR_APP_API float pntr_app_mouse_y(pntr_app* app);
PNTR_APP_API float pntr_app_mouse_delta_x(pntr_app* app);
PNTR_APP_API float pntr_app_mouse_delta_y(pntr_app* app);
PNTR_APP_API int pntr_app_mouse_wheel(pntr_app* app);
PNTR_APP_API int pntr_app_mouse_wheel_x(pntr_app* app);
PNTR_APP_API bool pntr_app_mouse_button_pressed(pntr_app* app, pntr_app_mouse_button button);
PNTR_APP_API bool pntr_app_mouse_button_down(pntr_app* app, pntr_app_mouse_button button);
PNTR_APP_API bool pntr_app_mouse_button_released(pntr_app* app, pntr_app_mouse_button button);
PNTR_APP_API bool pntr_app_mouse_button_up(pntr_app* app, pntr_app_mouse_button button);
PNTR_APP_API bool pntr_app_show_mouse(pntr_app* app, bool toggle);

PNTR_APP_API void pntr_app_set_title(pntr_app* app, const char* title);
PNTR_APP_API const char* pntr_app_title(pntr_app* app);
PNTR_APP_API bool pntr_app_set_size(pntr_app* app, int width, int height);

/**
 * Start recording the screen to an animated GIF.
 *
 * Every update() from here on is a candidate frame, until pntr_app_stop_recording() writes the
 * file. Frames are taken at PNTR_APP_GIF_FPS, 30 by default, however fast the application runs,
 * and play back at the speed they were recorded. The file is encoded in memory, and only
 * written when the recording stops.
 *
 * A recording has one size, which is the screen's at its first frame. Changing the size after
 * that, like with pntr_app_set_size(), stops it, and so does closing the application. Either
 * way, what was recorded so far is saved.
 *
 * @code
 * if (pntr_app_key_pressed(app, PNTR_APP_KEY_F12)) {
 *     if (pntr_app_recording(app)) {
 *         pntr_app_stop_recording(app);
 *     }
 *     else {
 *         pntr_app_start_recording(app, "recording.gif");
 *     }
 * }
 * @endcode
 *
 * @param app The application to record.
 * @param fileName Where to save the recording, which has to end in .gif.
 *
 * @return True when the recording started. False when one is already running, the file name
 * isn't a .gif, there's no memory for it, or recording was left out with PNTR_APP_NO_GIF.
 *
 * @see pntr_app_stop_recording()
 * @see pntr_app_recording()
 * @see PNTR_APP_FEATURE_RECORDING
 */
PNTR_APP_API bool pntr_app_start_recording(pntr_app* app, const char* fileName);

/**
 * Stop the recording, and save it to the file given to pntr_app_start_recording().
 *
 * @param app The application being recorded.
 *
 * @return True when the file was saved. False when there was no recording, or it couldn't be
 * encoded or written.
 *
 * @see pntr_app_start_recording()
 */
PNTR_APP_API bool pntr_app_stop_recording(pntr_app* app);

/**
 * Whether the screen is being recorded.
 *
 * @param app The application to check.
 *
 * @return True between pntr_app_start_recording() and pntr_app_stop_recording().
 */
PNTR_APP_API bool pntr_app_recording(pntr_app* app);

/**
 * Sets the application's window icon.
 *
 * @param app The application to act on.
 * @param icon The icon for the image.
 */
PNTR_APP_API void pntr_app_set_icon(pntr_app* app, pntr_image* icon);

/**
 * When the application is passed a file to load through as a command line argument, this function will retrieve the associated file data.
 *
 * @note This function can only be called during or after `init()`.
 *
 * @param app The application to act on.
 * @param size A pointer to an unsigned int that will represent the size in bytes of the memory buffer.
 *
 * @return A memory buffer for the file data that was passed in. The returned memory buffer must be manually cleared with pntr_unload_file() after use.
 */
PNTR_APP_API void* pntr_app_load_arg_file(pntr_app* app, unsigned int* size);

/**
 * Set the clipboard text.
 *
 * @param app The application to act on.
 * @param text The text to set to the clipboard.
 * @param len The length of the text. Provide 0 if you're using a null-terminated string.
 */
PNTR_APP_API void pntr_app_set_clipboard(pntr_app* app, const char* text, int len);

/**
 * Get the clipboard text.
 * @param app The application to act on.
 *
 * @return The clipboard text.
 */
PNTR_APP_API const char* pntr_app_clipboard(pntr_app* app);

/**
 * Get the current value of one of the application's options.
 *
 * On libretro, this is the value chosen in the frontend's core options. Elsewhere, it's the
 * default, the first of the option's values.
 *
 * @param app The application to act on.
 * @param key The key of the option, as declared in pntr_app::options.
 *
 * @return The value of the option, or NULL if there is no option with that key. Don't free it, and
 *         copy it if it's needed after the next PNTR_APP_EVENTTYPE_OPTIONS_CHANGED.
 *
 * @see pntr_app::options
 * @see PNTR_APP_EVENTTYPE_OPTIONS_CHANGED
 */
PNTR_APP_API const char* pntr_app_option(pntr_app* app, const char* key);

/**
 * Get the current value of one of the application's options as an integer.
 *
 * Parses an optional sign followed by digits, stopping at the first other character, like atoi().
 *
 * @param app The application to act on.
 * @param key The key of the option, as declared in pntr_app::options.
 *
 * @return The value of the option as an integer, or 0 if there is no option with that key.
 *
 * @see pntr_app_option()
 */
PNTR_APP_API int pntr_app_option_int(pntr_app* app, const char* key);

/**
 * Get the current value of one of the application's options as a float.
 *
 * Parses an optional sign, digits and a decimal point, stopping at the first other character.
 *
 * @param app The application to act on.
 * @param key The key of the option, as declared in pntr_app::options.
 *
 * @return The value of the option as a float, or 0.0f if there is no option with that key.
 *
 * @see pntr_app_option()
 */
PNTR_APP_API float pntr_app_option_float(pntr_app* app, const char* key);

/**
 * Get the current value of one of the application's options as a boolean.
 *
 * @param app The application to act on.
 * @param key The key of the option, as declared in pntr_app::options.
 *
 * @return True if the value is "true", "enabled", "on", "yes" or "1", ignoring case. False
 *         otherwise, or if there is no option with that key.
 *
 * @see pntr_app_option()
 */
PNTR_APP_API bool pntr_app_option_bool(pntr_app* app, const char* key);

/**
 * Set the size of the buffer handed to PNTR_APP_EVENTTYPE_SAVE.
 *
 * Only used on platforms with PNTR_APP_FEATURE_SAVE_LOAD. Defaults to PNTR_APP_SAVE_SIZE (4096).
 *
 * libretro frontends ask for the state size once content is loaded and expect it to stay the
 * same while it runs, so set it from the init callback and leave it alone afterwards. libretro
 * states start with a PNTR_APP_SAVE_HEADER_SIZE (8) byte header recording the length; older
 * states without it are still loaded, as the whole buffer.
 *
 * @param app The application to act on.
 * @param size The size of the save buffer in bytes. Use 0 to go back to PNTR_APP_SAVE_SIZE.
 *
 * @see pntr_app_save_size()
 */
PNTR_APP_API void pntr_app_set_save_size(pntr_app* app, size_t size);

/**
 * Get the size of the buffer handed to PNTR_APP_EVENTTYPE_SAVE.
 *
 * @param app The application to act on. May be NULL, which reports PNTR_APP_SAVE_SIZE.
 *
 * @return The size of the save buffer in bytes.
 *
 * @see pntr_app_set_save_size()
 */
PNTR_APP_API size_t pntr_app_save_size(pntr_app* app);

/**
 * A feature that a platform may or may not support.
 *
 * @see pntr_app_has_feature()
 */
typedef enum pntr_app_feature {
    PNTR_APP_FEATURE_KEYBOARD = 0, /** Keyboard input, reported through PNTR_APP_EVENTTYPE_KEY_DOWN and friends. */
    PNTR_APP_FEATURE_MOUSE, /** Mouse or pointer input, including position, buttons and the wheel. */
    PNTR_APP_FEATURE_GAMEPAD, /** Gamepad button input. */
    PNTR_APP_FEATURE_SOUND, /** Loading and playing sounds. */
    PNTR_APP_FEATURE_VOLUME, /** Changing the volume of a playing sound. */
    PNTR_APP_FEATURE_CLIPBOARD, /** Getting and setting the clipboard text. */
    PNTR_APP_FEATURE_TITLE, /** Setting the window title. */
    PNTR_APP_FEATURE_ICON, /** Setting the window icon. */
    PNTR_APP_FEATURE_CURSOR, /** Showing and hiding the mouse cursor. */
    PNTR_APP_FEATURE_FILE_DROPPED, /** Drag and dropping a file onto the application. */
    PNTR_APP_FEATURE_SAVE_LOAD, /** Saving and loading state, through PNTR_APP_EVENTTYPE_SAVE and PNTR_APP_EVENTTYPE_LOAD. */
    PNTR_APP_FEATURE_CHEAT, /** Cheat codes, through PNTR_APP_EVENTTYPE_CHEAT. */
    PNTR_APP_FEATURE_RECORDING, /** Recording the screen to an animated GIF, with pntr_app_start_recording(). */
    PNTR_APP_FEATURE_LAST
} pntr_app_feature;

/**
 * Find out whether the platform being built for supports the given feature.
 *
 * Unsupported features aren't errors: pntr_play_sound() on a platform with no sound does
 * nothing, and pntr_app_clipboard() returns NULL. This tells the two apart, so an application
 * can hide a feature rather than appear broken. The answer is fixed at compile time for the
 * platform, so it's safe to call before pntr_app_init().
 *
 * @param app The application to act on. May be NULL, as the answer doesn't depend on it.
 * @param feature The feature to check for.
 *
 * @return True when the platform implements the feature, false otherwise.
 */
PNTR_APP_API bool pntr_app_has_feature(pntr_app* app, pntr_app_feature feature);

/**
 * Find the key with the given name, ignoring case.
 *
 * A single character is its own key, like "a", "5" or "/". Other keys have names like "space",
 * "enter", "esc", "left", "pageup", "f1" to "f25", "shift", "ctrl", "alt", "super", and "rshift",
 * "rctrl", "ralt" and "rsuper" for the ones on the right.
 *
 * @param name The name of the key.
 *
 * @return The key, or PNTR_APP_KEY_INVALID if there's no key with that name.
 */
PNTR_APP_API pntr_app_key pntr_app_key_from_name(const char* name);

/**
 * Get the name of a key, in lowercase, which pntr_app_key_from_name() finds it with.
 *
 * @param key The key.
 *
 * @return The name, or an empty string if the key doesn't have one.
 */
PNTR_APP_API const char* pntr_app_key_name(pntr_app_key key);

/**
 * Find the gamepad button with the given name, ignoring case.
 *
 * @param name One of up, right, down, left, a, b, x, y, lb, lt, rb, rt, select, menu, start, l3 or r3.
 *
 * @return The button, or PNTR_APP_GAMEPAD_BUTTON_UNKNOWN if there's no button with that name.
 */
PNTR_APP_API pntr_app_gamepad_button pntr_app_gamepad_button_from_name(const char* name);

/**
 * Get the name of a gamepad button, in lowercase, which pntr_app_gamepad_button_from_name() finds it with.
 *
 * @param button The button.
 *
 * @return The name, or an empty string if there's no such button.
 */
PNTR_APP_API const char* pntr_app_gamepad_button_name(pntr_app_gamepad_button button);

/**
 * Find the mouse button with the given name, ignoring case.
 *
 * @param name One of left, right, middle, x1 or x2.
 *
 * @return The button, or PNTR_APP_MOUSE_BUTTON_UNKNOWN if there's no button with that name.
 */
PNTR_APP_API pntr_app_mouse_button pntr_app_mouse_button_from_name(const char* name);

/**
 * Get the name of a mouse button, in lowercase, which pntr_app_mouse_button_from_name() finds it with.
 *
 * @param button The button.
 *
 * @return The name, or an empty string if there's no such button.
 */
PNTR_APP_API const char* pntr_app_mouse_button_name(pntr_app_mouse_button button);

/**
 * Work out where a screen should be drawn inside a surface, keeping its aspect ratio.
 *
 * The screen is scaled up as far as it will go and centered, which leaves equal bars on either
 * the top and bottom, or the left and right. Platforms use this to place the backbuffer in a
 * resizable window, and then pntr_app_unproject_mouse() to turn a position in that window back
 * into a position on the screen.
 *
 * @param screenWidth The width of the screen being displayed.
 * @param screenHeight The height of the screen being displayed.
 * @param surfaceWidth The width of the surface to display it in, like the window.
 * @param surfaceHeight The height of the surface to display it in.
 * @param outX Set to the left edge of the destination, in surface coordinates. Optional.
 * @param outY Set to the top edge of the destination. Optional.
 * @param outWidth Set to the width of the destination. Optional.
 * @param outHeight Set to the height of the destination. Optional.
 *
 * @return True when a destination was calculated, false when any of the sizes were invalid.
 */
PNTR_APP_API bool pntr_app_letterbox(int screenWidth, int screenHeight, int surfaceWidth, int surfaceHeight, float* outX, float* outY, float* outWidth, float* outHeight);

/**
 * Convert a position on the surface into a position on the screen.
 *
 * Takes the destination rectangle that pntr_app_letterbox() calculated. A position outside of
 * that rectangle is clamped to the edge of the screen, so that a click on a letterbox bar lands
 * on the nearest pixel rather than off the screen.
 *
 * @param screenWidth The width of the screen being displayed.
 * @param screenHeight The height of the screen being displayed.
 * @param destX The left edge of the destination, from pntr_app_letterbox().
 * @param destY The top edge of the destination.
 * @param destWidth The width of the destination.
 * @param destHeight The height of the destination.
 * @param x In: the position on the surface. Out: the position on the screen.
 * @param y In: the position on the surface. Out: the position on the screen.
 *
 * @return True when the position was converted, false when the destination or output was invalid.
 */
PNTR_APP_API bool pntr_app_unproject_mouse(int screenWidth, int screenHeight, float destX, float destY, float destWidth, float destHeight, float* x, float* y);

/**
 * Platform callback to initialize the platform.
 *
 * @param app The application to initialize.
 * @param argc The number of command line arguments passed in.
 * @param argv The arguments passed in through the command line.
 *
 * @return True if initialization was successful, false otherwise.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_init(pntr_app* app, int argc, char* argv[]);

/**
 * Initialize the platform.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_platform_init(pntr_app* app);

/**
 * Platform callback to invoke all events for the platform.
 *
 * @return True if the application should continue to run, false if the platform is requested to close.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_platform_events(pntr_app* app);

/**
 * @internal
 */
PNTR_APP_API void pntr_app_pre_events(pntr_app* app);

/**
 * @internal
 */
PNTR_APP_API void pntr_app_process_event(pntr_app* app, pntr_app_event* event);

/**
 * Platform callback to render to the screen.
 *
 * @return True if rendering was successful, false otherwise.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_platform_render(pntr_app* app);

/**
 * Close the application.
 *
 * @internal
 */
PNTR_APP_API void pntr_app_close(pntr_app* app);

/**
 * Platform callback to close the application.
 *
 * @internal
 */
PNTR_APP_API void pntr_app_platform_close(pntr_app* app);

/**
 * Asks the platform to update the delta time, and indicates if it's time to run an update.
 *
 * @return True of false depending on if it's time to run an update frame.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_platform_update_delta_time(pntr_app* app);

/**
 * @internal
 */
PNTR_APP_API bool pntr_app_platform_set_size(pntr_app* app, int width, int height);

#ifdef PNTR_ENABLE_VARGS
PNTR_APP_API void pntr_app_log_ex(pntr_app_log_type type, const char* message, ...);
#endif

/**
 * Updates the internal FPS counter.
 *
 * @see pntr_app_fps()
 * @internal
 */
PNTR_APP_API void pntr_app_update_fps(pntr_app* app);

/**
 * Offers the screen to the recording, if there is one. Platforms call this after each update().
 *
 * @see pntr_app_start_recording()
 * @internal
 */
PNTR_APP_API void pntr_app_record_frame(pntr_app* app);

/**
 * Manually save/load the data.
 *
 * @return True when the file was written or read, false otherwise.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_manual_save_load_data(pntr_app* app, pntr_app_event* event, const char* fileName);

/**
 * The size of the header written by pntr_app_save_header_write(): the "PNTR" magic, then the
 * payload length as a little-endian uint32.
 */
#define PNTR_APP_SAVE_HEADER_SIZE 8

/**
 * Write a save state header recording the length of the payload that follows it.
 *
 * @param data Where to write the header. Must have room for PNTR_APP_SAVE_HEADER_SIZE bytes.
 * @param length The number of payload bytes that follow the header.
 *
 * @internal
 */
PNTR_APP_API void pntr_app_save_header_write(void* data, uint32_t length);

/**
 * Read a save state header written by pntr_app_save_header_write().
 *
 * @param data The save state, starting with the header.
 * @param size The size of the save state, including the header.
 * @param length Set to the payload length when a valid header was found.
 *
 * @return True when the magic is there and the length fits in the state, false otherwise.
 *
 * @internal
 */
PNTR_APP_API bool pntr_app_save_header_read(const void* data, size_t size, size_t* length);

#define PNTR_APP_HEADER_ONLY
#include "pntr_app_cli.h"
#include "pntr_app_esp32.h"
#include "pntr_app_tcl.h"
#include "pntr_app_libretro.h"
#include "pntr_app_raylib.h"
#include "pntr_app_rgfw.h"
#include "pntr_app_sdl.h"
#include "pntr_app_web.h"
#undef PNTR_APP_HEADER_ONLY

#ifdef __cplusplus
}
#endif

#endif  // PNTR_APP_H__

#ifdef PNTR_APP_IMPLEMENTATION
#ifndef PNTR_APP_IMPLEMENTATION_ONCE
#define PNTR_APP_IMPLEMENTATION_ONCE

#ifndef PNTR_APP_SAVE_SIZE
    #define PNTR_APP_SAVE_SIZE 4096
#endif

#ifndef PNTR_APP_SAVE_FILENAME
    #define PNTR_APP_SAVE_FILENAME "pntr_app.save"
#endif

#ifndef PNTR_APP_GIF_FPS
/**
 * How many frames a second a recording takes of the screen, however fast the application runs.
 *
 * GIF frames last a whole number of hundredths of a second, and browsers slow down the ones
 * under two, so 50 is as fast as it gets.
 *
 * @see pntr_app_start_recording()
 */
#define PNTR_APP_GIF_FPS 30
#endif

#ifndef PNTR_APP_SARGS_MAX_ARGS
/**
 * How many command line arguments to make room for. Use 0 for the sokol_args default.
 */
#define PNTR_APP_SARGS_MAX_ARGS 0
#endif

#ifndef PNTR_APP_SARGS_BUF_SIZE
/**
 * The size of the command line argument buffer. Use 0 for the sokol_args default of 16KB.
 *
 * Worth lowering on memory constrained platforms.
 */
#define PNTR_APP_SARGS_BUF_SIZE 0
#endif

// Sokol Args
#define SOKOL_ASSERT(c) (void)(c)
#ifndef PNTR_APP_NO_SOKOL_ARGS_IMPL
#define SOKOL_ARGS_IMPL
#endif  // PNTR_APP_NO_SOKOL_ARGS_IMPL
#ifndef PNTR_APP_SOKOL_ARGS_H
#define PNTR_APP_SOKOL_ARGS_H "external/sokol_args.h"
#endif  // PNTR_APP_SOKOL_ARGS_H
#include PNTR_APP_SOKOL_ARGS_H

#ifndef PNTR_APP_MAIN
/**
 * The name of the entry point in your application.
 *
 * Will default to "Main".
 *
 * @code
 * #define PNTR_APP_MAIN MyOwnMain
 * #define PNTR_APP_IMPLEMENTATION
 * #include "pntr_app.h"
 *
 * pntr_app MyOwnMain(int argc, char* argv[]) {
 *   // Stuff
 * }
 * @endcode
 **/
#define PNTR_APP_MAIN Main
#endif  // PNTR_APP_MAIN

#ifdef __cplusplus
extern "C" {
#endif

pntr_app PNTR_APP_MAIN(int argc, char* argv[]);

/**
 * Keeps the mouse position inside the screen. The last valid pixel is width - 1, so clamping to the
 * width itself would let pntr_image_get_color() read off the edge of the screen.
 */
static void _pntr_app_clamp_mouse(pntr_app* app) {
    if (app->mouseX < 0) {
        app->mouseX = 0;
    }
    else if (app->mouseX > (float)(app->width - 1)) {
        app->mouseX = (float)(app->width - 1);
    }
    if (app->mouseY < 0) {
        app->mouseY = 0;
    }
    else if (app->mouseY > (float)(app->height - 1)) {
        app->mouseY = (float)(app->height - 1);
    }
}

#include "pntr_app_cli.h"
#include "pntr_app_esp32.h"
#include "pntr_app_tcl.h"
#include "pntr_app_libretro.h"
#include "pntr_app_raylib.h"
#include "pntr_app_rgfw.h"
#include "pntr_app_sdl.h"
#include "pntr_app_web.h"

#ifdef __cplusplus
}
#endif

#define PNTR_IMPLEMENTATION
#include PNTR_APP_PNTR_H

// The TCL platform's pntr_tcl.h, now that pntr's implementation is available to it.
#if defined(PNTR_APP_TCL) && !defined(PNTR_APP_NO_TCL_IMPLEMENTATION)
    #define PNTR_TCL_IMPLEMENTATION
    #include PNTR_APP_PNTR_TCL_H
#endif

#ifndef PNTR_APP_LOG
    #include <stdio.h> // printf(), sprintf()
#endif

// prand: Pseudo Random Number Generator
#define PRAND_IMPLEMENTATION
#include "external/prand.h"

#define PICO_B64_IMPLEMENTATION
#define PICO_B64_ISALNUM(c) (((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')))
#define PICO_B64_FLOOR(x) PNTR_FLOORF((float)x)
#define PICO_B64_CEIL(x) PNTR_CEILF((float)x)
#include "external/pico_b64.h"

// msf_gif: GIF encoder, for recording the screen.
#ifndef PNTR_APP_NO_GIF
    #if defined(__GNUC__) || defined(__clang__)
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wpragmas"
        #pragma GCC diagnostic ignored "-Wunknown-warning-option"
        #pragma GCC diagnostic ignored "-Wconversion"
        #pragma GCC diagnostic ignored "-Wsign-conversion"
        #pragma GCC diagnostic ignored "-Wmissing-field-initializers"
        #pragma GCC diagnostic ignored "-Wold-style-declaration"
        #pragma GCC diagnostic ignored "-Wunused-parameter"
    #elif defined(_MSC_VER)
        #pragma warning(push, 0)
    #endif

    // Its functions aren't static, so they're given names of their own. Otherwise they'd
    // collide with any other copy that gets linked in, like the one in raylib before 6.0.
    // An application that already included msf_gif.h itself gets to keep its own.
    #ifndef MSF_GIF_H
        #define msf_gif_begin pntr_app_msf_gif_begin
        #define msf_gif_frame pntr_app_msf_gif_frame
        #define msf_gif_end pntr_app_msf_gif_end
        #define msf_gif_free pntr_app_msf_gif_free
        #define msf_gif_begin_to_file pntr_app_msf_gif_begin_to_file
        #define msf_gif_frame_to_file pntr_app_msf_gif_frame_to_file
        #define msf_gif_end_to_file pntr_app_msf_gif_end_to_file
        #define msf_gif_alpha_threshold pntr_app_msf_gif_alpha_threshold
        #define msf_gif_bgra_flag pntr_app_msf_gif_bgra_flag
    #endif

    #define MSF_GIF_MALLOC(contextPointer, newSize) PNTR_MALLOC(newSize)
    #define MSF_GIF_REALLOC(contextPointer, oldMemory, oldSize, newSize) PNTR_REALLOC(oldMemory, newSize)
    #define MSF_GIF_FREE(contextPointer, oldMemory, oldSize) PNTR_FREE(oldMemory)
    #define MSF_GIF_IMPL
    #include "external/msf_gif.h"

    #if defined(__GNUC__) || defined(__clang__)
        #pragma GCC diagnostic pop
    #elif defined(_MSC_VER)
        #pragma warning(pop)
    #endif
#endif  // PNTR_APP_NO_GIF

/**
 * Retrieve a bit flag for the given button.
 */
#define PNTR_APP_GAMEPAD_BUTTON_FLAG(button) (1 << (button))

#ifdef __cplusplus
extern "C" {
#endif

PNTR_APP_API void pntr_app_update_fps(pntr_app* app) {
    app->fpsFrameCount++;
    app->fpsTimer += app->deltaTime;
    if (app->fpsTimer >= 1.0f) {
        app->actualFPS = app->fpsFrameCount;
        app->fpsFrameCount = 0;
        app->fpsTimer -= 1.0f;
    }
}

// Whether or not the application uses int main().
#ifndef PNTR_APP_NO_ENTRY

#ifdef __EMSCRIPTEN__
#ifndef PNTR_APP_EMSCRIPTEN_H
#define PNTR_APP_EMSCRIPTEN_H <emscripten/emscripten.h>
#endif  // PNTR_APP_EMSCRIPTEN_H
#include PNTR_APP_EMSCRIPTEN_H

/**
 * The update callback for web.
 */
void pntr_app_emscripten_update_loop(void* application) {
    if (application == NULL) {
        emscripten_cancel_main_loop();
        return;
    }

    pntr_app* app = (pntr_app*)application;

    // Poll Events. Only gamepads are polled here; the browser delivers keyboard and mouse
    // events asynchronously through the callbacks registered in pntr_app_platform_init().
    if (!pntr_app_platform_events(app)) {
        emscripten_cancel_main_loop();
        return;
    }

    // Run the update function.
    if (pntr_app_platform_update_delta_time(app)) {
        if (app->update != NULL) {
            pntr_app_update_fps(app);
            if (!app->update(app, app->screen)) {
                emscripten_cancel_main_loop();
                return;
            }
        }
        pntr_app_record_frame(app);

        // Clear the input edges for the next frame, now that update() has had a chance to see
        // them. The browser delivers its input events between frames, so clearing at the top of
        // the loop would wipe the presses and releases update() hasn't seen yet.
        //
        // This has to stay inside the delta time check: on the frames it skips, update() never
        // ran, so rolling over would discard an edge the application hasn't seen yet.
        pntr_app_pre_events(app);
    }

    // Render
    if (!pntr_app_platform_render(app)) {
        emscripten_cancel_main_loop();
    }
}
#endif

/**
 * The main entry point of the application.
 *
 * Will call the Main() function.
 *
 * @see PNTR_APP_MAIN
 */
int main(int argc, char* argv[]) {
    #ifdef __EMSCRIPTEN__
        // emscripten_set_main_loop_arg() below unwinds this stack frame in order to return
        // control to the browser, so the application can't live on the stack. The loop keeps
        // using this pointer for the lifetime of the page.
        static pntr_app app;
    #else
        pntr_app app;
    #endif

    app = PNTR_APP_MAIN(argc, argv);

    if (!pntr_app_init(&app, argc, argv)) {
        return 1;
    }

    #ifdef __EMSCRIPTEN__
        // Set up the main loop. This does not return, so pntr_app_close() below is only
        // reached on the other platforms.
        emscripten_set_main_loop_arg(pntr_app_emscripten_update_loop, &app, 0, 1);
    #else
        bool updated = true;
        do {
            // Events. Only roll the input state over once update() has seen it, otherwise the
            // passes that skip update() would hide edges like pntr_app_key_pressed().
            if (updated) {
                pntr_app_pre_events(&app);
            }
            if (!pntr_app_platform_events(&app)) {
                break;
            }

            // Wait for the next frame, rather than spinning the CPU, when it's not time to update.
            updated = pntr_app_platform_update_delta_time(&app);
            if (!updated) {
                #ifdef PNTR_APP_WAIT
                    PNTR_APP_WAIT(&app);
                #endif
                continue;
            }

            // Update callback
            if (app.update != NULL) {
                pntr_app_update_fps(&app);
                if (!app.update(&app, app.screen)) {
                    break;
                }
            }
            pntr_app_record_frame(&app);

            // Render
            if (!pntr_app_platform_render(&app)) {
                break;
            }
        } while(true);
    #endif

    // Tell the platform to close.
    pntr_app_close(&app);

    return 0;
}
#endif  // PNTR_APP_NO_ENTRY

static void* pntr_app_sokol_args_alloc(size_t size, void* user_data) {
    (void)user_data;
    return pntr_load_memory(size);
}

static void pntr_app_sokol_args_free(void* ptr, void* user_data) {
    (void)user_data;
    pntr_unload_memory(ptr);
}

static bool _pntr_app_recording_end(pntr_app* app, bool save);
static void _pntr_app_recording_resize(pntr_app* app);

PNTR_APP_API bool pntr_app_init(pntr_app* app, int argc, char* argv[]) {
    if (app == NULL) {
        return false;
    }

    // Parse the command line arguments.
    sargs_desc desc;
    desc.argc = argc,
    desc.argv = argv,
    desc.max_args = PNTR_APP_SARGS_MAX_ARGS;
    desc.buf_size = PNTR_APP_SARGS_BUF_SIZE;
    desc.allocator.alloc_fn = pntr_app_sokol_args_alloc;
    desc.allocator.free_fn = pntr_app_sokol_args_free;
    sargs_setup(&desc);

    // Search for the file provided.
    if (sargs_isvalid()) {
        for (int i = 0; i < sargs_num_args(); i++) {
            // The provided file is found as having an empty value.
            const char* value = sargs_value_at(i);
            if (value[0] == '\0') {
                const char* key = sargs_key_at(i);
                // Make sure it's not a flag.
                if (key != NULL && key[0] != '\0' && key[0] != '-') {
                    app->argFile = key;
                    break;
                }
            }
        }
    }

    // Initialize defaults.
    if (app->width <= 0) {
        app->width = 640;
    }

    if (app->height <= 0) {
        app->height = 360;
    }

    // Create the screen.
    app->screen = pntr_gen_image_color(app->width, app->height, PNTR_BLACK);
    if (app->screen == NULL) {
        sargs_shutdown();
        return false;
    }

    // Initialize the random number generator.
    pntr_app_random_set_seed(app, 0);

    // Initialize the platform.
    if (!pntr_app_platform_init(app)) {
        pntr_unload_image(app->screen);
        sargs_shutdown();
        return false;
    }

    // Initialize the audio system.
    #ifdef PNTR_APP_INIT_AUDIO
        PNTR_APP_INIT_AUDIO(app);
    #endif

    // Call the init callback.
    if (app->init != NULL) {
        // Check if initialization worked.
        if (!app->init(app)) {
            // Tear the platform and audio system back down, otherwise the window, renderer,
            // textures and gamepad handles it opened are all leaked.
            #ifdef PNTR_APP_CLOSE_AUDIO
                PNTR_APP_CLOSE_AUDIO(app);
            #endif
            _pntr_app_recording_end(app, false);
            pntr_unload_image(app->screen);
            app->screen = NULL;
            sargs_shutdown();

            // Some platforms free the app when closing, so it must be last.
            pntr_app_platform_close(app);
            return false;
        }
    }

    return true;
}

PNTR_APP_API void pntr_app_close(pntr_app* app) {
    if (app == NULL) {
        return;
    }

    // Tell the application to close.
    if (app->close != NULL) {
        app->close(app);
    }

    // Save the recording, if the application left one running.
    pntr_app_stop_recording(app);

    #ifdef PNTR_APP_CLOSE_AUDIO
    PNTR_APP_CLOSE_AUDIO(app);
    #endif

    // Unload any other associated memory
    pntr_unload_image(app->screen);
    app->screen = NULL;

    // Unload any loaded file data.
    if (!app->argFileDataDoNotUnload) {
        pntr_unload_memory(app->argFileData);
        app->argFileDataSize = 0;
        app->argFileData = NULL;
    }

    // Clear the clipboard data.
    if (app->clipboard != NULL) {
        pntr_unload_memory(app->clipboard);
        app->clipboard = NULL;
    }

    // Clear the cached option defaults.
    pntr_unload_memory(app->optionDefaults);
    app->optionDefaults = NULL;

    pntr_app_platform_close(app);

    // Stop using Sokol args.
    sargs_shutdown();
}

PNTR_APP_API pntr_app_sound_type pntr_app_get_file_sound_type(const char* fileName) {
    if (fileName == NULL) {
        return PNTR_APP_SOUND_TYPE_UNKNOWN;
    }

    if (strstr(fileName, ".wav") || strstr(fileName, ".WAV")) {
        return PNTR_APP_SOUND_TYPE_WAV;
    }

    if (strstr(fileName, ".ogg") || strstr(fileName, ".OGG")) {
        return PNTR_APP_SOUND_TYPE_OGG;
    }

    return PNTR_APP_SOUND_TYPE_UNKNOWN;
}

PNTR_APP_API pntr_sound* pntr_load_sound(pntr_app* app, const char* fileName) {
    if (app == NULL) {
        return pntr_set_error(PNTR_ERROR_INVALID_ARGS);
    }

    pntr_app_sound_type type = pntr_app_get_file_sound_type(fileName);
    if (type == PNTR_APP_SOUND_TYPE_UNKNOWN) {
        return pntr_set_error(PNTR_ERROR_NOT_SUPPORTED);
    }

    unsigned int bytesRead;
    unsigned char* data = pntr_load_file(fileName, &bytesRead);
    if (data == NULL) {
        return NULL;
    }

    pntr_sound* sound = pntr_load_sound_from_memory(app, type, data, bytesRead);

    #ifndef PNTR_APP_LOAD_SOUND_FROM_MEMORY
        // With no platform hook there was nothing to take ownership of the data, so clean it
        // up rather than leak the whole file on every call. Platforms that do have a hook own
        // the data from here, including on their own failure paths.
        pntr_unload_file(data);
    #endif

    return sound;
}

PNTR_APP_API void* pntr_app_userdata(pntr_app* app) {
    if (app == NULL) {
        return NULL;
    }

    return app->userData;
}

PNTR_APP_API int pntr_app_width(pntr_app* app) {
    if (app->screen == NULL) {
        return app->width;
    }

    return app->screen->width;
}

PNTR_APP_API int pntr_app_height(pntr_app* app) {
    if (app->screen == NULL) {
        return app->height;
    }

    return app->screen->height;
}

PNTR_APP_API float pntr_app_delta_time(pntr_app* app) {
    return app->deltaTime;
}

PNTR_APP_API int pntr_app_fps(pntr_app* app) {
    return app->actualFPS;
}

PNTR_APP_API void pntr_app_set_userdata(pntr_app* app, void* userData) {
    if (app == NULL) {
        return;
    }
    app->userData = userData;
}

PNTR_APP_API void pntr_app_process_event(pntr_app* app, pntr_app_event* event) {
    if (app == NULL || event == NULL) {
        return;
    }

    // Stamp the application on the event so that every platform doesn't have to remember to.
    event->app = app;

    // The event indices address fixed size state arrays, so a platform that reports a raw
    // scancode, button number or device id would otherwise write outside of pntr_app.
    switch (event->type) {
        case PNTR_APP_EVENTTYPE_KEY_DOWN:
        case PNTR_APP_EVENTTYPE_KEY_UP:
            if ((int)event->key < (int)PNTR_APP_KEY_FIRST || (int)event->key >= (int)PNTR_APP_KEY_LAST) {
                return;
            }
            break;
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN:
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP:
            if (event->gamepad < 0 || event->gamepad >= PNTR_APP_MAX_GAMEPADS) {
                return;
            }
            if ((int)event->gamepadButton < (int)PNTR_APP_GAMEPAD_BUTTON_FIRST || (int)event->gamepadButton >= (int)PNTR_APP_GAMEPAD_BUTTON_LAST) {
                return;
            }
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN:
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP:
            if ((int)event->mouseButton < (int)PNTR_APP_MOUSE_BUTTON_FIRST || (int)event->mouseButton >= (int)PNTR_APP_MOUSE_BUTTON_LAST) {
                return;
            }
            break;
        default:
            break;
    }

    switch (event->type) {
        // Edges are only recorded when the state actually changes, so a key repeat (a KEY_DOWN
        // for a key that is already down) doesn't report another press.
        case PNTR_APP_EVENTTYPE_KEY_DOWN:
            if (!app->keysDown[event->key]) {
                app->keysPressed[event->key] = true;
            }
            app->keysDown[event->key] = true;
            app->keysChanged = true;
            break;
        case PNTR_APP_EVENTTYPE_KEY_UP:
            if (app->keysDown[event->key]) {
                app->keysReleased[event->key] = true;
            }
            app->keysDown[event->key] = false;
            app->keysChanged = true;
            break;
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN: {
            int flag = PNTR_APP_GAMEPAD_BUTTON_FLAG(event->gamepadButton);
            app->gamepadButtonPressed[event->gamepad] |= flag & ~app->gamepadButtonState[event->gamepad];
            app->gamepadButtonState[event->gamepad] |= flag;
            break;
        }
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP: {
            int flag = PNTR_APP_GAMEPAD_BUTTON_FLAG(event->gamepadButton);
            app->gamepadButtonReleased[event->gamepad] |= flag & app->gamepadButtonState[event->gamepad];
            app->gamepadButtonState[event->gamepad] &= ~flag;
            break;
        }
        case PNTR_APP_EVENTTYPE_MOUSE_MOVE:
            // Passing in a delta change means we're acting on mouse move rather than position.
            if (event->mouseDeltaX != 0 || event->mouseDeltaY != 0) {
                app->mouseDeltaX = event->mouseDeltaX;
                app->mouseDeltaY = event->mouseDeltaY;
                app->mouseX += event->mouseDeltaX;
                app->mouseY += event->mouseDeltaY;
                app->mouseChanged = true;
            }
            else {
                event->mouseDeltaX = event->mouseX - app->mouseX;
                event->mouseDeltaY = event->mouseY - app->mouseY;
                if (event->mouseDeltaX == 0 && event->mouseDeltaY == 0) {
                    return;
                }
                app->mouseDeltaX = event->mouseDeltaX;
                app->mouseDeltaY = event->mouseDeltaY;
                app->mouseX = event->mouseX;
                app->mouseY = event->mouseY;
                app->mouseChanged = true;
            }

            _pntr_app_clamp_mouse(app);
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_WHEEL:
            app->mouseWheel += event->mouseWheel;
            app->mouseWheelX += event->mouseWheelX;
            app->mouseWheelChanged = true;
            event->mouseX = app->mouseX;
            event->mouseY = app->mouseY;
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN:
            if (!app->mouseButtonsDown[event->mouseButton]) {
                app->mouseButtonsPressed[event->mouseButton] = true;
            }
            app->mouseButtonsDown[event->mouseButton] = true;
            app->mouseButtonsChanged = true;
            event->mouseX = app->mouseX;
            event->mouseY = app->mouseY;
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP:
            if (app->mouseButtonsDown[event->mouseButton]) {
                app->mouseButtonsReleased[event->mouseButton] = true;
            }
            app->mouseButtonsDown[event->mouseButton] = false;
            app->mouseButtonsChanged = true;
            event->mouseX = app->mouseX;
            event->mouseY = app->mouseY;
            break;
        default:
            // Not covered here.
            break;
    }

    if (app->event != NULL) {
        app->event(app, event);
    }
}

PNTR_APP_API void pntr_app_pre_events(pntr_app* app) {
    if (app->keysChanged) {
        // Clear the key presses and releases that the last update() saw.
        for (int i = PNTR_APP_KEY_FIRST; i < PNTR_APP_KEY_LAST; i++) {
            app->keysPressed[i] = false;
            app->keysReleased[i] = false;
        }
        app->keysChanged = false;
    }

    for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
        app->gamepadButtonPressed[i] = 0;
        app->gamepadButtonReleased[i] = 0;
    }

    if (app->mouseWheelChanged) {
        app->mouseWheel = 0;
        app->mouseWheelX = 0;
        app->mouseWheelChanged = false;
    }

    if (app->mouseButtonsChanged) {
        for (int i = PNTR_APP_MOUSE_BUTTON_FIRST; i < PNTR_APP_MOUSE_BUTTON_LAST; i++) {
            app->mouseButtonsPressed[i] = false;
            app->mouseButtonsReleased[i] = false;
        }
        app->mouseButtonsChanged = false;
    }

    if (app->mouseChanged) {
        app->mouseDeltaX = 0;
        app->mouseDeltaY = 0;
        app->mouseChanged = false;
    }
}

PNTR_APP_API bool pntr_app_key_pressed(pntr_app* app, pntr_app_key key) {
    return app->keysPressed[key];
}

PNTR_APP_API bool pntr_app_key_down(pntr_app* app, pntr_app_key key) {
    return app->keysDown[key];
}

PNTR_APP_API bool pntr_app_key_released(pntr_app* app, pntr_app_key key) {
    return app->keysReleased[key];
}

PNTR_APP_API bool pntr_app_key_up(pntr_app* app, pntr_app_key key) {
    return !app->keysDown[key];
}

/**
 * Checks if a given gamepad button was pressed.
 *
 * @param app The active application.
 * @param gamepad The gamepad to check. If set to -1, will check all gamepads.
 * @param button The button to check.
 *
 * @return True or false, depending on whether or not the button was pressed.
 */
PNTR_APP_API bool pntr_app_gamepad_button_pressed(pntr_app* app, int gamepad, pntr_app_gamepad_button button) {
    if (app == NULL) {
        return false;
    }

    if (gamepad < 0) {
        for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
            if ((app->gamepadButtonPressed[i] & PNTR_APP_GAMEPAD_BUTTON_FLAG(button)) != 0) {
                return true;
            }
        }

        return false;
    }

    if (gamepad >= PNTR_APP_MAX_GAMEPADS) {
        return false;
    }

    return (app->gamepadButtonPressed[gamepad] & PNTR_APP_GAMEPAD_BUTTON_FLAG(button)) != 0;
}

/**
 * Checks if a given gamepad button is down.
 *
 * @param app The active application.
 * @param gamepad The gamepad to check. If set to -1, will check all gamepads.
 * @param button The button to check.
 *
 * @return True or false, depending on whether or not the button is currently down.
 */
PNTR_APP_API bool pntr_app_gamepad_button_down(pntr_app* app, int gamepad, pntr_app_gamepad_button button) {
    if (app == NULL) {
        return false;
    }

    if (gamepad < 0) {
        for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
            if ((app->gamepadButtonState[i] & PNTR_APP_GAMEPAD_BUTTON_FLAG(button)) != 0) {
                return true;
            }
        }

        return false;
    }

    if (gamepad >= PNTR_APP_MAX_GAMEPADS) {
        return false;
    }

    return (app->gamepadButtonState[gamepad] & PNTR_APP_GAMEPAD_BUTTON_FLAG(button)) != 0;
}

/**
 * Checks if a given gamepad button was released.
 *
 * @param app The active application.
 * @param gamepad The gamepad to check. If set to -1, will check all gamepads.
 * @param button The button to check.
 *
 * @return True or false, depending on whether or not the button was released.
 */
PNTR_APP_API bool pntr_app_gamepad_button_released(pntr_app* app, int gamepad, pntr_app_gamepad_button button) {
    if (app == NULL) {
        return false;
    }

    if (gamepad < 0) {
        for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
            if ((app->gamepadButtonReleased[i] & PNTR_APP_GAMEPAD_BUTTON_FLAG(button)) != 0) {
                return true;
            }
        }

        return false;
    }

    if (gamepad >= PNTR_APP_MAX_GAMEPADS) {
        return false;
    }

    return (app->gamepadButtonReleased[gamepad] & PNTR_APP_GAMEPAD_BUTTON_FLAG(button)) != 0;
}

PNTR_APP_API float pntr_app_mouse_x(pntr_app* app) {
    return app->mouseX;
}

PNTR_APP_API float pntr_app_mouse_y(pntr_app* app) {
    return app->mouseY;
}

PNTR_APP_API float pntr_app_mouse_delta_x(pntr_app* app) {
    return app->mouseDeltaX;
}

PNTR_APP_API float pntr_app_mouse_delta_y(pntr_app* app) {
    return app->mouseDeltaY;
}

PNTR_APP_API int pntr_app_mouse_wheel(pntr_app* app) {
    return app->mouseWheel;
}

PNTR_APP_API int pntr_app_mouse_wheel_x(pntr_app* app) {
    return app->mouseWheelX;
}

PNTR_APP_API bool pntr_app_mouse_button_pressed(pntr_app* app, pntr_app_mouse_button button) {
    return app->mouseButtonsPressed[button];
}

PNTR_APP_API bool pntr_app_mouse_button_down(pntr_app* app, pntr_app_mouse_button button) {
    return app->mouseButtonsDown[button];
}

PNTR_APP_API bool pntr_app_mouse_button_released(pntr_app* app, pntr_app_mouse_button button) {
    return app->mouseButtonsReleased[button];
}
PNTR_APP_API bool pntr_app_mouse_button_up(pntr_app* app, pntr_app_mouse_button button) {
    return !pntr_app_mouse_button_down(app, button);
}

PNTR_APP_API bool pntr_app_show_mouse(pntr_app* app, bool show) {
    if (app == NULL) {
        return false;
    }

    #ifdef PNTR_APP_SHOW_MOUSE
        return PNTR_APP_SHOW_MOUSE(app, show);
    #else
        (void)show;
        return false;
    #endif
}

/**
 * Change the size of the screen.
 *
 * @param app The application to act on.
 * @param width The desired width of the screen.
 * @param height The desired height of the screen.
 *
 * @return True or false depending on if the screen size is now matching the desired width and height.
 */
PNTR_APP_API bool pntr_app_set_size(pntr_app* app, int width, int height) {
    if (app == NULL || width <= 0 || height <= 0) {
        return false;
    }

    // Make sure we're not resizing twice.
    if (pntr_app_width(app) == width && pntr_app_height(app) == height) {
        return true;
    }

    // Create a new backbuffer.
    pntr_image* new_screen = pntr_image_resize(app->screen, width, height, PNTR_FILTER_NEARESTNEIGHBOR);
    if (new_screen == NULL) {
        return false;
    }

    // Request that the platform resizes the window.
    if (!pntr_app_platform_set_size(app, width, height)) {
        pntr_unload_image(new_screen);
        return false;
    }

    // A recording has one size, so it ends here, if it has any frames yet.
    _pntr_app_recording_resize(app);

    // Swap the buffers in place, so that the screen pointer update() was given stays valid.
    pntr_image oldScreen = *app->screen;
    *app->screen = *new_screen;
    *new_screen = oldScreen;
    pntr_unload_image(new_screen);
    app->width = app->screen->width;
    app->height = app->screen->height;
    _pntr_app_clamp_mouse(app);

    return true;
}

PNTR_APP_API void* pntr_app_load_arg_file(pntr_app* app, unsigned int* size) {
    if (app == NULL) {
        return NULL;
    }

    // See if the data is already available.
    if (app->argFileData != NULL && app->argFileDataSize > 0) {
        // Copy the memory as an output, as the application is now responsible to unload it.
        void* output = pntr_load_memory(app->argFileDataSize);
        if (output == NULL) {
            return NULL;
        }
        pntr_memory_copy(output, app->argFileData, app->argFileDataSize);
        if (size != NULL) {
            *size = app->argFileDataSize;
        }
        return output;
    }

    // Load the file directly.
    if (app->argFile != NULL && app->argFile[0] != '\0') {
        unsigned int loadedSize =  0;
        void* output = pntr_load_file(app->argFile, &loadedSize);
        if (size != NULL) {
            *size = loadedSize;
        }
        return output;
    }

    return NULL;
}

PNTR_APP_API void pntr_app_log(pntr_app_log_type type, const char* message) {
#ifdef PNTR_APP_LOG
    PNTR_APP_LOG(type, message);
#else
    switch (type) {
        case PNTR_APP_LOG_ERROR:
            fprintf(stderr, "%s\n", message);
        break;
        case PNTR_APP_LOG_DEBUG:
            // Skip debug messages if NDEBUG is defined.
            #ifndef NDEBUG
                printf("%s\n", message);
            #endif
        break;
        default:
            printf("%s\n", message);
        break;
    }
#endif
}

#ifdef PNTR_ENABLE_VARGS
PNTR_APP_API void pntr_app_log_ex(pntr_app_log_type type, const char* message, ...) {
    #ifndef PNTR_APP_LOG_EX_STRING_LENGTH
    #define PNTR_APP_LOG_EX_STRING_LENGTH 256
    #endif
    char output[PNTR_APP_LOG_EX_STRING_LENGTH];

    va_list arg_ptr;
    va_start(arg_ptr, message);
    vsnprintf(output, PNTR_APP_LOG_EX_STRING_LENGTH, message, arg_ptr);
    va_end(arg_ptr);

    pntr_app_log(type, output);
}
#endif

PNTR_APP_API const char* pntr_app_title(pntr_app* app) {
    if (app == NULL) {
        return NULL;
    }

    return app->title;
}

PNTR_APP_API void pntr_app_set_title(pntr_app* app, const char* title) {
    if (app == NULL || title == NULL) {
        return;
    }

    app->title = title;

    #ifdef PNTR_APP_SET_TITLE
        PNTR_APP_SET_TITLE(app, title);
    #endif
}

PNTR_APP_API float pntr_app_random_float(pntr_app* app, float min, float max) {
    if (app == NULL) {
        return 0.0f;
    }
    return prand_float(&app->prand, min, max);
}

PNTR_APP_API int pntr_app_random(pntr_app* app, int min, int max) {
    if (app == NULL) {
        return 0;
    }

    // prand_int() calculates (max - min + 1), which divides by zero when the range is
    // inverted, so swap them rather than crashing.
    if (min > max) {
        int swap = min;
        min = max;
        max = swap;
    }

    return prand_int(&app->prand, min, max);
}

PNTR_APP_API uint64_t pntr_app_random_seed(pntr_app* app) {
    if (app == NULL) {
        return 0;
    }
    return app->randomSeed;
}

PNTR_APP_API void pntr_app_random_set_seed(pntr_app* app, uint64_t seed) {
    if (app == NULL) {
        return;
    }
    app->randomSeed = seed;
    prand_init(&app->prand, seed);
}

/**
 * Set the clipboard text.
 *
 * On the platform front, the `PNTR_APP_SET_CLIPBOARD` macro can be defined to handle setting the clipboard.
 *
 * @param app The application to act on.
 * @param text The text to set the clipboard to.
 * @param text_size The length of the text to set. Use 0 to determine the length automatically.
 */
PNTR_APP_API void pntr_app_set_clipboard(pntr_app* app, const char* text, int text_size) {
    if (app == NULL || text == NULL) {
        return;
    }

    if (app->clipboard != NULL) {
        pntr_unload_memory(app->clipboard);
    }

    // Copy the clipboard text.
    size_t length = text_size <= 0 ? PNTR_STRSIZE(text) : (size_t)(text_size + 1);
    app->clipboard = (char*)pntr_load_memory(length);
    if (app->clipboard == NULL) {
        return;
    }

    // Copy the memory.
    size_t i;
    for (i = 0; i < length - (size_t)1; i++) {
        app->clipboard[i] = text[i];
    }
    app->clipboard[i] = '\0';

    #ifdef PNTR_APP_SET_CLIPBOARD
        PNTR_APP_SET_CLIPBOARD(app, app->clipboard);
    #endif
}

/**
 * Get the clipboard text.
 *
 * On the platform front, the `PNTR_APP_CLIPBOARD` macro can be defined to handle getting the clipboard. It will create new memory with the text, only if it has changed.
 *
 * @param app The application to act on.
 *
 * @return The clipboard text, or NULL if there hasn't been any clipboard text set.
 */
PNTR_APP_API const char* pntr_app_clipboard(pntr_app* app) {
    if (app == NULL) {
        return NULL;
    }

    #ifdef PNTR_APP_CLIPBOARD
        const char* clipboard = PNTR_APP_CLIPBOARD(app);
        if (clipboard != NULL) {
            if (app->clipboard != NULL) {
                pntr_unload_memory((void*)app->clipboard);
            }
            app->clipboard = (char*)clipboard;
        }
    #endif
    return app->clipboard;
}

/**
 * Build the cache of default option values, the first of each option's values.
 *
 * All the defaults share one allocation, each terminated with a '\0', in the order of
 * app->options.
 *
 * @internal
 */
static bool pntr_app_load_option_defaults(pntr_app* app) {
    size_t size = 0;
    for (int i = 0; i < app->optionsCount; i++) {
        const char* values = app->options[i].values;
        size_t length = 0;
        while (values != NULL && values[length] != '\0' && values[length] != '|') {
            length++;
        }
        size += length + 1;
    }

    app->optionDefaults = (char*)pntr_load_memory(size);
    if (app->optionDefaults == NULL) {
        return false;
    }

    char* output = app->optionDefaults;
    for (int i = 0; i < app->optionsCount; i++) {
        const char* values = app->options[i].values;
        while (values != NULL && *values != '\0' && *values != '|') {
            *output++ = *values++;
        }
        *output++ = '\0';
    }

    return true;
}

/**
 * Get the current value of one of the application's options.
 *
 * On the platform front, the `PNTR_APP_OPTION` macro can be defined to report the value the user
 * chose. When it's undefined or returns NULL, the option's default value is used.
 *
 * @param app The application to act on.
 * @param key The key of the option.
 *
 * @return The value of the option, or NULL if there is no option with that key.
 */
PNTR_APP_API const char* pntr_app_option(pntr_app* app, const char* key) {
    if (app == NULL || app->options == NULL || key == NULL) {
        return NULL;
    }

    for (int i = 0; i < app->optionsCount; i++) {
        // Compare the keys.
        const char* a = app->options[i].key;
        const char* b = key;
        if (a == NULL) {
            continue;
        }
        while (*a != '\0' && *a == *b) {
            a++;
            b++;
        }
        if (*a != *b) {
            continue;
        }

        #ifdef PNTR_APP_OPTION
            const char* value = PNTR_APP_OPTION(app, key);
            if (value != NULL) {
                return value;
            }
        #endif

        // Fall back to the default value.
        if (app->optionDefaults == NULL && !pntr_app_load_option_defaults(app)) {
            return NULL;
        }

        const char* output = app->optionDefaults;
        for (int j = 0; j < i; j++) {
            while (*output != '\0') {
                output++;
            }
            output++;
        }
        return output;
    }

    return NULL;
}

/**
 * Get the current value of one of the application's options as an integer.
 *
 * @param app The application to act on.
 * @param key The key of the option.
 *
 * @return The value of the option as an integer, or 0 if there is no option with that key.
 */
PNTR_APP_API int pntr_app_option_int(pntr_app* app, const char* key) {
    const char* value = pntr_app_option(app, key);
    if (value == NULL) {
        return 0;
    }

    int sign = 1;
    if (*value == '-' || *value == '+') {
        sign = (*value == '-') ? -1 : 1;
        value++;
    }

    int output = 0;
    while (*value >= '0' && *value <= '9') {
        output = output * 10 + (*value - '0');
        value++;
    }

    return sign * output;
}

/**
 * Get the current value of one of the application's options as a float.
 *
 * @param app The application to act on.
 * @param key The key of the option.
 *
 * @return The value of the option as a float, or 0.0f if there is no option with that key.
 */
PNTR_APP_API float pntr_app_option_float(pntr_app* app, const char* key) {
    const char* value = pntr_app_option(app, key);
    if (value == NULL) {
        return 0.0f;
    }

    float sign = 1.0f;
    if (*value == '-' || *value == '+') {
        sign = (*value == '-') ? -1.0f : 1.0f;
        value++;
    }

    float output = 0.0f;
    while (*value >= '0' && *value <= '9') {
        output = output * 10.0f + (float)(*value - '0');
        value++;
    }

    if (*value == '.') {
        value++;
        float scale = 0.1f;
        while (*value >= '0' && *value <= '9') {
            output += (float)(*value - '0') * scale;
            scale *= 0.1f;
            value++;
        }
    }

    return sign * output;
}

/**
 * Get the current value of one of the application's options as a boolean.
 *
 * @param app The application to act on.
 * @param key The key of the option.
 *
 * @return True if the value is "true", "enabled", "on", "yes" or "1", ignoring case.
 */
PNTR_APP_API bool pntr_app_option_bool(pntr_app* app, const char* key) {
    const char* value = pntr_app_option(app, key);
    if (value == NULL) {
        return false;
    }

    const char* truthy[] = { "true", "enabled", "on", "yes", "1" };
    for (size_t i = 0; i < sizeof(truthy) / sizeof(truthy[0]); i++) {
        // Compare, ignoring case.
        const char* a = truthy[i];
        const char* b = value;
        while (*a != '\0' && (*b == *a || (*a >= 'a' && *a <= 'z' && *b == *a - 'a' + 'A'))) {
            a++;
            b++;
        }
        if (*a == '\0' && *b == '\0') {
            return true;
        }
    }

    return false;
}

PNTR_APP_API void pntr_app_set_save_size(pntr_app* app, size_t size) {
    if (app == NULL) {
        return;
    }
    app->saveSize = size;
}

PNTR_APP_API size_t pntr_app_save_size(pntr_app* app) {
    if (app == NULL || app->saveSize == 0) {
        return PNTR_APP_SAVE_SIZE;
    }
    return app->saveSize;
}

PNTR_APP_API bool pntr_app_has_feature(pntr_app* app, pntr_app_feature feature) {
    (void)app;

    switch (feature) {
        // Derived from the hook macros the platform defined.
        case PNTR_APP_FEATURE_SOUND:
            #ifdef PNTR_APP_PLAY_SOUND
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_VOLUME:
            #ifdef PNTR_APP_SET_VOLUME
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_CLIPBOARD:
            #if defined(PNTR_APP_CLIPBOARD) && defined(PNTR_APP_SET_CLIPBOARD)
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_TITLE:
            #ifdef PNTR_APP_SET_TITLE
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_ICON:
            #ifdef PNTR_APP_SET_ICON
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_CURSOR:
            #ifdef PNTR_APP_SHOW_MOUSE
                return true;
            #else
                return false;
            #endif

        // Declared by the platform, as there's no hook macro to infer these from.
        case PNTR_APP_FEATURE_KEYBOARD:
            #ifdef PNTR_APP_HAS_KEYBOARD
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_MOUSE:
            #ifdef PNTR_APP_HAS_MOUSE
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_GAMEPAD:
            #ifdef PNTR_APP_HAS_GAMEPAD
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_FILE_DROPPED:
            #ifdef PNTR_APP_HAS_FILE_DROPPED
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_SAVE_LOAD:
            #ifdef PNTR_APP_HAS_SAVE_LOAD
                return true;
            #else
                return false;
            #endif
        case PNTR_APP_FEATURE_CHEAT:
            #ifdef PNTR_APP_HAS_CHEAT
                return true;
            #else
                return false;
            #endif

        // Built into pntr_app itself, unless it was left out.
        case PNTR_APP_FEATURE_RECORDING:
            #ifndef PNTR_APP_NO_GIF
                return true;
            #else
                return false;
            #endif

        case PNTR_APP_FEATURE_LAST:
        default:
            return false;
    }
}

/**
 * Whether two names are the same, ignoring the case of ASCII letters.
 */
static bool _pntr_app_name_equals(const char* a, const char* b) {
    for (;; a++, b++) {
        char x = (*a >= 'A' && *a <= 'Z') ? (char)(*a - 'A' + 'a') : *a;
        char y = (*b >= 'A' && *b <= 'Z') ? (char)(*b - 'A' + 'a') : *b;
        if (x != y) {
            return false;
        }
        if (x == '\0') {
            return true;
        }
    }
}

/**
 * The name of a key or button.
 */
typedef struct _pntr_app_name {
    const char* name; /** The name, in lowercase. */
    int value; /** The pntr_app_key, pntr_app_gamepad_button or pntr_app_mouse_button. */
} _pntr_app_name;

static const _pntr_app_name _pntr_app_key_names[] = {
    // Letters, digits and punctuation.
    {"a", PNTR_APP_KEY_A}, {"b", PNTR_APP_KEY_B}, {"c", PNTR_APP_KEY_C}, {"d", PNTR_APP_KEY_D},
    {"e", PNTR_APP_KEY_E}, {"f", PNTR_APP_KEY_F}, {"g", PNTR_APP_KEY_G}, {"h", PNTR_APP_KEY_H},
    {"i", PNTR_APP_KEY_I}, {"j", PNTR_APP_KEY_J}, {"k", PNTR_APP_KEY_K}, {"l", PNTR_APP_KEY_L},
    {"m", PNTR_APP_KEY_M}, {"n", PNTR_APP_KEY_N}, {"o", PNTR_APP_KEY_O}, {"p", PNTR_APP_KEY_P},
    {"q", PNTR_APP_KEY_Q}, {"r", PNTR_APP_KEY_R}, {"s", PNTR_APP_KEY_S}, {"t", PNTR_APP_KEY_T},
    {"u", PNTR_APP_KEY_U}, {"v", PNTR_APP_KEY_V}, {"w", PNTR_APP_KEY_W}, {"x", PNTR_APP_KEY_X},
    {"y", PNTR_APP_KEY_Y}, {"z", PNTR_APP_KEY_Z}, {"0", PNTR_APP_KEY_0}, {"1", PNTR_APP_KEY_1},
    {"2", PNTR_APP_KEY_2}, {"3", PNTR_APP_KEY_3}, {"4", PNTR_APP_KEY_4}, {"5", PNTR_APP_KEY_5},
    {"6", PNTR_APP_KEY_6}, {"7", PNTR_APP_KEY_7}, {"8", PNTR_APP_KEY_8}, {"9", PNTR_APP_KEY_9},
    {"'", PNTR_APP_KEY_APOSTROPHE}, {",", PNTR_APP_KEY_COMMA}, {"-", PNTR_APP_KEY_MINUS}, {".", PNTR_APP_KEY_PERIOD},
    {"/", PNTR_APP_KEY_SLASH}, {";", PNTR_APP_KEY_SEMICOLON}, {"=", PNTR_APP_KEY_EQUAL}, {"[", PNTR_APP_KEY_LEFT_BRACKET},
    {"\\", PNTR_APP_KEY_BACKSLASH}, {"]", PNTR_APP_KEY_RIGHT_BRACKET}, {"`", PNTR_APP_KEY_GRAVE_ACCENT},

    // Function keys.
    {"f1", PNTR_APP_KEY_F1}, {"f2", PNTR_APP_KEY_F2}, {"f3", PNTR_APP_KEY_F3}, {"f4", PNTR_APP_KEY_F4}, {"f5", PNTR_APP_KEY_F5},
    {"f6", PNTR_APP_KEY_F6}, {"f7", PNTR_APP_KEY_F7}, {"f8", PNTR_APP_KEY_F8}, {"f9", PNTR_APP_KEY_F9}, {"f10", PNTR_APP_KEY_F10},
    {"f11", PNTR_APP_KEY_F11}, {"f12", PNTR_APP_KEY_F12}, {"f13", PNTR_APP_KEY_F13}, {"f14", PNTR_APP_KEY_F14}, {"f15", PNTR_APP_KEY_F15},
    {"f16", PNTR_APP_KEY_F16}, {"f17", PNTR_APP_KEY_F17}, {"f18", PNTR_APP_KEY_F18}, {"f19", PNTR_APP_KEY_F19}, {"f20", PNTR_APP_KEY_F20},
    {"f21", PNTR_APP_KEY_F21}, {"f22", PNTR_APP_KEY_F22}, {"f23", PNTR_APP_KEY_F23}, {"f24", PNTR_APP_KEY_F24}, {"f25", PNTR_APP_KEY_F25},

    // The others, with their other names after the one that pntr_app_key_name() gives.
    {"space", PNTR_APP_KEY_SPACE},
    {" ", PNTR_APP_KEY_SPACE},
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

static const _pntr_app_name _pntr_app_gamepad_button_names[] = {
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

static const _pntr_app_name _pntr_app_mouse_button_names[] = {
    {"left", PNTR_APP_MOUSE_BUTTON_LEFT},
    {"right", PNTR_APP_MOUSE_BUTTON_RIGHT},
    {"middle", PNTR_APP_MOUSE_BUTTON_MIDDLE},
    {"x1", PNTR_APP_MOUSE_BUTTON_X1},
    {"x2", PNTR_APP_MOUSE_BUTTON_X2},
};

/**
 * Finds the value with the given name, ignoring case, or returns the unknown one.
 */
static int _pntr_app_value_from_name(const _pntr_app_name* names, size_t count, const char* name, int unknown) {
    for (size_t i = 0; name != NULL && i < count; i++) {
        if (_pntr_app_name_equals(name, names[i].name)) {
            return names[i].value;
        }
    }
    return unknown;
}

/**
 * Finds the first name that the value has, or returns an empty string.
 */
static const char* _pntr_app_name_from_value(const _pntr_app_name* names, size_t count, int value) {
    for (size_t i = 0; i < count; i++) {
        if (names[i].value == value) {
            return names[i].name;
        }
    }
    return "";
}

#define _PNTR_APP_COUNT(names) (sizeof(names) / sizeof((names)[0]))

PNTR_APP_API pntr_app_key pntr_app_key_from_name(const char* name) {
    return (pntr_app_key)_pntr_app_value_from_name(_pntr_app_key_names, _PNTR_APP_COUNT(_pntr_app_key_names), name, PNTR_APP_KEY_INVALID);
}

PNTR_APP_API const char* pntr_app_key_name(pntr_app_key key) {
    return _pntr_app_name_from_value(_pntr_app_key_names, _PNTR_APP_COUNT(_pntr_app_key_names), (int)key);
}

PNTR_APP_API pntr_app_gamepad_button pntr_app_gamepad_button_from_name(const char* name) {
    return (pntr_app_gamepad_button)_pntr_app_value_from_name(_pntr_app_gamepad_button_names, _PNTR_APP_COUNT(_pntr_app_gamepad_button_names), name, PNTR_APP_GAMEPAD_BUTTON_UNKNOWN);
}

PNTR_APP_API const char* pntr_app_gamepad_button_name(pntr_app_gamepad_button button) {
    return _pntr_app_name_from_value(_pntr_app_gamepad_button_names, _PNTR_APP_COUNT(_pntr_app_gamepad_button_names), (int)button);
}

PNTR_APP_API pntr_app_mouse_button pntr_app_mouse_button_from_name(const char* name) {
    return (pntr_app_mouse_button)_pntr_app_value_from_name(_pntr_app_mouse_button_names, _PNTR_APP_COUNT(_pntr_app_mouse_button_names), name, PNTR_APP_MOUSE_BUTTON_UNKNOWN);
}

PNTR_APP_API const char* pntr_app_mouse_button_name(pntr_app_mouse_button button) {
    return _pntr_app_name_from_value(_pntr_app_mouse_button_names, _PNTR_APP_COUNT(_pntr_app_mouse_button_names), (int)button);
}

#ifndef PNTR_APP_NO_GIF
/**
 * A recording in progress, which pntr_app::recording points to.
 */
typedef struct pntr_app_recording_state {
    MsfGifState gif;    // The encoder, which holds the frames until the recording stops.
    char* fileName;     // Where the recording is saved.
    int width;          // The size of the recording, which is the screen's at the first frame.
    int height;
    int frames;         // How many frames have been taken.
    bool failed;        // The encoder couldn't go on, so there's nothing left to save.
    float due;          // Seconds towards the next frame, which is taken at PNTR_APP_GIF_FPS.
    float elapsed;      // Seconds since the last frame was taken.
    float carry;        // Hundredths of a second cut off the frame delays so far, owed to the next.
} pntr_app_recording_state;

/**
 * Adds the screen to the recording as a frame.
 *
 * @param hundredths How long the frame lasts, in hundredths of a second.
 */
static void _pntr_app_recording_encode(pntr_app* app, pntr_app_recording_state* recording, float hundredths) {
    // The encoder starts with the first frame, so that the screen can be resized up until then.
    // The size is stored in 16 bits.
    if (recording->frames == 0) {
        recording->width = app->screen->width;
        recording->height = app->screen->height;
        if (recording->width > 65535 || recording->height > 65535 ||
                msf_gif_begin(&recording->gif, recording->width, recording->height) == 0) {
            recording->failed = true;
            pntr_app_log(PNTR_APP_LOG_ERROR, "pntr_app: Failed to start the recording");
            return;
        }
    }

    // Delays are whole hundredths, so what's cut off one frame goes onto the next, and the
    // recording keeps time. They're cut off rather than rounded so that no frame is ever due
    // late: a player then shows each one on the same display refresh the application did,
    // where a late one would wait for the next refresh, and stutter. Browsers play anything
    // under two as ten.
    hundredths += recording->carry;
    int delay = (int)(hundredths + 0.01f);
    if (delay < 2) {
        delay = 2;
    }
    else if (delay > 65535) {
        delay = 65535;
        hundredths = 65535.0f;
    }
    recording->carry = hundredths - (float)delay;
    recording->elapsed = 0.0f;

    #ifdef PNTR_PIXELFORMAT_ARGB
        msf_gif_bgra_flag = 1;
    #else
        msf_gif_bgra_flag = 0;
    #endif

    if (msf_gif_frame(&recording->gif, (uint8_t*)app->screen->data, delay, 16, app->screen->pitch) == 0) {
        // It frees everything it had when it runs out of memory.
        recording->failed = true;
        pntr_app_log(PNTR_APP_LOG_ERROR, "pntr_app: Ran out of memory for the recording");
        return;
    }

    recording->frames++;
}
#endif  // PNTR_APP_NO_GIF

/**
 * Ends the recording and frees it.
 *
 * @param save Whether to write the file, rather than throw the recording away.
 *
 * @return True when the file was saved.
 */
static bool _pntr_app_recording_end(pntr_app* app, bool save) {
    #ifdef PNTR_APP_NO_GIF
        (void)app;
        (void)save;
        return false;
    #else
        if (app == NULL || app->recording == NULL) {
            return false;
        }

        pntr_app_recording_state* recording = (pntr_app_recording_state*)app->recording;

        // A recording that stops before any update() still has the screen to show.
        if (save && recording->frames == 0 && !recording->failed && app->screen != NULL) {
            _pntr_app_recording_encode(app, recording, 100.0f / (float)(PNTR_APP_GIF_FPS));
        }

        // This frees the encoder, and gives back nothing if it never started, or failed.
        bool saved = false;
        MsfGifResult result = msf_gif_end(&recording->gif);
        if (save) {
            if (result.data != NULL && recording->frames > 0 && result.dataSize <= (size_t)0xFFFFFFFF) {
                saved = pntr_save_file(recording->fileName, result.data, (unsigned int)result.dataSize);
            }
            if (!saved) {
                pntr_app_log(PNTR_APP_LOG_ERROR, "pntr_app: Failed to save the recording");
            }
        }
        msf_gif_free(result);

        pntr_unload_memory(recording->fileName);
        pntr_unload_memory(recording);
        app->recording = NULL;

        return saved;
    #endif
}

PNTR_APP_API bool pntr_app_start_recording(pntr_app* app, const char* fileName) {
    #ifdef PNTR_APP_NO_GIF
        (void)app;
        (void)fileName;
        return false;
    #else
        if (app == NULL || app->screen == NULL || fileName == NULL || app->recording != NULL) {
            return false;
        }

        // GIF is the only format there is to record to.
        size_t length = PNTR_STRSIZE(fileName) - (size_t)1;
        if (length < 4 || !_pntr_app_name_equals(fileName + length - 4, ".gif")) {
            return false;
        }

        pntr_app_recording_state* recording = (pntr_app_recording_state*)pntr_load_memory(sizeof(pntr_app_recording_state));
        if (recording == NULL) {
            return false;
        }
        PNTR_MEMSET(recording, 0, sizeof(pntr_app_recording_state));

        recording->fileName = (char*)pntr_load_memory(length + 1);
        if (recording->fileName == NULL) {
            pntr_unload_memory(recording);
            return false;
        }
        PNTR_MEMCPY(recording->fileName, fileName, length + 1);

        app->recording = recording;
        return true;
    #endif
}

/**
 * Ends the recording when the screen is about to change size, as a recording has one size.
 * One that has no frames yet carries on, at the new size.
 */
static void _pntr_app_recording_resize(pntr_app* app) {
    #ifdef PNTR_APP_NO_GIF
        (void)app;
    #else
        if (app->recording != NULL && ((pntr_app_recording_state*)app->recording)->frames > 0) {
            pntr_app_stop_recording(app);
        }
    #endif
}

PNTR_APP_API bool pntr_app_stop_recording(pntr_app* app) {
    return _pntr_app_recording_end(app, true);
}

PNTR_APP_API bool pntr_app_recording(pntr_app* app) {
    return app != NULL && app->recording != NULL;
}

PNTR_APP_API void pntr_app_record_frame(pntr_app* app) {
    #ifdef PNTR_APP_NO_GIF
        (void)app;
    #else
        if (app == NULL || app->recording == NULL || app->screen == NULL) {
            return;
        }

        pntr_app_recording_state* recording = (pntr_app_recording_state*)app->recording;
        if (recording->failed) {
            return;
        }

        // A recording has one size, so it ends when the screen changes without pntr_app_set_size().
        if (recording->frames > 0 && (app->screen->width != recording->width || app->screen->height != recording->height)) {
            pntr_app_stop_recording(app);
            return;
        }

        float frameTime = 1.0f / (float)(PNTR_APP_GIF_FPS);

        // The first frame is taken straight away, and lasts one frame of the recording.
        if (recording->frames == 0) {
            _pntr_app_recording_encode(app, recording, frameTime * 100.0f);
            return;
        }

        // After that, it's the update() nearest to when each frame is due, shown for as long as
        // it has been since the one before. One that's too soon to be given a delay waits.
        recording->due += app->deltaTime;
        recording->elapsed += app->deltaTime;
        float hundredths = recording->elapsed * 100.0f;
        if (recording->due + app->deltaTime * 0.5f < frameTime || hundredths + recording->carry < 1.99f) {
            return;
        }

        // Keep what's left over, so the frames average out to the rate asked for. Unless the
        // application stalled, where catching up would mean taking every update() for a while.
        recording->due -= frameTime;
        if (recording->due > frameTime) {
            recording->due = 0.0f;
        }

        _pntr_app_recording_encode(app, recording, hundredths);
    #endif
}

PNTR_APP_API bool pntr_app_letterbox(int screenWidth, int screenHeight, int surfaceWidth, int surfaceHeight, float* outX, float* outY, float* outWidth, float* outHeight) {
    if (screenWidth <= 0 || screenHeight <= 0 || surfaceWidth <= 0 || surfaceHeight <= 0) {
        return false;
    }

    // Scale to the full height, and fall back to the full width when that doesn't fit.
    float aspect = (float)screenWidth / (float)screenHeight;
    float height = (float)surfaceHeight;
    float width = height * aspect;
    if (width > (float)surfaceWidth) {
        width = (float)surfaceWidth;
        height = width / aspect;
    }

    // Center it in the surface.
    if (outX != NULL) {
        *outX = ((float)surfaceWidth - width) / 2.0f;
    }
    if (outY != NULL) {
        *outY = ((float)surfaceHeight - height) / 2.0f;
    }
    if (outWidth != NULL) {
        *outWidth = width;
    }
    if (outHeight != NULL) {
        *outHeight = height;
    }

    return true;
}

PNTR_APP_API bool pntr_app_unproject_mouse(int screenWidth, int screenHeight, float destX, float destY, float destWidth, float destHeight, float* x, float* y) {
    if (x == NULL || y == NULL || destWidth <= 0.0f || destHeight <= 0.0f || screenWidth <= 0 || screenHeight <= 0) {
        return false;
    }

    // Clamp into the destination, so a position on a letterbox bar maps to the nearest edge.
    float surfaceX = *x;
    float surfaceY = *y;
    if (surfaceX < destX) {
        surfaceX = destX;
    }
    else if (surfaceX > destX + destWidth) {
        surfaceX = destX + destWidth;
    }
    if (surfaceY < destY) {
        surfaceY = destY;
    }
    else if (surfaceY > destY + destHeight) {
        surfaceY = destY + destHeight;
    }

    *x = (surfaceX - destX) * (float)screenWidth / destWidth;
    *y = (surfaceY - destY) * (float)screenHeight / destHeight;

    return true;
}

PNTR_APP_API void pntr_app_set_icon(pntr_app* app, pntr_image* icon) {
    #ifdef PNTR_APP_SET_ICON
        PNTR_APP_SET_ICON(app, icon);
    #else
    (void)app;
    (void)icon;
    #endif
}

PNTR_APP_API pntr_sound* pntr_load_sound_from_memory(pntr_app* app, pntr_app_sound_type type, unsigned char* data, unsigned int dataSize) {
    if (app == NULL || data == NULL || dataSize <= 0) {
        return NULL;
    }

    #ifdef PNTR_APP_LOAD_SOUND_FROM_MEMORY
        return PNTR_APP_LOAD_SOUND_FROM_MEMORY(app, type, data, dataSize);
    #else
        (void)type;
        return NULL;
    #endif
}

PNTR_APP_API void pntr_unload_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    #ifdef PNTR_APP_UNLOAD_SOUND
        PNTR_APP_UNLOAD_SOUND(sound);
    #endif
}

PNTR_APP_API void pntr_play_sound(pntr_sound* sound, bool loop) {
    if (sound == NULL) {
        return;
    }

    #ifdef PNTR_APP_PLAY_SOUND
        PNTR_APP_PLAY_SOUND(sound, loop);
    #else
        (void)loop;
    #endif
}

PNTR_APP_API void pntr_stop_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    #ifdef PNTR_APP_STOP_SOUND
        PNTR_APP_STOP_SOUND(sound);
    #endif
}

PNTR_APP_API void pntr_set_volume(pntr_sound* sound, float volume) {
    if (sound == NULL) {
        return;
    }

    if (volume < 0.0f) {
        volume = 0.0f;
    }
    else if (volume > 1.0f) {
        volume = 1.0f;
    }

    #ifdef PNTR_APP_SET_VOLUME
        PNTR_APP_SET_VOLUME(sound, volume);
    #endif
}

PNTR_APP_API bool pntr_sound_playing(pntr_sound* sound) {
    if (sound == NULL) {
        return false;
    }

    #ifdef PNTR_APP_SOUND_PLAYING
        return PNTR_APP_SOUND_PLAYING(sound);
    #else
        return false;
    #endif
}

PNTR_APP_API bool pntr_app_manual_save_load_data(pntr_app* app, pntr_app_event* event, const char* fileName) {
    if (app == NULL || event == NULL || fileName == NULL) {
        return false;
    }

    if (event->type == PNTR_APP_EVENTTYPE_LOAD) {
        unsigned int size;

        void* data = pntr_load_file(fileName, &size);
        if (data == NULL) {
            return false;
        }

        // A corrupt or empty file isn't loaded, as the decoder would silently stop at the first
        // bad character, handing the application less than it saved.
        const char* encoded = (const char*)data;
        bool valid = size > 0;
        for (unsigned int i = 0; valid && i < size; i++) {
            char c = encoded[i];
            if (c == '=') {
                // Padding only comes at the end.
                valid = i + 2 >= size && (i + 1 == size || encoded[i + 1] == '=');
            }
            else {
                valid = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/';
            }
        }
        if (!valid) {
            pntr_app_log(PNTR_APP_LOG_ERROR, "pntr_app: The save file is corrupt");
            pntr_unload_file((unsigned char*)data);
            return false;
        }

        size_t decoded_size = b64_decoded_size((const char*)data, (size_t)size);
        unsigned char* saveData = (unsigned char*)pntr_load_memory(decoded_size + (size_t)1);
        if (saveData == NULL) {
            pntr_unload_file((unsigned char*)data);
            return false;
        }

        // Clear out the data, including the trailing byte.
        for (size_t i = 0; i <= decoded_size; i++) {
            saveData[i] = '\0';
        }


        // Decode the loaded data
        event->save = (void*)saveData;
        event->save_size = b64_decode((unsigned char*)event->save, (const char*)data, (size_t)size);

        // Callback
        pntr_app_process_event(app, event);

        // Clean up
        pntr_unload_memory(event->save);
        event->save = NULL;
        event->save_size = 0;
        pntr_unload_file((unsigned char*)data);
        return true;
    }

    if (event->type == PNTR_APP_EVENTTYPE_SAVE) {
        // Load the memory
        size_t capacity = pntr_app_save_size(app);
        event->save_size = capacity;
        event->save = pntr_load_memory(event->save_size);
        if (event->save == NULL) {
            event->save_size = 0;
            return false;
        }

        // Clear it, so that any bytes the application doesn't write aren't uninitialized heap
        // contents being encoded out to the save file.
        for (unsigned int i = 0; i < event->save_size; i++) {
            ((unsigned char*)event->save)[i] = '\0';
        }

        pntr_app_process_event(app, event);

        // The application may report fewer bytes than it was given, but never more.
        if (event->save_size > capacity) {
            event->save_size = capacity;
        }

        // Encode it. b64_encode() takes the length of the source data, not the destination.
        size_t encoded_size = b64_encoded_size(event->save_size);
        char* encoded = (char*)pntr_load_memory(encoded_size);
        if (encoded == NULL) {
            pntr_unload_memory(event->save);
            event->save = NULL;
            event->save_size = 0;
            return false;
        }

        size_t result_size = b64_encode(encoded, (const unsigned char*)event->save, (size_t)event->save_size);

        // Save
        bool saved = pntr_save_file(fileName, encoded, (unsigned int)result_size);
        if (!saved) {
            pntr_app_log(PNTR_APP_LOG_ERROR, "pntr_app: Failed to write the save file");
        }

        // Clean up
        pntr_unload_memory(event->save);
        pntr_unload_memory((void*)encoded);
        event->save = NULL;
        event->save_size = 0;
        return saved;
    }

    return false;
}

PNTR_APP_API void pntr_app_save_header_write(void* data, uint32_t length) {
    if (data == NULL) {
        return;
    }

    unsigned char* header = (unsigned char*)data;
    header[0] = 'P';
    header[1] = 'N';
    header[2] = 'T';
    header[3] = 'R';
    header[4] = (unsigned char)(length & 0xffu);
    header[5] = (unsigned char)((length >> 8) & 0xffu);
    header[6] = (unsigned char)((length >> 16) & 0xffu);
    header[7] = (unsigned char)((length >> 24) & 0xffu);
}

PNTR_APP_API bool pntr_app_save_header_read(const void* data, size_t size, size_t* length) {
    if (data == NULL || length == NULL || size < PNTR_APP_SAVE_HEADER_SIZE) {
        return false;
    }

    const unsigned char* header = (const unsigned char*)data;
    if (header[0] != 'P' || header[1] != 'N' || header[2] != 'T' || header[3] != 'R') {
        return false;
    }

    uint32_t value = (uint32_t)header[4]
        | ((uint32_t)header[5] << 8)
        | ((uint32_t)header[6] << 16)
        | ((uint32_t)header[7] << 24);

    // A length that runs past the end isn't a header we wrote.
    if ((size_t)value > size - PNTR_APP_SAVE_HEADER_SIZE) {
        return false;
    }

    *length = (size_t)value;
    return true;
}

#ifdef __cplusplus
}
#endif

#endif  // PNTR_APP_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION
