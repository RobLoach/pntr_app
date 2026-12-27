// Runs with the script in pntr_app_tcl_test.tcl, and checks what it did.
#define PNTR_APP_IMPLEMENTATION
#define PNTR_APP_TCL
#define PNTR_ENABLE_DEFAULT_FONT
#include "pntr_app.h"

#include <stdio.h> // fprintf
#include <stdlib.h> // exit
#include <string.h> // strcmp

#include "pntr_app_test_gif.h"

#define ASSERT(condition)                                                                   \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "%s:%d: assertion failed: %s\n", __FILE__, __LINE__, #condition); \
            exit(1);                                                                        \
        }                                                                                   \
    } while (0)

static int frames = 0;
static char typed[32] = {0};
static int shiftDownCount = 0;
static int shiftDownReleasedCount = 0;
static int rightClickCount = 0;
static int wheel = 0;
static int startCount = 0;
static int heldFrames = 0;
static int releasedCount = 0;
static int altHeldFrames = 0;
static int altReleasedCount = 0;
static int gamepadHeldFrames = 0;
static int dragFrames = 0;
static float dragStartX = -1.0f, dragStartY = -1.0f, dragEndX = -1.0f, dragEndY = -1.0f;
static float lastDeltaTime = 0.0f;

static char dropped[1024] = {0};
static char cheat[16] = {0};
static int cheatIndex = -1;
static bool cheatEnabled = true;
static int cheatCount = 0;
static int cheatResetCount = 0;
static int resetCount = 0;
static int savedValue = 42;
static int loadedValue = 0;

// Only the main script's results are checked, as the other scripts test the replies.
static bool checkResults = false;

// The frame update() stops the application on, set by the stopat command, or -1 for never.
static int stopAt = -1;

static bool Update(pntr_app* app, pntr_image* screen) {
    frames++;
    if (stopAt >= 0 && frames >= stopAt) {
        return false;
    }
    lastDeltaTime = pntr_app_delta_time(app);

    // Record the characters typed, uppercase while shift is held.
    bool shift = pntr_app_key_down(app, PNTR_APP_KEY_LEFT_SHIFT);
    for (int key = PNTR_APP_KEY_SPACE; key <= PNTR_APP_KEY_Z; key++) {
        if (pntr_app_key_pressed(app, (pntr_app_key)key)) {
            size_t length = strlen(typed);
            char c = (char)key;
            if (!shift && c >= 'A' && c <= 'Z') {
                c = (char)(c - 'A' + 'a');
            }
            ASSERT(length < sizeof(typed) - 1);
            typed[length] = c;
        }
    }

    if (pntr_app_key_pressed(app, PNTR_APP_KEY_DOWN) && shift) {
        shiftDownCount++;
    }
    if (pntr_app_key_released(app, PNTR_APP_KEY_DOWN) && shift) {
        shiftDownReleasedCount++;
    }
    if (pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_RIGHT)) {
        ASSERT(pntr_app_mouse_x(app) == 10.0f && pntr_app_mouse_y(app) == 5.0f);
        rightClickCount++;
    }
    wheel += pntr_app_mouse_wheel(app);
    if (pntr_app_gamepad_button_pressed(app, 1, PNTR_APP_GAMEPAD_BUTTON_START)) {
        startCount++;
    }
    if (pntr_app_key_down(app, PNTR_APP_KEY_B)) {
        heldFrames++;
    }
    if (pntr_app_key_released(app, PNTR_APP_KEY_B)) {
        releasedCount++;
    }
    if (pntr_app_key_down(app, PNTR_APP_KEY_LEFT_ALT)) {
        altHeldFrames++;
    }
    if (pntr_app_key_released(app, PNTR_APP_KEY_LEFT_ALT)) {
        altReleasedCount++;
    }
    if (pntr_app_gamepad_button_down(app, 2, PNTR_APP_GAMEPAD_BUTTON_X)) {
        gamepadHeldFrames++;
    }

    // Drag
    if (pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
        dragStartX = pntr_app_mouse_x(app);
        dragStartY = pntr_app_mouse_y(app);
    }
    if (pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
        dragFrames++;
    }
    if (pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
        dragEndX = pntr_app_mouse_x(app);
        dragEndY = pntr_app_mouse_y(app);
    }

    // Draw something to check in the screenshot.
    pntr_clear_background(screen, PNTR_BLACK);
    pntr_draw_point(screen, 0, 0, PNTR_RED);

    return true;
}

