#define PNTR_APP_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_APP_DISABLE_TERMBOX
#define PNTR_ENABLE_VARGS
#include "pntr_app.h"
#include "pntr_assert.h"

typedef struct AppData {
    pntr_font* font;
    float timePassed;
} AppData;

#include <stdio.h> // sprintf, fprintf
#include <stdlib.h> // exit
#include <string.h> // memcmp, strcmp

#include "pntr_app_test_gif.h"

/**
 * Check a condition, reporting which one failed and where.
 *
 * Deliberately not PNTR_ASSERT()/assert(), which compile to nothing under NDEBUG and would
 * make a Release test run pass without checking anything.
 */
#define ASSERT(condition)                                                                   \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "%s:%d: assertion failed: %s\n", __FILE__, __LINE__, #condition); \
            exit(1);                                                                        \
        }                                                                                   \
    } while (0)

// State recorded by Event() for the pntr_app_manual_save_load_data() round trip.
static int saveCount = 0;
static size_t saveSize = 0;
static int loadCount = 0;
static size_t loadSize = 0;
static int loadMismatches = 0;
static size_t saveWritten = 0; // When non-zero, Event() reports writing only this many bytes.

// State recorded by Event() for the reset and cheat events.
static int resetCount = 0;
static int cheatResetCount = 0;
static int cheatCount = 0;
static int cheatIndex = -1;
static bool cheatEnabled = false;
static const char* cheatCode = NULL;

// The byte that the save round trip expects to find at the given offset.
static unsigned char SaveByte(size_t i) {
    return (unsigned char)((i * 7u + 13u) & 0xffu);
}

void Event(pntr_app* app, pntr_app_event* event) {
    (void)app;

    switch (event->type) {
        case PNTR_APP_EVENTTYPE_SAVE: {
            // Fill the entire save buffer with a known pattern.
            unsigned char* save = (unsigned char*)event->save;
            for (size_t i = 0; i < event->save_size; i++) {
                save[i] = SaveByte(i);
            }
            saveSize = event->save_size;
            if (saveWritten != 0) {
                event->save_size = saveWritten;
            }
            saveCount++;
        }
        break;
        case PNTR_APP_EVENTTYPE_LOAD: {
            // Make sure every byte came back exactly the way it was saved.
            const unsigned char* save = (const unsigned char*)event->save;
            loadSize = event->save_size;
            loadMismatches = 0;
            for (size_t i = 0; i < event->save_size; i++) {
                if (save[i] != SaveByte(i)) {
                    loadMismatches++;
                }
            }
            loadCount++;
        }
        break;
        case PNTR_APP_EVENTTYPE_RESET:
            resetCount++;
        break;
        case PNTR_APP_EVENTTYPE_CHEAT_RESET:
            cheatResetCount++;
        break;
        case PNTR_APP_EVENTTYPE_CHEAT:
            cheatIndex = event->cheatIndex;
            cheatEnabled = event->cheatEnabled;
            cheatCode = event->cheat;
            cheatCount++;
        break;
        default:
            // The input events are asserted on through the state functions instead.
        break;
    }
}

