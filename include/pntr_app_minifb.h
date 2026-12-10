/**
 * pntr_app_minifb: Runs the application in a window with minifb.
 *
 * minifb (https://github.com/emoon/minifb) only opens a window and draws a pixel buffer to it,
 * which makes it a small platform for software rendering. The screen is scaled into the
 * resizable window, keeping its aspect ratio.
 *
 * minifb runs its input callbacks while it draws the frame and waits for the next one, after
 * update() has already run. The events are queued and pushed at the start of the next frame,
 * so that update() sees every press and release.
 *
 * minifb has no sound of its own. Define PNTR_APP_RAUDIO for sound with raudio, which needs to be
 * on the include path. See extensions/pntr_app_raudio.h.
 *
 *     F5    Save the state.
 *     F9    Load the state.
 */
#ifdef PNTR_APP_MINIFB
#ifndef PNTR_APP_MINIFB_H__
#define PNTR_APP_MINIFB_H__

// Platform capabilities, reported by pntr_app_has_feature().
// No gamepad, file drop, cheats, icon or clipboard, or sound without PNTR_APP_RAUDIO.
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_SAVE_LOAD

#ifndef PNTR_APP_MINIFB_H
#define PNTR_APP_MINIFB_H "MiniFB.h"
#endif
#include PNTR_APP_MINIFB_H

#ifndef PNTR_APP_MINIFB_MAX_EVENTS
/**
 * The most input events queued between two frames.
 */
#define PNTR_APP_MINIFB_MAX_EVENTS 128
#endif

typedef struct pntr_app_minifb_platform {
    struct mfb_window* window;
    struct mfb_timer* timer;
    pntr_app_event events[PNTR_APP_MINIFB_MAX_EVENTS]; // Input from minifb's callbacks, pushed in the next pntr_app_platform_events().
    int eventCount;
} pntr_app_minifb_platform;

void pntr_app_minifb_set_title(pntr_app* app, const char* title);
bool pntr_app_minifb_show_mouse(pntr_app* app, bool show);

#endif  // PNTR_APP_MINIFB_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_MINIFB_IMPLEMENTATION_ONCE
#define PNTR_APP_MINIFB_IMPLEMENTATION_ONCE

#include <string.h> // memset

#ifdef PNTR_APP_RAUDIO
    #include "extensions/pntr_app_raudio.h"
#endif

static pntr_app_key pntr_app_minifb_key(mfb_key key) {
    // minifb and pntr_app both use GLFW's key codes, so a key maps to itself when pntr_app has it.
    if ((int)key < PNTR_APP_KEY_FIRST || (int)key >= PNTR_APP_KEY_LAST) {
        return PNTR_APP_KEY_INVALID;
    }
    return (pntr_app_key)key;
}

static pntr_app_mouse_button pntr_app_minifb_mouse_button(mfb_mouse_button button) {
    switch (button) {
        case MFB_MOUSE_LEFT: return PNTR_APP_MOUSE_BUTTON_LEFT;
        case MFB_MOUSE_RIGHT: return PNTR_APP_MOUSE_BUTTON_RIGHT;
        case MFB_MOUSE_MIDDLE: return PNTR_APP_MOUSE_BUTTON_MIDDLE;
        default: return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
    }
}

/**
 * Queues an event from one of minifb's callbacks.
 */
static void pntr_app_minifb_queue(struct mfb_window* window, pntr_app_event* event) {
    pntr_app* app = (pntr_app*)mfb_get_user_data(window);
    if (app == NULL || app->platform == NULL) {
        return;
    }

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    event->app = app;

    // Only the latest position matters, so a move replaces the move before it.
    if (event->type == PNTR_APP_EVENTTYPE_MOUSE_MOVE && platform->eventCount > 0 &&
            platform->events[platform->eventCount - 1].type == PNTR_APP_EVENTTYPE_MOUSE_MOVE) {
        platform->events[platform->eventCount - 1] = *event;
        return;
    }

    if (platform->eventCount < PNTR_APP_MINIFB_MAX_EVENTS) {
        platform->events[platform->eventCount++] = *event;
    }
}