static void Event(pntr_app* app, pntr_app_event* event) {
    (void)app;
    switch (event->type) {
        case PNTR_APP_EVENTTYPE_FILE_DROPPED:
            snprintf(dropped, sizeof(dropped), "%s", event->fileDropped);
            break;
        case PNTR_APP_EVENTTYPE_CHEAT:
            snprintf(cheat, sizeof(cheat), "%s", event->cheat);
            cheatIndex = event->cheatIndex;
            cheatEnabled = event->cheatEnabled;
            cheatCount++;
            break;
        case PNTR_APP_EVENTTYPE_CHEAT_RESET:
            cheatResetCount++;
            break;
        case PNTR_APP_EVENTTYPE_RESET:
            resetCount++;
            break;
        case PNTR_APP_EVENTTYPE_SAVE:
            ASSERT(event->save_size >= sizeof(savedValue));
            memcpy(event->save, &savedValue, sizeof(savedValue));
            event->save_size = sizeof(savedValue);
            break;
        case PNTR_APP_EVENTTYPE_LOAD:
            ASSERT(event->save_size == sizeof(loadedValue));
            memcpy(&loadedValue, event->save, sizeof(loadedValue));
            break;
        default:
            break;
    }
}

/**
 * The typed text, as a command added through pntr_app_tcl().
 */
static TCL_Result get_typed(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)argv;
    (void)userdata;
    return TCL_SetResult(tcl, typed);
}

/**
 * stopat frames: has update() stop the application after that many more frames.
 */
static TCL_Result stop_at(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)userdata;
    stopAt = frames + atoi(argv[1]);
    return TCL_SetResult(tcl, "");
}

/**
 * A sound for the beep and hush commands, loaded from memory, as the platform doesn't read it.
 */
static pntr_sound* sound = NULL;

/**
 * beep ?loop?: plays the sound, looping when given an argument.
 */
static TCL_Result beep(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argv;
    (void)userdata;
    pntr_play_sound(sound, argc > 1);
    return TCL_SetResult(tcl, "");
}

/**
 * hush: stops the sound.
 */
static TCL_Result hush(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)argv;
    (void)userdata;
    pntr_stop_sound(sound);
    return TCL_SetResult(tcl, pntr_sound_playing(sound) ? "playing" : "");
}

/**
 * showmouse 0|1: shows or hides the mouse cursor, like an application would.
 */
static TCL_Result show_mouse(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)userdata;
    return TCL_SetResultInt(tcl, pntr_app_show_mouse(pntr_tcl_get(tcl)->userData, atoi(argv[1]) != 0) ? 1 : 0);
}

/**
 * gif file: what a recording has, as "width height frames hundredths", where the hundredths of
 * a second are how long it plays for.
 */
static TCL_Result gif(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)userdata;
    if (argc != 2) {
        return TCL_WrongArgs(tcl, "gif file");
    }
    unsigned int size = 0;
    unsigned char* data = pntr_load_file(argv[1], &size);
    int width, height, count, hundredths, shortest;
    pntr_color color;
    bool parsed = ParseGif(data, size, &width, &height, &count, &hundredths, &shortest, &color);
    pntr_unload_file(data);
    if (!parsed) {
        return TCL_Error(tcl, "\"%s\" isn't a GIF", argv[1]);
    }
    char result[64];
    snprintf(result, sizeof(result), "%d %d %d %d", width, height, count, hundredths);
    return TCL_SetResult(tcl, result);
}

static bool Init(pntr_app* app) {
    pntr_tcl* tcl = pntr_app_tcl(app);
    ASSERT(tcl != NULL);
    ASSERT(TCL_CreateCommand(tcl->tcl, "typed", get_typed, NULL, NULL) == TCL_OK);
    ASSERT(TCL_CreateCommand(tcl->tcl, "stopat", stop_at, NULL, NULL) == TCL_OK);
    ASSERT(TCL_CreateCommand(tcl->tcl, "beep", beep, NULL, NULL) == TCL_OK);
    ASSERT(TCL_CreateCommand(tcl->tcl, "hush", hush, NULL, NULL) == TCL_OK);
    ASSERT(TCL_CreateCommand(tcl->tcl, "showmouse", show_mouse, NULL, NULL) == TCL_OK);
    ASSERT(TCL_CreateCommand(tcl->tcl, "gif", gif, NULL, NULL) == TCL_OK);
    ASSERT(pntr_app_has_feature(app, PNTR_APP_FEATURE_CURSOR));

    // The platform takes the data, which it doesn't need to play the sound.
    unsigned char* data = (unsigned char*)pntr_load_memory(4);
    ASSERT(data != NULL);
    sound = pntr_load_sound_from_memory(app, PNTR_APP_SOUND_TYPE_WAV, data, 4);
    ASSERT(sound != NULL);
    ASSERT(pntr_app_has_feature(app, PNTR_APP_FEATURE_SOUND));
    ASSERT(pntr_app_has_feature(app, PNTR_APP_FEATURE_CLIPBOARD));
    return true;
}

static void assert_image_size(const char* fileName, int width, int height) {
    pntr_image* image = pntr_load_image(fileName);
    ASSERT(image != NULL);
    ASSERT(image->width == width && image->height == height);
    pntr_unload_image(image);
}