bool Init(pntr_app* app) {
    // pntr_app_userdata
    {
        pntr_app_set_userdata(app, NULL);
        void* userData = pntr_app_userdata(app);
        ASSERT(userData == NULL);
        void* userData2 = pntr_load_memory(20);
        pntr_app_set_userdata(app, userData2);
        userData = pntr_app_userdata(app);
        ASSERT(userData == userData2);
        pntr_unload_memory(userData2);
    }

    // pntr_app_width
    {
        int width = pntr_app_width(app);
        ASSERT(width == 80);
    }

    // pntr_app_height
    {
        int height = pntr_app_height(app);
        ASSERT(height == 24);
    }

    // pntr_app_set_size
    {
        // The screen given to update() must stay valid after resizing.
        pntr_image* screen = app->screen;
        ASSERT(pntr_app_set_size(app, 50, 10));
        ASSERT(pntr_app_width(app) == 50);
        ASSERT(pntr_app_height(app) == 10);
        ASSERT(app->screen == screen);
        ASSERT(screen->width == 50);
        ASSERT(screen->height == 10);
        pntr_draw_point(screen, 49, 9, PNTR_RED);

        ASSERT(pntr_app_set_size(app, 80, 24));
        ASSERT(pntr_app_width(app) == 80);
        ASSERT(pntr_app_height(app) == 24);
    }

    // pntr_app_set_title
    {
        pntr_app_set_title(app, "Hello World!");
        const char* title = pntr_app_title(app);
        ASSERT(title[0] == 'H');
        ASSERT(title[1] == 'e');
        ASSERT(title[2] == 'l');
    }

    // pntr_app_key_pressed()
    {
        ASSERT(pntr_app_key_up(app, PNTR_APP_KEY_B));
        ASSERT(!pntr_app_key_down(app, PNTR_APP_KEY_B));
        ASSERT(!pntr_app_key_released(app, PNTR_APP_KEY_B));
        ASSERT(!pntr_app_key_pressed(app, PNTR_APP_KEY_B));

        // Force push a button.
        pntr_app_event e = {0};
        e.app = app;
        e.key = PNTR_APP_KEY_A;
        e.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
        pntr_app_process_event(app, &e);

        ASSERT(pntr_app_key_down(app, PNTR_APP_KEY_A));
        ASSERT(pntr_app_key_pressed(app, PNTR_APP_KEY_A));
    }

    // pntr_app_random_seed(), pntr_app_random_set_seed()
    {
        // Make sure resetting the random seed works.
        pntr_app_random_set_seed(app, 0);
        int random = pntr_app_random(app, 0, 100);
        ASSERT(random == 39);

        pntr_app_random_set_seed(app, 0);
        random = pntr_app_random(app, 0, 100);
        ASSERT(random == 39);

        pntr_app_random_set_seed(app, 5);
        random = pntr_app_random(app, 0, 100);
        ASSERT(random != 39);

        // The seed is the one it was given, so seeding with it again repeats the numbers.
        ASSERT(pntr_app_random_seed(app) == 5);
        pntr_app_random_set_seed(app, pntr_app_random_seed(app));
        ASSERT(pntr_app_random(app, 0, 100) == random);
    }

    // pntr_app_random(), pntr_app_random_float()
    {
        for (int i = 0; i < 1000; i++) {
            int randomValue = pntr_app_random(app, 5000, 10000);
            ASSERT(randomValue >= 5000);
            ASSERT(randomValue <= 10000);
        }
        for (int x = 0; x < 1000; x++) {
            float randomValue = pntr_app_random_float(app, 0.5f, 2.0f);
            ASSERT(randomValue >= 0.5f);
            ASSERT(randomValue <= 2.0f);
        }
    }

    // pntr_app_clipboard(), pntr_app_set_clipboard()
    {
        pntr_app_set_clipboard(app, "Hello World!", 0);
        const char* clipboard = pntr_app_clipboard(app);
        ASSERT(clipboard[0] == 'H');
        ASSERT(clipboard[1] == 'e');
        ASSERT(clipboard[2] == 'l');
        ASSERT(clipboard[3] == 'l');
        ASSERT(clipboard[4] == 'o');

        pntr_app_set_clipboard(app, "Goodbye World!", 4);
        clipboard = pntr_app_clipboard(app);
        ASSERT(clipboard[0] == 'G');
        ASSERT(clipboard[1] == 'o');
        ASSERT(clipboard[2] == 'o');
        ASSERT(clipboard[3] == 'd');
        ASSERT(clipboard[4] == '\0');
    }

    // pntr_app_option()
    {
        // The default is the first of the values.
        const char* value = pntr_app_option(app, "test_difficulty");
        ASSERT(value != NULL);
        ASSERT(strcmp(value, "normal") == 0);

        // A single value is its own default.
        value = pntr_app_option(app, "test_single");
        ASSERT(value != NULL);
        ASSERT(strcmp(value, "on") == 0);

        // An empty or missing list of values defaults to an empty string.
        value = pntr_app_option(app, "test_empty");
        ASSERT(value != NULL);
        ASSERT(value[0] == '\0');
        value = pntr_app_option(app, "test_null");
        ASSERT(value != NULL);
        ASSERT(value[0] == '\0');

        // Defaults are cached, so asking again returns the same memory.
        ASSERT(pntr_app_option(app, "test_difficulty") == pntr_app_option(app, "test_difficulty"));
        ASSERT(strcmp(pntr_app_option(app, "test_single"), "on") == 0);

        // Unknown keys, and prefixes of known keys, aren't options.
        ASSERT(pntr_app_option(app, "test_unknown") == NULL);
        ASSERT(pntr_app_option(app, "test_diff") == NULL);
        ASSERT(pntr_app_option(app, "test_difficultyy") == NULL);
        ASSERT(pntr_app_option(app, NULL) == NULL);
        ASSERT(pntr_app_option(NULL, "test_difficulty") == NULL);

        // An application without options has none to report.
        pntr_app empty = {0};
        ASSERT(pntr_app_option(&empty, "test_difficulty") == NULL);
    }

    // pntr_app_option_int(), pntr_app_option_float(), pntr_app_option_bool()
    {
        ASSERT(pntr_app_option_int(app, "test_int") == 3);
        ASSERT(pntr_app_option_int(app, "test_int_negative") == -12);
        ASSERT(pntr_app_option_int(app, "test_float") == 0);
        ASSERT(pntr_app_option_int(app, "test_difficulty") == 0);
        ASSERT(pntr_app_option_int(app, "test_unknown") == 0);
        ASSERT(pntr_app_option_int(NULL, "test_int") == 0);

        ASSERT(pntr_app_option_float(app, "test_float") > 0.499f);
        ASSERT(pntr_app_option_float(app, "test_float") < 0.501f);
        ASSERT(pntr_app_option_float(app, "test_float_negative") < -2.249f);
        ASSERT(pntr_app_option_float(app, "test_float_negative") > -2.251f);
        ASSERT(pntr_app_option_float(app, "test_int") == 3.0f);
        ASSERT(pntr_app_option_float(app, "test_unknown") == 0.0f);

        ASSERT(pntr_app_option_bool(app, "test_bool") == true);
        ASSERT(pntr_app_option_bool(app, "test_bool_upper") == true);
        ASSERT(pntr_app_option_bool(app, "test_bool_disabled") == false);
        ASSERT(pntr_app_option_bool(app, "test_single") == true);
        ASSERT(pntr_app_option_bool(app, "test_difficulty") == false);
        ASSERT(pntr_app_option_bool(app, "test_empty") == false);
        ASSERT(pntr_app_option_bool(app, "test_unknown") == false);
    }

    // pntr_app_mouse_x(), pntr_app_mouse_y(), pntr_app_mouse_delta_x(), pntr_app_mouse_delta_y()
    {
        pntr_app_event e = {0};
        e.app = app;
        e.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;

        // The mouse starts at the origin, having never moved.
        ASSERT(pntr_app_mouse_x(app) == 0.0f);
        ASSERT(pntr_app_mouse_y(app) == 0.0f);
        ASSERT(pntr_app_mouse_delta_x(app) == 0.0f);
        ASSERT(pntr_app_mouse_delta_y(app) == 0.0f);

        // Leaving the deltas at zero reports an absolute position, so the delta is calculated.
        e.mouseX = 10.0f;
        e.mouseY = 12.0f;
        e.mouseDeltaX = 0.0f;
        e.mouseDeltaY = 0.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == 10.0f);
        ASSERT(pntr_app_mouse_y(app) == 12.0f);
        ASSERT(pntr_app_mouse_delta_x(app) == 10.0f);
        ASSERT(pntr_app_mouse_delta_y(app) == 12.0f);

        // The calculated delta is written back into the event.
        ASSERT(e.mouseDeltaX == 10.0f);
        ASSERT(e.mouseDeltaY == 12.0f);

        // A new frame clears the delta, but keeps the position.
        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_delta_x(app) == 0.0f);
        ASSERT(pntr_app_mouse_delta_y(app) == 0.0f);
        ASSERT(pntr_app_mouse_x(app) == 10.0f);
        ASSERT(pntr_app_mouse_y(app) == 12.0f);

        // Another absolute position gets its delta from the previous position.
        e.mouseX = 15.0f;
        e.mouseY = 10.0f;
        e.mouseDeltaX = 0.0f;
        e.mouseDeltaY = 0.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == 15.0f);
        ASSERT(pntr_app_mouse_y(app) == 10.0f);
        ASSERT(pntr_app_mouse_delta_x(app) == 5.0f);
        ASSERT(pntr_app_mouse_delta_y(app) == -2.0f);

        // An absolute position that didn't change isn't a move, so it's dropped.
        pntr_app_pre_events(app);
        e.mouseDeltaX = 0.0f;
        e.mouseDeltaY = 0.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == 15.0f);
        ASSERT(pntr_app_mouse_y(app) == 10.0f);
        ASSERT(pntr_app_mouse_delta_x(app) == 0.0f);
        ASSERT(pntr_app_mouse_delta_y(app) == 0.0f);

        // Passing in a delta reports relative movement, where the position accumulates.
        pntr_app_pre_events(app);
        e.mouseX = 0.0f;
        e.mouseY = 0.0f;
        e.mouseDeltaX = -5.0f;
        e.mouseDeltaY = 3.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == 10.0f);
        ASSERT(pntr_app_mouse_y(app) == 13.0f);
        ASSERT(pntr_app_mouse_delta_x(app) == -5.0f);
        ASSERT(pntr_app_mouse_delta_y(app) == 3.0f);

        // Relative movement is clamped to the top left of the screen.
        pntr_app_pre_events(app);
        e.mouseDeltaX = -1000.0f;
        e.mouseDeltaY = -1000.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == 0.0f);
        ASSERT(pntr_app_mouse_y(app) == 0.0f);

        // Relative movement is clamped to the bottom right of the screen. The last valid pixel
        // is width - 1, so that pntr_image_get_color() stays inside the screen.
        pntr_app_pre_events(app);
        e.mouseDeltaX = 1000.0f;
        e.mouseDeltaY = 1000.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == (float)(pntr_app_width(app) - 1));
        ASSERT(pntr_app_mouse_y(app) == (float)(pntr_app_height(app) - 1));

        // It stays inside a screen that shrinks.
        int width = pntr_app_width(app);
        int height = pntr_app_height(app);
        ASSERT(pntr_app_set_size(app, 20, 10));
        ASSERT(pntr_app_mouse_x(app) == 19.0f);
        ASSERT(pntr_app_mouse_y(app) == 9.0f);
        ASSERT(pntr_app_set_size(app, width, height));

        // Absolute positions are clamped the same way.
        pntr_app_pre_events(app);
        e.mouseX = -50.0f;
        e.mouseY = -50.0f;
        e.mouseDeltaX = 0.0f;
        e.mouseDeltaY = 0.0f;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_x(app) == 0.0f);
        ASSERT(pntr_app_mouse_y(app) == 0.0f);

        pntr_app_pre_events(app);
    }

    // pntr_app_mouse_wheel()
    {
        pntr_app_event e = {0};
        e.app = app;
        e.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;

        ASSERT(pntr_app_mouse_wheel(app) == 0);

        // Scroll up.
        e.mouseWheel = 1;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_wheel(app) == 1);

        // The wheel event is handed the current mouse position.
        ASSERT(e.mouseX == pntr_app_mouse_x(app));
        ASSERT(e.mouseY == pntr_app_mouse_y(app));

        // The wheel only lasts for the frame it was scrolled in.
        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_wheel(app) == 0);

        // Scroll down.
        e.mouseWheel = -1;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_wheel(app) == -1);

        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_wheel(app) == 0);
        // Scrolling only horizontally isn't a vertical scroll.
        e.mouseWheel = 0;
        e.mouseWheelX = 1;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_wheel(app) == 0);
        ASSERT(pntr_app_mouse_wheel_x(app) == 1);

        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_wheel_x(app) == 0);

        // A horizontal scroll doesn't wipe a vertical scroll in the same frame.
        e.mouseWheel = 1;
        e.mouseWheelX = 0;
        pntr_app_process_event(app, &e);
        e.mouseWheel = 0;
        e.mouseWheelX = -1;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_wheel(app) == 1);
        ASSERT(pntr_app_mouse_wheel_x(app) == -1);

        // Both reset after the frame.
        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_wheel(app) == 0);
        ASSERT(pntr_app_mouse_wheel_x(app) == 0);

        // Multiple scrolls in the same frame accumulate.
        e.mouseWheel = 1;
        e.mouseWheelX = 0;
        pntr_app_process_event(app, &e);
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_wheel(app) == 2);
        ASSERT(pntr_app_mouse_wheel_x(app) == 0);

        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_wheel(app) == 0);
    }

    // pntr_app_mouse_button_pressed(), pntr_app_mouse_button_down(), pntr_app_mouse_button_released(), pntr_app_mouse_button_up()
    {
        pntr_app_event e = {0};
        e.app = app;
        e.mouseButton = PNTR_APP_MOUSE_BUTTON_LEFT;

        // Nothing is held down to begin with.
        ASSERT(pntr_app_mouse_button_up(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_LEFT));

        // Force push a mouse button.
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_up(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_LEFT));

        // The button event is handed the current mouse position.
        ASSERT(e.mouseX == pntr_app_mouse_x(app));
        ASSERT(e.mouseY == pntr_app_mouse_y(app));

        // The other buttons are unaffected.
        ASSERT(!pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        ASSERT(pntr_app_mouse_button_up(app, PNTR_APP_MOUSE_BUTTON_RIGHT));

        // Holding the button across a frame is still down, but no longer pressed.
        pntr_app_pre_events(app);
        ASSERT(pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_LEFT));

        // Let the button go.
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(pntr_app_mouse_button_up(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(!pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT));

        // The release only lasts for the frame it happened in.
        pntr_app_pre_events(app);
        ASSERT(!pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_LEFT));
        ASSERT(pntr_app_mouse_button_up(app, PNTR_APP_MOUSE_BUTTON_LEFT));
    }

    // pntr_app_gamepad_button_pressed(), pntr_app_gamepad_button_down(), pntr_app_gamepad_button_released()
    {
        pntr_app_event e = {0};
        e.app = app;
        e.gamepad = 2;
        e.gamepadButton = PNTR_APP_GAMEPAD_BUTTON_A;

        // No gamepad is holding anything down to begin with.
        ASSERT(!pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_released(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));

        // Force push a button on the third gamepad.
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_gamepad_button_down(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(pntr_app_gamepad_button_pressed(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_released(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));

        // A gamepad of -1 sweeps across every gamepad.
        ASSERT(pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));

        // The other gamepads and the other buttons are unaffected.
        ASSERT(!pntr_app_gamepad_button_down(app, 0, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_pressed(app, 0, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_down(app, 2, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(!pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_B));

        // An out of range gamepad is never down.
        ASSERT(!pntr_app_gamepad_button_down(app, PNTR_APP_MAX_GAMEPADS, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_pressed(app, PNTR_APP_MAX_GAMEPADS, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_released(app, PNTR_APP_MAX_GAMEPADS, PNTR_APP_GAMEPAD_BUTTON_A));

        // Holding the button across a frame is still down, but no longer pressed.
        pntr_app_pre_events(app);
        ASSERT(pntr_app_gamepad_button_down(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_pressed(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));

        // Let the button go.
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, &e);
        ASSERT(!pntr_app_gamepad_button_down(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(pntr_app_gamepad_button_released(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(pntr_app_gamepad_button_released(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));

        // The release only lasts for the frame it happened in.
        pntr_app_pre_events(app);
        ASSERT(!pntr_app_gamepad_button_released(app, 2, PNTR_APP_GAMEPAD_BUTTON_A));
        ASSERT(!pntr_app_gamepad_button_released(app, -1, PNTR_APP_GAMEPAD_BUTTON_A));
    }

    // Quick taps: a press and release between two updates are both reported.
    {
        pntr_app_event e = {0};
        e.app = app;
        pntr_app_pre_events(app);

        // Key down and back up within one frame.
        e.key = PNTR_APP_KEY_C;
        e.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
        pntr_app_process_event(app, &e);
        e.type = PNTR_APP_EVENTTYPE_KEY_UP;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_key_pressed(app, PNTR_APP_KEY_C));
        ASSERT(pntr_app_key_released(app, PNTR_APP_KEY_C));
        ASSERT(!pntr_app_key_down(app, PNTR_APP_KEY_C));
        ASSERT(pntr_app_key_up(app, PNTR_APP_KEY_C));

        // The next frame clears both.
        pntr_app_pre_events(app);
        ASSERT(!pntr_app_key_pressed(app, PNTR_APP_KEY_C));
        ASSERT(!pntr_app_key_released(app, PNTR_APP_KEY_C));
        ASSERT(!pntr_app_key_down(app, PNTR_APP_KEY_C));

        // A normal press across frames still works, and a key repeat doesn't press it again.
        e.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_key_pressed(app, PNTR_APP_KEY_C));
        ASSERT(!pntr_app_key_released(app, PNTR_APP_KEY_C));
        pntr_app_pre_events(app);
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_key_down(app, PNTR_APP_KEY_C));
        ASSERT(!pntr_app_key_pressed(app, PNTR_APP_KEY_C));
        pntr_app_pre_events(app);
        e.type = PNTR_APP_EVENTTYPE_KEY_UP;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_key_released(app, PNTR_APP_KEY_C));
        ASSERT(!pntr_app_key_pressed(app, PNTR_APP_KEY_C));

        // An up for a key that isn't down isn't a release.
        pntr_app_pre_events(app);
        pntr_app_process_event(app, &e);
        ASSERT(!pntr_app_key_released(app, PNTR_APP_KEY_C));

        // Mouse button down and back up within one frame.
        e.mouseButton = PNTR_APP_MOUSE_BUTTON_RIGHT;
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN;
        pntr_app_process_event(app, &e);
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        ASSERT(pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        ASSERT(!pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        pntr_app_pre_events(app);
        ASSERT(!pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        ASSERT(!pntr_app_mouse_button_released(app, PNTR_APP_MOUSE_BUTTON_RIGHT));

        // A repeated mouse button down doesn't press it again.
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN;
        pntr_app_process_event(app, &e);
        pntr_app_pre_events(app);
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        ASSERT(!pntr_app_mouse_button_pressed(app, PNTR_APP_MOUSE_BUTTON_RIGHT));
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
        pntr_app_process_event(app, &e);
        pntr_app_pre_events(app);

        // Gamepad button down and back up within one frame.
        e.gamepad = 1;
        e.gamepadButton = PNTR_APP_GAMEPAD_BUTTON_B;
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
        pntr_app_process_event(app, &e);
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_gamepad_button_pressed(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(pntr_app_gamepad_button_released(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(pntr_app_gamepad_button_released(app, -1, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(!pntr_app_gamepad_button_down(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));
        pntr_app_pre_events(app);
        ASSERT(!pntr_app_gamepad_button_pressed(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(!pntr_app_gamepad_button_released(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));

        // A repeated gamepad button down doesn't press it again.
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
        pntr_app_process_event(app, &e);
        pntr_app_pre_events(app);
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_gamepad_button_down(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));
        ASSERT(!pntr_app_gamepad_button_pressed(app, 1, PNTR_APP_GAMEPAD_BUTTON_B));
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, &e);
        pntr_app_pre_events(app);
    }

    // pntr_app_process_event() input bounds checking
    {
        pntr_app_event e = {0};
        e.app = app;

        // Keys outside of the key range are dropped before they index the key state.
        pntr_app_pre_events(app);
        ASSERT(!app->keysChanged);
        e.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
        e.key = PNTR_APP_KEY_INVALID;
        pntr_app_process_event(app, &e);
        e.key = (pntr_app_key)((int)PNTR_APP_KEY_FIRST - 1);
        pntr_app_process_event(app, &e);
        e.key = PNTR_APP_KEY_LAST;
        pntr_app_process_event(app, &e);
        e.key = (pntr_app_key)((int)PNTR_APP_KEY_LAST + 1000);
        pntr_app_process_event(app, &e);
        e.type = PNTR_APP_EVENTTYPE_KEY_UP;
        e.key = PNTR_APP_KEY_LAST;
        pntr_app_process_event(app, &e);
        ASSERT(!app->keysChanged);

        // A key at either end of the valid range still gets through.
        e.type = PNTR_APP_EVENTTYPE_KEY_DOWN;
        e.key = PNTR_APP_KEY_FIRST;
        pntr_app_process_event(app, &e);
        e.key = (pntr_app_key)((int)PNTR_APP_KEY_LAST - 1);
        pntr_app_process_event(app, &e);
        ASSERT(app->keysChanged);
        ASSERT(pntr_app_key_down(app, PNTR_APP_KEY_FIRST));
        ASSERT(pntr_app_key_down(app, PNTR_APP_KEY_MENU));

        // Mouse buttons outside of the button range are dropped.
        pntr_app_pre_events(app);
        ASSERT(!app->mouseButtonsChanged);
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN;
        e.mouseButton = PNTR_APP_MOUSE_BUTTON_UNKNOWN;
        pntr_app_process_event(app, &e);
        e.mouseButton = PNTR_APP_MOUSE_BUTTON_LAST;
        pntr_app_process_event(app, &e);
        e.mouseButton = (pntr_app_mouse_button)((int)PNTR_APP_MOUSE_BUTTON_LAST + 500);
        pntr_app_process_event(app, &e);
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
        e.mouseButton = PNTR_APP_MOUSE_BUTTON_LAST;
        pntr_app_process_event(app, &e);
        ASSERT(!app->mouseButtonsChanged);

        // The last valid mouse button still gets through.
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN;
        e.mouseButton = (pntr_app_mouse_button)((int)PNTR_APP_MOUSE_BUTTON_LAST - 1);
        pntr_app_process_event(app, &e);
        ASSERT(app->mouseButtonsChanged);
        ASSERT(pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_X2));
        e.type = PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_mouse_button_up(app, PNTR_APP_MOUSE_BUTTON_X2));

        // Gamepads outside of the gamepad range are dropped. A gamepad of -1 only means
        // "any gamepad" when querying the state, never when reporting an event.
        pntr_app_pre_events(app);
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN;
        e.gamepadButton = PNTR_APP_GAMEPAD_BUTTON_START;
        e.gamepad = -1;
        pntr_app_process_event(app, &e);
        e.gamepad = PNTR_APP_MAX_GAMEPADS;
        pntr_app_process_event(app, &e);
        e.gamepad = PNTR_APP_MAX_GAMEPADS + 100;
        pntr_app_process_event(app, &e);
        ASSERT(!pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_START));
        ASSERT(!pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_START));

        // Gamepad buttons outside of the button range are dropped, as they're a bit shift.
        e.gamepad = 0;
        e.gamepadButton = PNTR_APP_GAMEPAD_BUTTON_UNKNOWN;
        pntr_app_process_event(app, &e);
        e.gamepadButton = PNTR_APP_GAMEPAD_BUTTON_LAST;
        pntr_app_process_event(app, &e);
        e.gamepadButton = (pntr_app_gamepad_button)((int)PNTR_APP_GAMEPAD_BUTTON_LAST + 100);
        pntr_app_process_event(app, &e);
        ASSERT(!pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_UNKNOWN));
        ASSERT(!pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_LAST));
        ASSERT(app->gamepadButtonState[0] == 0);

        // A valid gamepad event still gets through.
        e.gamepadButton = PNTR_APP_GAMEPAD_BUTTON_START;
        pntr_app_process_event(app, &e);
        ASSERT(pntr_app_gamepad_button_down(app, 0, PNTR_APP_GAMEPAD_BUTTON_START));
        e.type = PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
        pntr_app_process_event(app, &e);
        ASSERT(!pntr_app_gamepad_button_down(app, 0, PNTR_APP_GAMEPAD_BUTTON_START));

        pntr_app_pre_events(app);
    }

    // PNTR_APP_EVENTTYPE_RESET, PNTR_APP_EVENTTYPE_CHEAT_RESET and PNTR_APP_EVENTTYPE_CHEAT
    {
        pntr_app_event e = {0};

        e.type = PNTR_APP_EVENTTYPE_RESET;
        pntr_app_process_event(app, &e);
        ASSERT(resetCount == 1);

        e.type = PNTR_APP_EVENTTYPE_CHEAT_RESET;
        pntr_app_process_event(app, &e);
        ASSERT(cheatResetCount == 1);

        // The cheat index and enabled state reach the application untouched.
        e.type = PNTR_APP_EVENTTYPE_CHEAT;
        e.cheat = "ABCD-1234";
        e.cheatIndex = 3;
        e.cheatEnabled = true;
        pntr_app_process_event(app, &e);
        ASSERT(cheatCount == 1);
        ASSERT(cheatIndex == 3);
        ASSERT(cheatEnabled);
        ASSERT(cheatCode != NULL && strcmp(cheatCode, "ABCD-1234") == 0);

        // Disabling a cheat is passed through too.
        e.cheatEnabled = false;
        pntr_app_process_event(app, &e);
        ASSERT(cheatCount == 2);
        ASSERT(cheatIndex == 3);
        ASSERT(!cheatEnabled);
    }

    // pntr_app_get_file_sound_type()
    {
        ASSERT(pntr_app_get_file_sound_type("sound.wav") == PNTR_APP_SOUND_TYPE_WAV);
        ASSERT(pntr_app_get_file_sound_type("SOUND.WAV") == PNTR_APP_SOUND_TYPE_WAV);
        ASSERT(pntr_app_get_file_sound_type("resources/some.dir/sound.wav") == PNTR_APP_SOUND_TYPE_WAV);
        ASSERT(pntr_app_get_file_sound_type("sound.ogg") == PNTR_APP_SOUND_TYPE_OGG);
        ASSERT(pntr_app_get_file_sound_type("SOUND.OGG") == PNTR_APP_SOUND_TYPE_OGG);
        ASSERT(pntr_app_get_file_sound_type("sound.mp3") == PNTR_APP_SOUND_TYPE_UNKNOWN);
        ASSERT(pntr_app_get_file_sound_type("sound") == PNTR_APP_SOUND_TYPE_UNKNOWN);
        ASSERT(pntr_app_get_file_sound_type("") == PNTR_APP_SOUND_TYPE_UNKNOWN);
    }

    // pntr_load_sound(), pntr_load_sound_from_memory(), pntr_sound_playing()
    {
        // An unsupported extension is refused before the file is ever read.
        ASSERT(pntr_load_sound(app, "sound.mp3") == NULL);

        // A supported extension that isn't on disk fails too.
        ASSERT(pntr_load_sound(app, "this-file-does-not-exist.wav") == NULL);

        // Loading from memory needs actual data.
        unsigned char soundData[4] = {1, 2, 3, 4};
        ASSERT(pntr_load_sound_from_memory(app, PNTR_APP_SOUND_TYPE_WAV, NULL, 4) == NULL);
        ASSERT(pntr_load_sound_from_memory(app, PNTR_APP_SOUND_TYPE_WAV, soundData, 0) == NULL);

        // Sounds are loaded for an application.
        ASSERT(pntr_load_sound(NULL, "sound.wav") == NULL);
        ASSERT(pntr_load_sound_from_memory(NULL, PNTR_APP_SOUND_TYPE_WAV, soundData, 4) == NULL);

        #ifndef PNTR_APP_LOAD_SOUND_FROM_MEMORY
            // This platform has no sound device, so there's nothing to load the sound onto.
            ASSERT(pntr_load_sound_from_memory(app, PNTR_APP_SOUND_TYPE_WAV, soundData, 4) == NULL);
        #endif

        // Every sound function tolerates a NULL sound.
        ASSERT(!pntr_sound_playing(NULL));
        pntr_play_sound(NULL, true);
        pntr_stop_sound(NULL);
        pntr_unload_sound(NULL);
        ASSERT(!pntr_sound_playing(NULL));
    }

    // pntr_set_volume()
    {
        // A NULL sound returns before the volume is clamped.
        pntr_set_volume(NULL, 2.0f);

        #ifndef PNTR_APP_SET_VOLUME
            // This platform defines no PNTR_APP_SET_VOLUME, so the clamp is only reachable as
            // a no-op. Walk both sides of it to show that the handle is never written through.
            int notASound = 1234;
            pntr_sound* sound = (pntr_sound*)&notASound;
            pntr_set_volume(sound, -100.0f);
            pntr_set_volume(sound, 0.0f);
            pntr_set_volume(sound, 0.5f);
            pntr_set_volume(sound, 1.0f);
            pntr_set_volume(sound, 100.0f);
            ASSERT(notASound == 1234);
        #endif
    }

    // pntr_app_key_from_name()
    {
        ASSERT(pntr_app_key_from_name("a") == PNTR_APP_KEY_A);
        ASSERT(pntr_app_key_from_name("A") == PNTR_APP_KEY_A);
        ASSERT(pntr_app_key_from_name("5") == PNTR_APP_KEY_5);
        ASSERT(pntr_app_key_from_name("/") == PNTR_APP_KEY_SLASH);
        ASSERT(pntr_app_key_from_name(" ") == PNTR_APP_KEY_SPACE);
        ASSERT(pntr_app_key_from_name("space") == PNTR_APP_KEY_SPACE);
        ASSERT(pntr_app_key_from_name("SPACE") == PNTR_APP_KEY_SPACE);
        ASSERT(pntr_app_key_from_name("Esc") == PNTR_APP_KEY_ESCAPE);
        ASSERT(pntr_app_key_from_name("rshift") == PNTR_APP_KEY_RIGHT_SHIFT);
        ASSERT(pntr_app_key_from_name("f1") == PNTR_APP_KEY_F1);
        ASSERT(pntr_app_key_from_name("F12") == PNTR_APP_KEY_F12);
        ASSERT(pntr_app_key_from_name("f25") == PNTR_APP_KEY_F25);
        ASSERT(pntr_app_key_from_name("f") == PNTR_APP_KEY_F);
        ASSERT(pntr_app_key_from_name("f0") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name("f26") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name("f1x") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name("f123") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name("!") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name("bogus") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name("") == PNTR_APP_KEY_INVALID);
        ASSERT(pntr_app_key_from_name(NULL) == PNTR_APP_KEY_INVALID);
    }

    // pntr_app_gamepad_button_from_name()
    {
        ASSERT(pntr_app_gamepad_button_from_name("a") == PNTR_APP_GAMEPAD_BUTTON_A);
        ASSERT(pntr_app_gamepad_button_from_name("Start") == PNTR_APP_GAMEPAD_BUTTON_START);
        ASSERT(pntr_app_gamepad_button_from_name("LB") == PNTR_APP_GAMEPAD_BUTTON_LEFT_SHOULDER);
        ASSERT(pntr_app_gamepad_button_from_name("r3") == PNTR_APP_GAMEPAD_BUTTON_RIGHT_THUMB);
        ASSERT(pntr_app_gamepad_button_from_name("bogus") == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN);
        ASSERT(pntr_app_gamepad_button_from_name(NULL) == PNTR_APP_GAMEPAD_BUTTON_UNKNOWN);
    }

    // pntr_app_mouse_button_from_name()
    {
        ASSERT(pntr_app_mouse_button_from_name("left") == PNTR_APP_MOUSE_BUTTON_LEFT);
        ASSERT(pntr_app_mouse_button_from_name("Right") == PNTR_APP_MOUSE_BUTTON_RIGHT);
        ASSERT(pntr_app_mouse_button_from_name("x2") == PNTR_APP_MOUSE_BUTTON_X2);
        ASSERT(pntr_app_mouse_button_from_name("bogus") == PNTR_APP_MOUSE_BUTTON_UNKNOWN);
        ASSERT(pntr_app_mouse_button_from_name(NULL) == PNTR_APP_MOUSE_BUTTON_UNKNOWN);
    }

    // pntr_app_key_name(), pntr_app_gamepad_button_name(), and pntr_app_mouse_button_name()
    {
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_A), "a") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_BACKSLASH), "\\") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_SPACE), "space") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_ESCAPE), "escape") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_LEFT_CONTROL), "ctrl") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_F25), "f25") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_INVALID), "") == 0);
        ASSERT(strcmp(pntr_app_key_name(PNTR_APP_KEY_KP_0), "") == 0);
        ASSERT(strcmp(pntr_app_gamepad_button_name(PNTR_APP_GAMEPAD_BUTTON_LEFT_SHOULDER), "lb") == 0);
        ASSERT(strcmp(pntr_app_gamepad_button_name(PNTR_APP_GAMEPAD_BUTTON_UNKNOWN), "") == 0);
        ASSERT(strcmp(pntr_app_mouse_button_name(PNTR_APP_MOUSE_BUTTON_X1), "x1") == 0);
        ASSERT(strcmp(pntr_app_mouse_button_name(PNTR_APP_MOUSE_BUTTON_UNKNOWN), "") == 0);

        // Each name finds the same key.
        int named = 0;
        for (int key = PNTR_APP_KEY_FIRST; key <= PNTR_APP_KEY_MENU; key++) {
            const char* name = pntr_app_key_name((pntr_app_key)key);
            if (name[0] != '\0') {
                ASSERT(pntr_app_key_from_name(name) == (pntr_app_key)key);
                named++;
            }
        }
        ASSERT(named == 26 + 10 + 11 + 25 + 24);
    }

    // pntr_app_manual_save_load_data()
    {
        const char* saveFileName = "pntr_app_test.save";

        pntr_app_event e = {0};
        e.app = app;

        // Saving asks the event callback to fill the save buffer, then base64 encodes it.
        saveCount = 0;
        loadCount = 0;
        e.type = PNTR_APP_EVENTTYPE_SAVE;
        ASSERT(pntr_app_manual_save_load_data(app, &e, saveFileName));
        ASSERT(saveCount == 1);
        ASSERT(saveSize == (size_t)PNTR_APP_SAVE_SIZE);

        // Loading decodes the file and hands the exact same bytes back to the callback.
        e.type = PNTR_APP_EVENTTYPE_LOAD;
        e.save = NULL;
        e.save_size = 0;
        ASSERT(pntr_app_manual_save_load_data(app, &e, saveFileName));
        ASSERT(loadCount == 1);
        ASSERT(loadSize == (size_t)PNTR_APP_SAVE_SIZE);
        ASSERT(loadMismatches == 0);

        // The save buffer is released by the time the call returns.
        ASSERT(e.save == NULL);
        ASSERT(e.save_size == 0);

        // Loading a file that isn't there leaves the callback alone.
        ASSERT(remove(saveFileName) == 0);
        ASSERT(!pntr_app_manual_save_load_data(app, &e, saveFileName));
        ASSERT(loadCount == 1);

        // Corrupt or empty files aren't handed to the callback.
        const char* corrupt[] = {"", "!!!! not base64", "AAAA!AAA", "AA=A", "A=B="};
        for (size_t i = 0; i < sizeof(corrupt) / sizeof(corrupt[0]); i++) {
            ASSERT(pntr_save_file(saveFileName, corrupt[i], (unsigned int)strlen(corrupt[i])));
            ASSERT(!pntr_app_manual_save_load_data(app, &e, saveFileName));
            ASSERT(loadCount == 1);
        }
        ASSERT(remove(saveFileName) == 0);

        // Saving somewhere that can't be written reports the failure.
        e.type = PNTR_APP_EVENTTYPE_SAVE;
        ASSERT(!pntr_app_manual_save_load_data(app, &e, "pntr_app_test_missing_folder/pntr_app_test.save"));
        ASSERT(saveCount == 2);
        ASSERT(!pntr_app_manual_save_load_data(NULL, &e, saveFileName));
        ASSERT(!pntr_app_manual_save_load_data(app, &e, NULL));

        // pntr_app_set_save_size(): a bigger buffer, of which only part is written.
        ASSERT(pntr_app_save_size(NULL) == (size_t)PNTR_APP_SAVE_SIZE);
        ASSERT(pntr_app_save_size(app) == (size_t)PNTR_APP_SAVE_SIZE);
        pntr_app_set_save_size(app, 10000);
        ASSERT(pntr_app_save_size(app) == 10000);

        saveWritten = 123;
        e.type = PNTR_APP_EVENTTYPE_SAVE;
        pntr_app_manual_save_load_data(app, &e, saveFileName);
        ASSERT(saveCount == 3);
        ASSERT(saveSize == 10000);

        // Only the bytes that were written come back.
        e.type = PNTR_APP_EVENTTYPE_LOAD;
        pntr_app_manual_save_load_data(app, &e, saveFileName);
        ASSERT(loadCount == 2);
        ASSERT(loadSize == 123);
        ASSERT(loadMismatches == 0);
        ASSERT(remove(saveFileName) == 0);

        // Reporting more than the buffer holds is clamped to the buffer.
        saveWritten = 20000;
        e.type = PNTR_APP_EVENTTYPE_SAVE;
        pntr_app_manual_save_load_data(app, &e, saveFileName);
        e.type = PNTR_APP_EVENTTYPE_LOAD;
        pntr_app_manual_save_load_data(app, &e, saveFileName);
        ASSERT(loadSize == 10000);
        ASSERT(loadMismatches == 0);
        ASSERT(remove(saveFileName) == 0);

        saveWritten = 0;
        pntr_app_set_save_size(app, 0);
        ASSERT(pntr_app_save_size(app) == (size_t)PNTR_APP_SAVE_SIZE);
    }

    // pntr_app_save_header_write(), pntr_app_save_header_read()
    {
        unsigned char state[PNTR_APP_SAVE_HEADER_SIZE + 16] = {0};
        size_t length = 0;

        // The magic, then the length as little-endian, regardless of the host.
        pntr_app_save_header_write(state, 0x01020304u);
        ASSERT(state[0] == 'P' && state[1] == 'N' && state[2] == 'T' && state[3] == 'R');
        ASSERT(state[4] == 0x04 && state[5] == 0x03 && state[6] == 0x02 && state[7] == 0x01);

        // A length past the end of the state isn't a valid header.
        ASSERT(!pntr_app_save_header_read(state, sizeof(state), &length));

        // Round trip, including the full and empty payloads.
        pntr_app_save_header_write(state, 5);
        ASSERT(pntr_app_save_header_read(state, sizeof(state), &length));
        ASSERT(length == 5);
        pntr_app_save_header_write(state, 16);
        ASSERT(pntr_app_save_header_read(state, sizeof(state), &length));
        ASSERT(length == 16);
        ASSERT(!pntr_app_save_header_read(state, sizeof(state) - 1, &length));
        pntr_app_save_header_write(state, 0);
        ASSERT(pntr_app_save_header_read(state, PNTR_APP_SAVE_HEADER_SIZE, &length));
        ASSERT(length == 0);

        // Legacy states without the magic, and states too short to hold a header.
        length = 99;
        state[0] = 'X';
        ASSERT(!pntr_app_save_header_read(state, sizeof(state), &length));
        ASSERT(length == 99);
        pntr_app_save_header_write(state, 0);
        ASSERT(!pntr_app_save_header_read(state, PNTR_APP_SAVE_HEADER_SIZE - 1, &length));
        ASSERT(!pntr_app_save_header_read(NULL, sizeof(state), &length));
        ASSERT(!pntr_app_save_header_read(state, sizeof(state), NULL));
    }

    // pntr_app_update_fps(), pntr_app_fps()
    {
        // The FPS counter only depends on deltaTime, so it can be stepped by hand.
        app->deltaTime = 0.25f;
        app->fpsTimer = 0.0f;
        app->fpsFrameCount = 0;
        app->actualFPS = 0;

        // A second hasn't passed yet, so there's no count to report.
        for (int i = 0; i < 3; i++) {
            pntr_app_update_fps(app);
            ASSERT(pntr_app_fps(app) == 0);
        }

        // The fourth quarter second frame completes the second.
        pntr_app_update_fps(app);
        ASSERT(pntr_app_fps(app) == 4);

        // The timer rolls over, so the next second is counted from scratch.
        for (int i = 0; i < 3; i++) {
            pntr_app_update_fps(app);
            ASSERT(pntr_app_fps(app) == 4);
        }
        pntr_app_update_fps(app);
        ASSERT(pntr_app_fps(app) == 4);

        // Put the counter back the way it was found.
        app->deltaTime = 0.0f;
        app->fpsTimer = 0.0f;
        app->fpsFrameCount = 0;
        app->actualFPS = 0;
    }

    // pntr_app_start_recording(), pntr_app_stop_recording(), pntr_app_recording()
    {
        const char* fileName = "pntr_app_test.gif";
        unsigned int size = 0;
        unsigned char* data;
        int width, height, frames, hundredths, shortest;
        pntr_color color = PNTR_BLANK;

        ASSERT(pntr_app_has_feature(app, PNTR_APP_FEATURE_RECORDING));

        // There's nothing to stop until a recording starts, and only a .gif can be recorded.
        ASSERT(!pntr_app_recording(app));
        ASSERT(!pntr_app_recording(NULL));
        ASSERT(!pntr_app_stop_recording(app));
        ASSERT(!pntr_app_stop_recording(NULL));
        ASSERT(!pntr_app_start_recording(NULL, fileName));
        ASSERT(!pntr_app_start_recording(app, NULL));
        ASSERT(!pntr_app_start_recording(app, "pntr_app_test.png"));
        ASSERT(!pntr_app_start_recording(app, "gif"));
        ASSERT(!pntr_app_recording(app));
        pntr_app_record_frame(app);
        pntr_app_record_frame(NULL);

        // One recording at a time.
        ASSERT(pntr_app_start_recording(app, fileName));
        ASSERT(pntr_app_recording(app));
        ASSERT(!pntr_app_start_recording(app, "pntr_app_test_second.gif"));

        // A second at 60 frames per second is recorded at PNTR_APP_GIF_FPS, so every other frame.
        app->deltaTime = 1.0f / 60.0f;
        for (int i = 0; i < 60; i++) {
            pntr_clear_background(app->screen, PNTR_RED);
            pntr_draw_rectangle_fill(app->screen, i, 4, 8, 8, PNTR_WHITE);
            pntr_app_record_frame(app);
        }
        ASSERT(pntr_app_stop_recording(app));
        ASSERT(!pntr_app_recording(app));
        ASSERT(!pntr_app_stop_recording(app));

        // The delays are whole hundredths of a second, which still add up to the second.
        data = pntr_load_file(fileName, &size);
        ASSERT(ParseGif(data, size, &width, &height, &frames, &hundredths, &shortest, &color));
        ASSERT(width == 80);
        ASSERT(height == 24);
        ASSERT(frames == PNTR_APP_GIF_FPS);
        ASSERT(hundredths >= 99 && hundredths <= 101);
        ASSERT(shortest >= 2);
        pntr_unload_file(data);

        // The screen was red where the first frame starts, rather than blue.
        ASSERT(color.rgba.r > 200);
        ASSERT(color.rgba.b < 100);

        // The recording keeps time however fast the application runs, without taking every frame.
        ASSERT(pntr_app_start_recording(app, "PNTR_APP_TEST.GIF"));
        app->deltaTime = 1.0f / 144.0f;
        for (int i = 0; i < 144; i++) {
            pntr_draw_point(app->screen, i % 80, i % 24, PNTR_BLUE);
            pntr_app_record_frame(app);
        }

        // A stall isn't made up for with extra frames, and the frame after it has its delay.
        app->deltaTime = 2.0f;
        pntr_app_record_frame(app);
        app->deltaTime = 1.0f / 144.0f;
        pntr_app_record_frame(app);
        ASSERT(pntr_app_stop_recording(app));
        data = pntr_load_file("PNTR_APP_TEST.GIF", &size);
        ASSERT(ParseGif(data, size, &width, &height, &frames, &hundredths, &shortest, &color));
        ASSERT(frames >= PNTR_APP_GIF_FPS && frames <= PNTR_APP_GIF_FPS + 2);
        ASSERT(hundredths >= 302 && hundredths <= 305);
        ASSERT(shortest >= 2);
        pntr_unload_file(data);
        ASSERT(remove("PNTR_APP_TEST.GIF") == 0);

        // Stopping before any update() saves the screen as it is.
        ASSERT(pntr_app_start_recording(app, fileName));
        ASSERT(pntr_app_stop_recording(app));
        data = pntr_load_file(fileName, &size);
        ASSERT(ParseGif(data, size, &width, &height, &frames, &hundredths, &shortest, &color));
        ASSERT(frames == 1);
        pntr_unload_file(data);

        // A recording has one size, so resizing saves it.
        ASSERT(pntr_app_start_recording(app, fileName));
        pntr_app_record_frame(app);
        pntr_app_record_frame(app);
        ASSERT(pntr_app_set_size(app, 50, 10));
        ASSERT(!pntr_app_recording(app));
        data = pntr_load_file(fileName, &size);
        ASSERT(ParseGif(data, size, &width, &height, &frames, &hundredths, &shortest, &color));
        ASSERT(width == 80);
        ASSERT(height == 24);
        ASSERT(frames == 1);
        pntr_unload_file(data);
        ASSERT(pntr_app_set_size(app, 80, 24));

        // Until its first frame, a recording follows the screen to its new size.
        ASSERT(pntr_app_start_recording(app, fileName));
        ASSERT(pntr_app_set_size(app, 50, 10));
        ASSERT(pntr_app_recording(app));
        pntr_app_record_frame(app);
        ASSERT(pntr_app_stop_recording(app));
        data = pntr_load_file(fileName, &size);
        ASSERT(ParseGif(data, size, &width, &height, &frames, &hundredths, &shortest, &color));
        ASSERT(width == 50);
        ASSERT(height == 10);
        ASSERT(frames == 1);
        pntr_unload_file(data);
        ASSERT(pntr_app_set_size(app, 80, 24));
        ASSERT(remove(fileName) == 0);

        // Put the delta time back the way it was found.
        app->deltaTime = 0.0f;
    }

    // Set up the application data.
    AppData* appData = pntr_load_memory(sizeof(AppData));
    pntr_app_set_userdata(app, appData);
    appData->timePassed = 0.0f;

    // Load the font
    appData->font = pntr_load_font_default();
    ASSERT(appData->font != NULL);

    pntr_app_log(PNTR_APP_LOG_INFO, "[pntr_app] Tests passed");

    return true;
}

