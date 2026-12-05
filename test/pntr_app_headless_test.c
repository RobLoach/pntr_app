// Runs with the commands in pntr_app_headless_test.txt, and checks the input they pushed.
#define PNTR_APP_IMPLEMENTATION
#define PNTR_APP_HEADLESS
#include "pntr_app.h"

#include <stdio.h> // fprintf
#include <stdlib.h> // exit
#include <string.h> // strcmp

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
static int rightClickCount = 0;
static int wheel = 0;
static int startCount = 0;
static int heldFrames = 0;
static int releasedCount = 0;

static bool Update(pntr_app* app, pntr_image* screen) {
    frames++;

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

    // Draw something to check in the screenshot.
    pntr_clear_background(screen, PNTR_BLACK);
    pntr_draw_point(screen, 0, 0, PNTR_RED);

    return true;
}

static void Close(pntr_app* app) {
    (void)app;

    // frame 3, key a, key shift+down, text "Hi 2", click, gamepad, frame, frame, frame
    ASSERT(frames == 3 + 2 + 2 + 4 * 2 + 2 + 2 + 1 + 1 + 1);
    ASSERT(strcmp(typed, "aHi 2b") == 0);
    ASSERT(shiftDownCount == 1);
    ASSERT(rightClickCount == 1);
    ASSERT(wheel == -1);
    ASSERT(startCount == 1);
    ASSERT(heldFrames == 1);
    ASSERT(releasedCount == 1);

    // The screenshot was saved at the new size.
    pntr_image* screenshot = pntr_load_image("pntr_app_headless_test.png");
    ASSERT(screenshot != NULL);
    ASSERT(screenshot->width == 32 && screenshot->height == 16);
    pntr_color pixel = pntr_image_get_color(screenshot, 0, 0);
    ASSERT(pixel.value == PNTR_RED.value);
    pntr_unload_image(screenshot);

    fprintf(stderr, "pntr_app_headless_test: Tests passed.\n");
}

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_KEYBOARD));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_MOUSE));
    ASSERT(pntr_app_has_feature(NULL, PNTR_APP_FEATURE_GAMEPAD));

    return (pntr_app) {
        .width = 64,
        .height = 32,
        .title = "pntr_app_headless_test",
        .update = Update,
        .close = Close,
        .fps = 60,
    };
}