static void Close(pntr_app* app) {
    pntr_unload_sound(sound);
    sound = NULL;

    // Stopping partway through an input releases it.
    if (stopAt >= 0) {
        ASSERT(!pntr_app_key_down(app, PNTR_APP_KEY_A));
        ASSERT(!pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_gamepad_button_down(app, 0, PNTR_APP_GAMEPAD_BUTTON_A));
        fprintf(stderr, "pntr_app_tcl_test: Inputs released.\n");
    }

    if (!checkResults) {
        return;
    }

    // frame 3, key a, key shift+down, type "Hi 2", click, gamepad, frame, frame, hold key,
    // hold gamepad, drag, until, seconds 0.5 at 60 fps, seconds 1 at 30 fps, frame, record, record to a GIF,
    // recordstart, sound, key alt, hold key ctrl+alt, source
    ASSERT(frames == 3 + 2 + 2 + 4 * 2 + 2 + 2 + 1 + 1 + 6 + 4 + 6 + 4 + 30 + 30 + 1 + 3 + 6 + 3 + 4 + 2 + 4 + 2);
    ASSERT(strcmp(typed, "aHi 2bc") == 0); // key a, type Hi 2, keydown b, hold key c
    ASSERT(shiftDownCount == 1);
    ASSERT(shiftDownReleasedCount == 1); // Down is released while shift is still held, like a keyboard does.
    ASSERT(rightClickCount == 1);
    ASSERT(wheel == -1);
    ASSERT(startCount == 1);
    ASSERT(heldFrames == 1);
    ASSERT(releasedCount == 1);
    ASSERT(altHeldFrames == 1 + 3); // key alt, hold key ctrl+alt
    ASSERT(altReleasedCount == 2);
    ASSERT(gamepadHeldFrames == 3);
    ASSERT(dragFrames == 5);
    ASSERT(dragStartX == 0.0f && dragStartY == 0.0f);
    ASSERT(dragEndX == 20.0f && dragEndY == 10.0f);
    ASSERT(lastDeltaTime == 1.0f / 30.0f);

    // Events
    // The file is relative to the script, which is run by its full path.
    const char* file = "/tcl/some folder/file.txt";
    ASSERT(strlen(dropped) > strlen(file) && strcmp(dropped + strlen(dropped) - strlen(file), file) == 0);
    ASSERT(cheatCount == 2);
    ASSERT(strcmp(cheat, "DEF") == 0 && cheatIndex == 3 && !cheatEnabled);
    ASSERT(cheatResetCount == 1);
    ASSERT(resetCount == 1);
    ASSERT(loadedValue == savedValue);
    ASSERT(strcmp(pntr_app_clipboard(app), "hello world") == 0);

    // The random numbers follow the seed, and the script's rand() took the first one.
    prand_t expected;
    prand_init(&expected, 1234);
    prand_int(&expected, 0, 0x7FFFFF);
    ASSERT(pntr_app_random(app, 0, 1000000) == prand_int(&expected, 0, 1000000));

    // Screenshots, at the new size.
    pntr_image* screenshot = pntr_load_image("pntr_app_tcl_test.png");
    ASSERT(screenshot != NULL);
    ASSERT(screenshot->width == 32 && screenshot->height == 16);
    ASSERT(pntr_image_get_color(screenshot, 0, 0).value == PNTR_RED.value);
    pntr_unload_image(screenshot);
    assert_image_size("pntr_app_tcl_test_2x.png", 64, 32);
    assert_image_size("pntr_app_tcl_test_00.png", 32, 16);
    assert_image_size("pntr_app_tcl_test_02.png", 32, 16);

    // Drawing, which the script also checks with assert pixel.
    pntr_image* drawn = pntr_load_image("pntr_app_tcl_test_draw.png");
    ASSERT(drawn != NULL);
    ASSERT(drawn->width == 64 && drawn->height == 32);
    ASSERT(pntr_image_get_color(drawn, 3, 3).value == PNTR_GREEN.value);
    ASSERT(pntr_image_get_color(drawn, 31, 0).value == PNTR_WHITE.value);

    // The text is drawn in white.
    int textPixels = 0;
    for (int y = 4; y < 12; y++) {
        for (int x = 8; x < 20; x++) {
            if (pntr_image_get_color(drawn, x, y).value == PNTR_WHITE.value) {
                textPixels++;
            }
        }
    }
    ASSERT(textPixels > 0);
    pntr_unload_image(drawn);

    fprintf(stderr, "pntr_app_tcl_test: Tests passed.\n");
}

pntr_app Main(int argc, char* argv[]) {
    // The script's arguments aren't given to the application.
    ASSERT(argv[argc] == NULL);
    for (int i = 0; i < argc; i++) {
        ASSERT(strcmp(argv[i], "--") != 0 && strcmp(argv[i], "two words") != 0);
    }

    const char* script = "pntr_app_tcl_test.tcl";
    size_t length = (argc > 1) ? strlen(argv[1]) : 0;
    checkResults = length >= strlen(script) && strcmp(argv[1] + length - strlen(script), script) == 0;

    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_KEYBOARD));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_MOUSE));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_GAMEPAD));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_FILE_DROPPED));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_SAVE_LOAD));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_CHEAT));

    return (pntr_app) {
        .width = 64,
        .height = 32,
        .title = "pntr_app_tcl_test",
        .init = Init,
        .update = Update,
        .event = Event,
        .close = Close,
        .fps = 60,
    };
}