bool Update(pntr_app* app, pntr_image* screen) {
    AppData* appData = (AppData*)pntr_app_userdata(app);

    // Clear the screen
    pntr_clear_background(screen, PNTR_BLACK);

    // Draw some text
    pntr_draw_text(screen, appData->font, "pntr_app", 7, 4, PNTR_WHITE);
    pntr_draw_text(screen, appData->font, "Tests Passed", 1, 13, PNTR_WHITE);

    // Finish running after one loop
    if (appData->timePassed != 0) {
        return false;
    }

    float dt = pntr_app_delta_time(app);
    appData->timePassed += dt;

    return true;
}

void Close(pntr_app* app) {
    AppData* appData = (AppData*)pntr_app_userdata(app);
    pntr_unload_font(appData->font);
    pntr_unload_memory(appData);
}

static const pntr_app_option_definition options[] = {
    { "test_difficulty", "Difficulty", "normal|hard|easy" },
    { "test_single", "Single", "on" },
    { "test_empty", "Empty", "" },
    { "test_null", "Null", NULL },
    { "test_int", "Int", "3|1|2" },
    { "test_int_negative", "Negative Int", "-12|0" },
    { "test_float", "Float", "0.5|1.0" },
    { "test_float_negative", "Negative Float", "-2.25|0" },
    { "test_bool", "Bool", "enabled|disabled" },
    { "test_bool_upper", "Upper Bool", "TRUE|false" },
    { "test_bool_disabled", "Disabled Bool", "disabled|enabled" },
};

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return (pntr_app) {
        .width = 80,
        .height = 24,
        .title = "pntr_app: Test",
        .init = Init,
        .update = Update,
        .close = Close,
        .event = Event,
        .fps = 5,
        .options = options,
        .optionsCount = (int)(sizeof(options) / sizeof(options[0]))
    };
}