static void pntr_app_minifb_keyboard(struct mfb_window* window, mfb_key key, mfb_key_mod mod, bool isPressed) {
    (void)mod;
    pntr_app_event event = {0};
    event.key = pntr_app_minifb_key(key);
    if (event.key == PNTR_APP_KEY_INVALID) {
        return;
    }
    event.type = isPressed ? PNTR_APP_EVENTTYPE_KEY_DOWN : PNTR_APP_EVENTTYPE_KEY_UP;
    pntr_app_minifb_queue(window, &event);
}

static void pntr_app_minifb_mouse_btn(struct mfb_window* window, mfb_mouse_button button, mfb_key_mod mod, bool isPressed) {
    (void)mod;
    pntr_app_event event = {0};
    event.mouseButton = pntr_app_minifb_mouse_button(button);
    if (event.mouseButton == PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
        return;
    }
    event.type = isPressed ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
    pntr_app_minifb_queue(window, &event);
}

static void pntr_app_minifb_mouse_move(struct mfb_window* window, int x, int y) {
    pntr_app* app = (pntr_app*)mfb_get_user_data(window);
    if (app == NULL || app->screen == NULL) {
        return;
    }

    // Map the window position back onto the screen, which minifb draws into the viewport.
    unsigned destX, destY, destWidth, destHeight;
    mfb_get_drawable_bounds(window, &destX, &destY, &destWidth, &destHeight);
    if (destWidth == 0 || destHeight == 0) {
        return;
    }

    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
    event.mouseX = (float)x;
    event.mouseY = (float)y;
    pntr_app_unproject_mouse(app->screen->width, app->screen->height,
        (float)destX, (float)destY, (float)destWidth, (float)destHeight, &event.mouseX, &event.mouseY);
    pntr_app_minifb_queue(window, &event);
}

static void pntr_app_minifb_mouse_scroll(struct mfb_window* window, mfb_key_mod mod, float deltaX, float deltaY) {
    (void)mod;
    if (deltaX == 0.0f && deltaY == 0.0f) {
        return;
    }

    pntr_app_event event = {0};
    event.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
    event.mouseWheel = (deltaY > 0.0f) - (deltaY < 0.0f);
    event.mouseWheelX = (deltaX > 0.0f) - (deltaX < 0.0f);
    pntr_app_minifb_queue(window, &event);
}

static void pntr_app_minifb_resize(struct mfb_window* window, int width, int height) {
    (void)width;
    (void)height;
    pntr_app* app = (pntr_app*)mfb_get_user_data(window);
    if (app != NULL && app->screen != NULL) {
        mfb_set_viewport_best_fit(window, (unsigned)app->screen->width, (unsigned)app->screen->height);
    }
}

/**
 * Forgets the window once minifb reports that it closed, as minifb has already destroyed it.
 */
static bool pntr_app_minifb_check_state(pntr_app_minifb_platform* platform, mfb_update_state state) {
    if (state == MFB_STATE_EXIT || state == MFB_STATE_INVALID_WINDOW) {
        platform->window = NULL;
        return false;
    }
    return true;
}

bool pntr_app_platform_events(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    if (platform->window == NULL || !pntr_app_minifb_check_state(platform, mfb_update_events(platform->window))) {
        return false;
    }

    // Push the input queued since the last frame.
    for (int i = 0; i < platform->eventCount; i++) {
        pntr_app_event* event = &platform->events[i];

        // Save and load state.
        if ((event->type == PNTR_APP_EVENTTYPE_KEY_DOWN || event->type == PNTR_APP_EVENTTYPE_KEY_UP) &&
                (event->key == PNTR_APP_KEY_F5 || event->key == PNTR_APP_KEY_F9)) {
            if (event->type == PNTR_APP_EVENTTYPE_KEY_UP) {
                event->type = (event->key == PNTR_APP_KEY_F5) ? PNTR_APP_EVENTTYPE_SAVE : PNTR_APP_EVENTTYPE_LOAD;
                pntr_app_manual_save_load_data(app, event, PNTR_APP_SAVE_FILENAME);
            }
            continue;
        }

        pntr_app_process_event(app, event);
    }
    platform->eventCount = 0;

    return true;
}

bool pntr_app_platform_render(pntr_app* app) {
    if (app == NULL || app->screen == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    if (platform->window == NULL) {
        return false;
    }

    // minifb takes rows that follow on from each other, which the screen's are.
    pntr_image* screen = app->screen;
    if (screen->pitch != screen->width * (int)sizeof(pntr_color)) {
        return false;
    }

    if (!pntr_app_minifb_check_state(platform, mfb_update_ex(platform->window, screen->data, (unsigned)screen->width, (unsigned)screen->height))) {
        return false;
    }

    #ifdef PNTR_APP_RAUDIO
        pntr_app_raudio_update();
    #endif

    // Wait for the next frame, at the rate set with mfb_set_target_fps().
    if (!mfb_wait_sync(platform->window)) {
        platform->window = NULL;
        return false;
    }

    return true;
}

bool pntr_app_platform_init(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    app->platform = pntr_load_memory(sizeof(pntr_app_minifb_platform));
    if (app->platform == NULL) {
        return false;
    }
    memset(app->platform, 0, sizeof(pntr_app_minifb_platform));

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;

    // Open the window at double the screen size. The screen is scaled to fit, so it can be resized.
    platform->window = mfb_open_ex(app->title != NULL ? app->title : "pntr_app",
        (unsigned)app->width * 2, (unsigned)app->height * 2, MFB_WF_RESIZABLE);
    if (platform->window == NULL) {
        pntr_unload_memory(app->platform);
        app->platform = NULL;
        return false;
    }

    platform->timer = mfb_timer_create();
    if (platform->timer == NULL) {
        mfb_close(platform->window);
        mfb_update_events(platform->window);
        pntr_unload_memory(app->platform);
        app->platform = NULL;
        return false;
    }

    mfb_set_user_data(platform->window, app);
    mfb_set_viewport_best_fit(platform->window, (unsigned)app->width, (unsigned)app->height);

    // A frame rate of 0 runs as fast as possible.
    mfb_set_target_fps(app->fps > 0 ? (uint32_t)app->fps : 0);

    // Input. These replace minifb's own keyboard callback, which closes the window on Escape.
    mfb_set_resize_callback(platform->window, pntr_app_minifb_resize);
    mfb_set_keyboard_callback(platform->window, pntr_app_minifb_keyboard);
    mfb_set_mouse_button_callback(platform->window, pntr_app_minifb_mouse_btn);
    mfb_set_mouse_move_callback(platform->window, pntr_app_minifb_mouse_move);
    mfb_set_mouse_scroll_callback(platform->window, pntr_app_minifb_mouse_scroll);

    // Random Number Generator
    pntr_app_random_set_seed(app, (uint64_t)(mfb_timer_now(platform->timer) * 1000000.0));

    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return;
    }

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;

    // minifb destroys a closed window on its next update.
    if (platform->window != NULL) {
        mfb_close(platform->window);
        mfb_update_events(platform->window);
    }
    if (platform->timer != NULL) {
        mfb_timer_destroy(platform->timer);
    }

    pntr_unload_memory(app->platform);
    app->platform = NULL;
}

bool pntr_app_platform_update_delta_time(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    // mfb_wait_sync() paces the frames in pntr_app_platform_render(), so there's always one to run.
    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    app->deltaTime = (float)mfb_timer_delta(platform->timer);
    return true;
}

bool pntr_app_platform_set_size(pntr_app* app, int width, int height) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    // minifb scales whatever size it's given into the window, so only the viewport changes.
    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    if (platform->window != NULL) {
        mfb_set_viewport_best_fit(platform->window, (unsigned)width, (unsigned)height);
    }
    return true;
}

#ifndef PNTR_APP_SET_TITLE
#define PNTR_APP_SET_TITLE pntr_app_minifb_set_title
void pntr_app_minifb_set_title(pntr_app* app, const char* title) {
    if (app == NULL || app->platform == NULL || title == NULL) {
        return;
    }

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    if (platform->window != NULL) {
        mfb_set_title(platform->window, title);
    }
}
#endif

#ifndef PNTR_APP_SHOW_MOUSE
#define PNTR_APP_SHOW_MOUSE pntr_app_minifb_show_mouse
bool pntr_app_minifb_show_mouse(pntr_app* app, bool show) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_minifb_platform* platform = (pntr_app_minifb_platform*)app->platform;
    if (platform->window == NULL) {
        return false;
    }
    mfb_show_cursor(platform->window, show);
    return true;
}
#endif

#endif  // PNTR_APP_MINIFB_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_MINIFB
