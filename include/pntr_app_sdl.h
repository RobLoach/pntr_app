#ifdef PNTR_APP_SDL
#ifndef PNTR_APP_SDL_H__
#define PNTR_APP_SDL_H__

// Platform capabilities, reported by pntr_app_has_feature().
#define PNTR_APP_HAS_KEYBOARD
#define PNTR_APP_HAS_MOUSE
#define PNTR_APP_HAS_GAMEPAD
#define PNTR_APP_HAS_FILE_DROPPED
#define PNTR_APP_HAS_SAVE_LOAD

#ifndef PNTR_APP_NO_ENTRY
#define PNTR_APP_NO_ENTRY
#endif

// SDL.h
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

// pntr configuration
#ifndef PNTR_FREE
    #define PNTR_FREE pntr_app_sdl_free
#endif
#ifndef PNTR_MALLOC
    #define PNTR_MALLOC pntr_app_sdl_malloc
#endif
#ifndef PNTR_LOAD_FILE
    #define PNTR_LOAD_FILE pntr_app_sdl_load_file
#endif
#ifndef PNTR_SAVE_FILE
    #define PNTR_SAVE_FILE(fileName, data, bytesToWrite) pntr_app_sdl_save_file(fileName, data, bytesToWrite)
#endif

typedef struct pntr_app_sdl_platform {
    SDL_Gamepad* gameControllers[PNTR_APP_MAX_GAMEPADS];
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Texture* texture;
    uint64_t timerLastTime;
    uint64_t timerNextTime;
    MIX_Mixer* mixer;
} pntr_app_sdl_platform;

void pntr_app_sdl_free(void* ptr);
void* pntr_app_sdl_malloc(size_t size);
unsigned char* pntr_app_sdl_load_file(const char* fileName, unsigned int* bytesRead);
bool pntr_app_sdl_save_file(const char *fileName, const void *data, unsigned int bytesToWrite);
void pntr_app_sdl_set_icon(pntr_app* app, pntr_image* icon);

#endif  // PNTR_APP_SDL_H__

#if defined(PNTR_APP_IMPLEMENTATION) && !defined(PNTR_APP_HEADER_ONLY)
#ifndef PNTR_APP_SDL_IMPLEMENTATION_ONCE
#define PNTR_APP_SDL_IMPLEMENTATION_ONCE

// SDL.h
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

void pntr_app_platform_fix_mouse_coordinates(pntr_app* app, pntr_app_event* event, SDL_Window* window, SDL_MouseMotionEvent* mouseMotion);
pntr_app_gamepad_button pntr_app_sdl_gamepad_button(int button);
pntr_app_mouse_button pntr_app_sdl_mouse_button(int button);
pntr_app_key pntr_app_sdl_key(SDL_Keycode key);

/**
 * Find which gamepad slot the given SDL instance id is using.
 *
 * SDL joystick instance ids are unique per connection and keep counting up, so they can't be
 * used to index pntr_app's gamepad state directly.
 *
 * @return The slot in 0..PNTR_APP_MAX_GAMEPADS, or -1 when the gamepad isn't open.
 */
int pntr_app_sdl_gamepad_index(pntr_app* app, SDL_JoystickID which) {
    if (app == NULL || app->platform == NULL) {
        return -1;
    }

    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
        if (platform->gameControllers[i] != NULL && SDL_GetGamepadID(platform->gameControllers[i]) == which) {
            return i;
        }
    }

    return -1;
}

/**
 * Open the given gamepad into the first free slot, if there is one.
 */
void pntr_app_sdl_gamepad_add(pntr_app* app, SDL_JoystickID which) {
    if (app == NULL || app->platform == NULL || pntr_app_sdl_gamepad_index(app, which) >= 0) {
        return;
    }

    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
        if (platform->gameControllers[i] == NULL) {
            platform->gameControllers[i] = SDL_OpenGamepad(which);
            return;
        }
    }
}

/**
 * Close the given gamepad and clear the buttons it had held down.
 */
void pntr_app_sdl_gamepad_remove(pntr_app* app, SDL_JoystickID which) {
    int gamepad = pntr_app_sdl_gamepad_index(app, which);
    if (gamepad < 0) {
        return;
    }

    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    SDL_CloseGamepad(platform->gameControllers[gamepad]);
    platform->gameControllers[gamepad] = NULL;
    app->gamepadButtonReleased[gamepad] |= app->gamepadButtonState[gamepad];
    app->gamepadButtonState[gamepad] = 0;
}

SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
    // set up the application data
    pntr_app* app = SDL_malloc(sizeof(pntr_app));
    if (app == NULL) {
        return SDL_APP_FAILURE;
    }

    *app = PNTR_APP_MAIN(argc, argv);
    if (!pntr_app_init(app, argc, argv)) {
        return SDL_APP_FAILURE;
    }

    *appstate = app;

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event* event) {
    pntr_app* app = (pntr_app*)appstate;
    if (app == NULL) {
        return SDL_APP_CONTINUE;
    }
    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    pntr_app_event pntrEvent = {0};
    pntrEvent.app = app;

    switch (event->type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_TERMINATING:
            return SDL_APP_SUCCESS;

        case SDL_EVENT_MOUSE_MOTION:
            pntrEvent.type = PNTR_APP_EVENTTYPE_MOUSE_MOVE;
            pntr_app_platform_fix_mouse_coordinates(app, &pntrEvent, platform->window, &event->motion);
            pntrEvent.mouseWheel = 0;
            pntr_app_process_event(app, &pntrEvent);
        break;

        case SDL_EVENT_MOUSE_WHEEL:
            if (event->wheel.y != 0 || event->wheel.x != 0) {
                pntrEvent.type = PNTR_APP_EVENTTYPE_MOUSE_WHEEL;
                pntrEvent.mouseWheel = (event->wheel.y > 0) - (event->wheel.y < 0);
                pntrEvent.mouseWheelX = (event->wheel.x > 0) - (event->wheel.x < 0);
                pntr_app_process_event(app, &pntrEvent);
            }
        break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            pntr_app_mouse_button button = pntr_app_sdl_mouse_button(event->button.button);
            if (button != PNTR_APP_MOUSE_BUTTON_UNKNOWN) {
                pntrEvent.type = (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) ? PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN : PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP;
                pntrEvent.mouseButton = button;
                pntr_app_process_event(app, &pntrEvent);
            }
        }
        break;

        case SDL_EVENT_GAMEPAD_BUTTON_UP:
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
            int gamepad = pntr_app_sdl_gamepad_index(app, event->gbutton.which);
            pntrEvent.gamepadButton = pntr_app_sdl_gamepad_button(event->gbutton.button);
            if (gamepad >= 0 && pntrEvent.gamepadButton != PNTR_APP_GAMEPAD_BUTTON_UNKNOWN) {
                pntrEvent.type = event->gbutton.down ? PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN : PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP;
                pntrEvent.gamepad = gamepad;
                pntr_app_process_event(app, &pntrEvent);
            }
        }
        break;

        case SDL_EVENT_GAMEPAD_ADDED:
            pntr_app_sdl_gamepad_add(app, event->gdevice.which);
        break;

        case SDL_EVENT_GAMEPAD_REMOVED:
            pntr_app_sdl_gamepad_remove(app, event->gdevice.which);
        break;

        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            // Don't process key repeats.
            if (event->type == SDL_EVENT_KEY_DOWN && event->key.repeat) {
                return SDL_APP_CONTINUE;
            }

            // Escape key quits.
            if (event->key.key == SDLK_ESCAPE) {
                return SDL_APP_SUCCESS;
            }

            // Save / Load
            if (event->key.key == SDLK_F5) {
                if (event->type == SDL_EVENT_KEY_UP) {
                    pntrEvent.type = PNTR_APP_EVENTTYPE_SAVE;
                    pntr_app_manual_save_load_data(app, &pntrEvent, PNTR_APP_SAVE_FILENAME);
                }
                return SDL_APP_CONTINUE;
            }
            else if (event->key.key == SDLK_F9) {
                if (event->type == SDL_EVENT_KEY_UP) {
                    pntrEvent.type = PNTR_APP_EVENTTYPE_LOAD;
                    pntr_app_manual_save_load_data(app, &pntrEvent, PNTR_APP_SAVE_FILENAME);
                }
                return SDL_APP_CONTINUE;
            }

            // Fullscreen
            if (event->key.key == SDLK_F11) {
                if (event->type == SDL_EVENT_KEY_UP) {
                    uint32_t windowFlags = SDL_GetWindowFlags(platform->window);
                    if ((windowFlags & SDL_WINDOW_FULLSCREEN) == SDL_WINDOW_FULLSCREEN) {
                        SDL_SetWindowFullscreen(platform->window, false);
                    }
                    else {
                        SDL_SetWindowFullscreen(platform->window, true);
                    }
                    break;
                }
                return SDL_APP_CONTINUE;
            }

            pntrEvent.key = pntr_app_sdl_key(event->key.key);
            if (pntrEvent.key != PNTR_APP_KEY_INVALID) {
                pntrEvent.type = event->key.down ? PNTR_APP_EVENTTYPE_KEY_DOWN : PNTR_APP_EVENTTYPE_KEY_UP;
                pntr_app_process_event(app, &pntrEvent);
            }
        break;

        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            if (platform->texture != NULL) {
                SDL_DestroyTexture(platform->texture);
                platform->texture = NULL;
            }
        break;

        case SDL_EVENT_DROP_FILE: {
            pntrEvent.type = PNTR_APP_EVENTTYPE_FILE_DROPPED;
            pntrEvent.fileDropped = event->drop.data;
            if (pntrEvent.fileDropped != NULL) {
                pntr_app_process_event(app, &pntrEvent);
            }
        }
        break;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    pntr_app* app = appstate;

    // Update callback
    if (pntr_app_platform_update_delta_time(app)) {
        if (app->update != NULL) {
            pntr_app_update_fps(app);
            if (!app->update(app, app->screen)) {
                return SDL_APP_SUCCESS;
            }
        }
        pntr_app_record_frame(app);

        // Roll the input state over for the next frame. SDL_AppEvent() delivers events before
        // SDL_AppIterate(), so this has to happen after update() has had a chance to see them,
        // rather than before the events like the other platforms do. It also has to stay inside
        // the delta time check, so the iterations that skip update() don't discard an edge.
        pntr_app_pre_events(app);
    }

    // Render
    if (!pntr_app_platform_render(app)) {
        return SDL_APP_SUCCESS;
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result) {
    (void)result;
    if (appstate != NULL) {
        pntr_app_close((pntr_app*)appstate);
        SDL_free(appstate);
    }
}

/**
 * Free the given memory pointer using SDL.
 */
void pntr_app_sdl_free(void* ptr) {
    SDL_free(ptr);
}

/**
 * Allocate memory using SDL's malloc.
 */
void* pntr_app_sdl_malloc(size_t size) {
    return SDL_malloc(size);
}

/**
 * Load a file using SDL.
 */
unsigned char* pntr_app_sdl_load_file(const char* fileName, unsigned int* bytesRead) {
    size_t dataSize;
    void* output = SDL_LoadFile(fileName, &dataSize);

    if (bytesRead != NULL) {
        if (output != NULL) {
            *bytesRead = (unsigned int)dataSize;
        }
        else {
            *bytesRead = 0;
        }
    }

    return (unsigned char*)output;
}

/**
 * Save a file using SDL.
 */
bool pntr_app_sdl_save_file(const char *fileName, const void *data, unsigned int bytesToWrite) {
    return SDL_SaveFile(fileName, data, (size_t)bytesToWrite);
}

#ifndef PNTR_APP_LOG
    void pntr_app_sdl_log(pntr_app_log_type type, const char* message) {
        switch (type) {
            case PNTR_APP_LOG_INFO:
                SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
            break;
            case PNTR_APP_LOG_WARNING:
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
            break;
            case PNTR_APP_LOG_ERROR:
                SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
            break;
            case PNTR_APP_LOG_DEBUG:
                SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "%s", message);
            break;
        }
    }
    #define PNTR_APP_LOG pntr_app_sdl_log
#endif

pntr_app_gamepad_button pntr_app_sdl_gamepad_button(int button) {
    switch (button) {
        case SDL_GAMEPAD_BUTTON_SOUTH: return PNTR_APP_GAMEPAD_BUTTON_A;
        case SDL_GAMEPAD_BUTTON_EAST: return PNTR_APP_GAMEPAD_BUTTON_B;
        case SDL_GAMEPAD_BUTTON_WEST: return PNTR_APP_GAMEPAD_BUTTON_X;
        case SDL_GAMEPAD_BUTTON_NORTH: return PNTR_APP_GAMEPAD_BUTTON_Y;
        case SDL_GAMEPAD_BUTTON_BACK: return PNTR_APP_GAMEPAD_BUTTON_SELECT;
        case SDL_GAMEPAD_BUTTON_GUIDE: return PNTR_APP_GAMEPAD_BUTTON_MENU;
        case SDL_GAMEPAD_BUTTON_START: return PNTR_APP_GAMEPAD_BUTTON_START;
        case SDL_GAMEPAD_BUTTON_LEFT_STICK: return PNTR_APP_GAMEPAD_BUTTON_LEFT_THUMB;
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return PNTR_APP_GAMEPAD_BUTTON_RIGHT_THUMB;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return PNTR_APP_GAMEPAD_BUTTON_LEFT_SHOULDER;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return PNTR_APP_GAMEPAD_BUTTON_RIGHT_SHOULDER;
        case SDL_GAMEPAD_BUTTON_DPAD_UP: return PNTR_APP_GAMEPAD_BUTTON_UP;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return PNTR_APP_GAMEPAD_BUTTON_DOWN;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return PNTR_APP_GAMEPAD_BUTTON_LEFT;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return PNTR_APP_GAMEPAD_BUTTON_RIGHT;
    }
    return PNTR_APP_GAMEPAD_BUTTON_UNKNOWN;
}

pntr_app_mouse_button pntr_app_sdl_mouse_button(int button) {
    switch (button) {
        case SDL_BUTTON_LEFT: return PNTR_APP_MOUSE_BUTTON_LEFT;
        case SDL_BUTTON_MIDDLE: return PNTR_APP_MOUSE_BUTTON_MIDDLE;
        case SDL_BUTTON_RIGHT: return PNTR_APP_MOUSE_BUTTON_RIGHT;
        case SDL_BUTTON_X1: return PNTR_APP_MOUSE_BUTTON_X1;
        case SDL_BUTTON_X2: return PNTR_APP_MOUSE_BUTTON_X2;
        default:
            return PNTR_APP_MOUSE_BUTTON_UNKNOWN;
    }
}

pntr_app_key pntr_app_sdl_key(SDL_Keycode key) {
    switch (key) {
        case SDLK_SPACE: return PNTR_APP_KEY_SPACE;
        case SDLK_APOSTROPHE: return PNTR_APP_KEY_APOSTROPHE;
        case SDLK_COMMA: return PNTR_APP_KEY_COMMA;
        case SDLK_MINUS: return PNTR_APP_KEY_MINUS;
        case SDLK_PERIOD: return PNTR_APP_KEY_PERIOD;
        case SDLK_SLASH: return PNTR_APP_KEY_SLASH;
        case SDLK_0: return PNTR_APP_KEY_0;
        case SDLK_1: return PNTR_APP_KEY_1;
        case SDLK_2: return PNTR_APP_KEY_2;
        case SDLK_3: return PNTR_APP_KEY_3;
        case SDLK_4: return PNTR_APP_KEY_4;
        case SDLK_5: return PNTR_APP_KEY_5;
        case SDLK_6: return PNTR_APP_KEY_6;
        case SDLK_7: return PNTR_APP_KEY_7;
        case SDLK_8: return PNTR_APP_KEY_8;
        case SDLK_9: return PNTR_APP_KEY_9;
        case SDLK_SEMICOLON: return PNTR_APP_KEY_SEMICOLON;
        case SDLK_EQUALS: return PNTR_APP_KEY_EQUAL;
        case SDLK_A: return PNTR_APP_KEY_A;
        case SDLK_B: return PNTR_APP_KEY_B;
        case SDLK_C: return PNTR_APP_KEY_C;
        case SDLK_D: return PNTR_APP_KEY_D;
        case SDLK_E: return PNTR_APP_KEY_E;
        case SDLK_F: return PNTR_APP_KEY_F;
        case SDLK_G: return PNTR_APP_KEY_G;
        case SDLK_H: return PNTR_APP_KEY_H;
        case SDLK_I: return PNTR_APP_KEY_I;
        case SDLK_J: return PNTR_APP_KEY_J;
        case SDLK_K: return PNTR_APP_KEY_K;
        case SDLK_L: return PNTR_APP_KEY_L;
        case SDLK_M: return PNTR_APP_KEY_M;
        case SDLK_N: return PNTR_APP_KEY_N;
        case SDLK_O: return PNTR_APP_KEY_O;
        case SDLK_P: return PNTR_APP_KEY_P;
        case SDLK_Q: return PNTR_APP_KEY_Q;
        case SDLK_R: return PNTR_APP_KEY_R;
        case SDLK_S: return PNTR_APP_KEY_S;
        case SDLK_T: return PNTR_APP_KEY_T;
        case SDLK_U: return PNTR_APP_KEY_U;
        case SDLK_V: return PNTR_APP_KEY_V;
        case SDLK_W: return PNTR_APP_KEY_W;
        case SDLK_X: return PNTR_APP_KEY_X;
        case SDLK_Y: return PNTR_APP_KEY_Y;
        case SDLK_Z: return PNTR_APP_KEY_Z;
        case SDLK_LEFTBRACKET: return PNTR_APP_KEY_LEFT_BRACKET;
        case SDLK_BACKSLASH: return PNTR_APP_KEY_BACKSLASH;
        case SDLK_RIGHTBRACKET: return PNTR_APP_KEY_RIGHT_BRACKET;
        case SDLK_GRAVE: return PNTR_APP_KEY_GRAVE_ACCENT;
        case SDLK_ESCAPE: return PNTR_APP_KEY_ESCAPE;
        case SDLK_RETURN: return PNTR_APP_KEY_ENTER;
        case SDLK_TAB: return PNTR_APP_KEY_TAB;
        case SDLK_BACKSPACE: return PNTR_APP_KEY_BACKSPACE;
        case SDLK_INSERT: return PNTR_APP_KEY_INSERT;
        case SDLK_DELETE: return PNTR_APP_KEY_DELETE;
        case SDLK_RIGHT: return PNTR_APP_KEY_RIGHT;
        case SDLK_LEFT: return PNTR_APP_KEY_LEFT;
        case SDLK_DOWN: return PNTR_APP_KEY_DOWN;
        case SDLK_UP: return PNTR_APP_KEY_UP;
        case SDLK_PAGEUP: return PNTR_APP_KEY_PAGE_UP;
        case SDLK_PAGEDOWN: return PNTR_APP_KEY_PAGE_DOWN;
        case SDLK_HOME: return PNTR_APP_KEY_HOME;
        case SDLK_END: return PNTR_APP_KEY_END;
        case SDLK_CAPSLOCK: return PNTR_APP_KEY_CAPS_LOCK;
        case SDLK_SCROLLLOCK: return PNTR_APP_KEY_SCROLL_LOCK;
        case SDLK_PRINTSCREEN: return PNTR_APP_KEY_PRINT_SCREEN;
        case SDLK_PAUSE: return PNTR_APP_KEY_PAUSE;
        case SDLK_F1: return PNTR_APP_KEY_F1;
        case SDLK_F2: return PNTR_APP_KEY_F2;
        case SDLK_F3: return PNTR_APP_KEY_F3;
        case SDLK_F4: return PNTR_APP_KEY_F4;
        case SDLK_F5: return PNTR_APP_KEY_F5;
        case SDLK_F6: return PNTR_APP_KEY_F6;
        case SDLK_F7: return PNTR_APP_KEY_F7;
        case SDLK_F8: return PNTR_APP_KEY_F8;
        case SDLK_F9: return PNTR_APP_KEY_F9;
        case SDLK_F10: return PNTR_APP_KEY_F10;
        //case SDLK_F11: return PNTR_APP_KEY_F11; // Reserved for fullscreen
        case SDLK_F12: return PNTR_APP_KEY_F12;
        case SDLK_F13: return PNTR_APP_KEY_F13;
        case SDLK_F14: return PNTR_APP_KEY_F14;
        case SDLK_F15: return PNTR_APP_KEY_F15;
        case SDLK_F16: return PNTR_APP_KEY_F16;
        case SDLK_F17: return PNTR_APP_KEY_F17;
        case SDLK_F18: return PNTR_APP_KEY_F18;
        case SDLK_F19: return PNTR_APP_KEY_F19;
        case SDLK_F20: return PNTR_APP_KEY_F20;
        case SDLK_F21: return PNTR_APP_KEY_F21;
        case SDLK_F22: return PNTR_APP_KEY_F22;
        case SDLK_F23: return PNTR_APP_KEY_F23;
        case SDLK_F24: return PNTR_APP_KEY_F24;
        case SDLK_KP_0: return PNTR_APP_KEY_KP_0;
        case SDLK_KP_1: return PNTR_APP_KEY_KP_1;
        case SDLK_KP_2: return PNTR_APP_KEY_KP_2;
        case SDLK_KP_3: return PNTR_APP_KEY_KP_3;
        case SDLK_KP_4: return PNTR_APP_KEY_KP_4;
        case SDLK_KP_5: return PNTR_APP_KEY_KP_5;
        case SDLK_KP_6: return PNTR_APP_KEY_KP_6;
        case SDLK_KP_7: return PNTR_APP_KEY_KP_7;
        case SDLK_KP_8: return PNTR_APP_KEY_KP_8;
        case SDLK_KP_9: return PNTR_APP_KEY_KP_9;
        case SDLK_KP_DECIMAL: return PNTR_APP_KEY_KP_DECIMAL;
        case SDLK_KP_DIVIDE: return PNTR_APP_KEY_KP_DIVIDE;
        case SDLK_KP_MULTIPLY: return PNTR_APP_KEY_KP_MULTIPLY;
        case SDLK_KP_MINUS: return PNTR_APP_KEY_KP_SUBTRACT;
        case SDLK_KP_PLUS: return PNTR_APP_KEY_KP_ADD;
        case SDLK_KP_ENTER: return PNTR_APP_KEY_KP_ENTER;
        case SDLK_KP_EQUALS: return PNTR_APP_KEY_KP_EQUAL;
        case SDLK_LSHIFT: return PNTR_APP_KEY_LEFT_SHIFT;
        case SDLK_LCTRL: return PNTR_APP_KEY_LEFT_CONTROL;
        case SDLK_LALT: return PNTR_APP_KEY_LEFT_ALT;
        case SDLK_RSHIFT: return PNTR_APP_KEY_RIGHT_SHIFT;
        case SDLK_RCTRL: return PNTR_APP_KEY_RIGHT_CONTROL;
        case SDLK_RALT: return PNTR_APP_KEY_RIGHT_ALT;
        case SDLK_LGUI: return PNTR_APP_KEY_LEFT_SUPER;
        case SDLK_RGUI: return PNTR_APP_KEY_RIGHT_SUPER;
        case SDLK_MENU: return PNTR_APP_KEY_MENU;
        default:
            return PNTR_APP_KEY_INVALID;
    }

    return PNTR_APP_KEY_INVALID;
}

void pntr_app_platform_get_destination(pntr_image* screen, pntr_app_sdl_platform* platform, SDL_FRect* outRect) {
    int windowWidth;
    int windowHeight;
    SDL_GetRenderOutputSize(platform->renderer, &windowWidth, &windowHeight);

    pntr_app_letterbox(screen->width, screen->height, windowWidth, windowHeight,
        &outRect->x, &outRect->y, &outRect->w, &outRect->h);
}

void pntr_app_platform_render_surface(pntr_app* app, pntr_app_sdl_platform* platform) {
    void* pixels;
    int pitch;
    if (platform->renderer == NULL) {
        return;
    }

    if (app->screen == NULL) {
        SDL_RenderClear(platform->renderer);
        SDL_RenderPresent(platform->renderer);
        return;
    }

    if (platform->texture == NULL) {
        platform->texture = SDL_CreateTexture(platform->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, app->screen->width, app->screen->height);
        if (platform->texture == NULL) {
            SDL_RenderClear(platform->renderer);
            SDL_RenderPresent(platform->renderer);
            return;
        }
        SDL_SetTextureScaleMode(platform->texture, SDL_SCALEMODE_NEAREST);
    }

    // Update the Texture
    if (!SDL_LockTexture(platform->texture, NULL, &pixels, &pitch)) {
        SDL_RenderClear(platform->renderer);
        SDL_RenderPresent(platform->renderer);
        return;
    }

    uint32_t* destinationPixels = pixels;
    uint32_t* sourcePixels = (uint32_t*)app->screen->data;
    for (int i = 0; i < app->screen->width * app->screen->height; i++) {
        destinationPixels[i] = sourcePixels[i];
    }
    SDL_UnlockTexture(platform->texture);

    SDL_FRect dstRect = {0};
    pntr_app_platform_get_destination(app->screen, platform, &dstRect);

    SDL_RenderClear(platform->renderer);
    SDL_RenderTexture(platform->renderer, platform->texture, NULL, &dstRect);
    SDL_RenderPresent(platform->renderer);
}

void pntr_app_platform_fix_mouse_coordinates(pntr_app* app, pntr_app_event* event, SDL_Window* window, SDL_MouseMotionEvent* mouseMotion) {
    SDL_FRect dstRect = {0};
    pntr_app_platform_get_destination(app->screen, app->platform, &dstRect);

    // Mouse motion is in window points, while the destination is in render pixels.
    float density = SDL_GetWindowPixelDensity(window);
    if (density <= 0.0f) {
        density = 1.0f;
    }

    if (SDL_GetWindowRelativeMouseMode(window)) {
        // Scale the movement from window points to screen pixels.
        event->mouseX = app->mouseX;
        event->mouseY = app->mouseY;
        if (dstRect.w > 0 && dstRect.h > 0) {
            event->mouseDeltaX = mouseMotion->xrel * density * (float)app->screen->width / dstRect.w;
            event->mouseDeltaY = mouseMotion->yrel * density * (float)app->screen->height / dstRect.h;
        }
    }
    else {
        event->mouseX = mouseMotion->x * density;
        event->mouseY = mouseMotion->y * density;
        pntr_app_unproject_mouse(app->screen->width, app->screen->height,
            dstRect.x, dstRect.y, dstRect.w, dstRect.h,
            &event->mouseX, &event->mouseY);
    }
}

#ifndef PNTR_APP_SHOW_MOUSE
    bool pntr_app_platform_show_mouse(pntr_app* app, bool show) {
        pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;

        // Hiding the mouse locks it to the window and reports relative movement.
        if (platform != NULL && platform->window != NULL) {
            SDL_SetWindowRelativeMouseMode(platform->window, !show);
        }

        if (show) {
            return SDL_ShowCursor();
        }

        return SDL_HideCursor();
    }
    #define PNTR_APP_SHOW_MOUSE pntr_app_platform_show_mouse
#endif

#ifndef PNTR_APP_SET_CLIPBOARD
    void pntr_app_platform_set_clipboard(pntr_app* app, const char* text) {
        (void)app;
        SDL_SetClipboardText(text);
    }
    #define PNTR_APP_SET_CLIPBOARD pntr_app_platform_set_clipboard
#endif

#ifndef PNTR_APP_CLIPBOARD
    const char* pntr_app_platform_clipboard(pntr_app* app) {
        (void)app;
        if (!SDL_HasClipboardText()) {
            return NULL;
        }

        // Don't need to copy the string since SDL creates the memory for us.
        return SDL_GetClipboardText();
    }
    #define PNTR_APP_CLIPBOARD pntr_app_platform_clipboard
#endif

/**
 * Pushes the given image to the screen.
 */
bool pntr_app_platform_render(pntr_app* app) {
    if (app == NULL || app->screen == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    pntr_app_platform_render_surface(app, platform);

    return true;
}

bool pntr_app_platform_init(pntr_app* app) {
    if (app == NULL) {
        return false;
    }

    // Prepare platform data.
    app->platform = pntr_load_memory(sizeof(pntr_app_sdl_platform));
    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    if (platform == NULL) {
        return false;
    }
    SDL_zerop(platform);

    // SDL_Init
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
        pntr_unload_memory(platform);
        app->platform = NULL;
        return false;
    }

    // Window and Renderer
    if (!SDL_CreateWindowAndRenderer(app->title, app->width * 2, app->height * 2, SDL_WINDOW_RESIZABLE, &platform->window, &platform->renderer)) {
        SDL_Quit();
        pntr_unload_memory(platform);
        app->platform = NULL;
        return false;
    }

    SDL_SetWindowMinimumSize(platform->window, 50, 50);

    // Texture
    platform->texture = SDL_CreateTexture(platform->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, app->width, app->height);
    if (platform->texture == NULL) {
        SDL_DestroyRenderer(platform->renderer);
        SDL_DestroyWindow(platform->window);
        SDL_Quit();
        pntr_unload_memory(platform);
        app->platform = NULL;
        return false;
    }
    SDL_SetTextureScaleMode(platform->texture, SDL_SCALEMODE_NEAREST);

    // GamePads
    int gamepadCount = 0;
    SDL_JoystickID* gamepadIds = SDL_GetGamepads(&gamepadCount);
    if (gamepadIds != NULL) {
        for (int i = 0; i < gamepadCount; i++) {
            pntr_app_sdl_gamepad_add(app, gamepadIds[i]);
        }
        SDL_free(gamepadIds);
    }

    // Have SDL call SDL_AppIterate() at the desired framerate, rather than spinning the CPU.
    if (app->fps > 0) {
        char rate[16];
        SDL_snprintf(rate, sizeof(rate), "%d", app->fps);
        SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, rate);
    }

    // Start the tick counter for the delta time.
    platform->timerLastTime = SDL_GetTicksNS();
    platform->timerNextTime = platform->timerLastTime;

    // Random Number Generator
    pntr_app_random_set_seed(app, (uint64_t)SDL_GetPerformanceCounter());

    return true;
}

void pntr_app_platform_close(pntr_app* app) {
    if (app != NULL) {
        pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
        if (platform != NULL) {
            // Close Gamepads
            for (int i = 0; i < PNTR_APP_MAX_GAMEPADS; i++) {
                if (platform->gameControllers[i] != NULL) {
                    SDL_CloseGamepad(platform->gameControllers[i]);
                    platform->gameControllers[i] = NULL;
                }
            }

            if (platform->texture != NULL) {
                SDL_DestroyTexture(platform->texture);
                platform->texture = NULL;
            }

            if (platform->renderer != NULL) {
                SDL_DestroyRenderer(platform->renderer);
            }

            // Window
            if (platform->window != NULL) {
                SDL_DestroyWindow(platform->window);
            }

            // Platform
            pntr_unload_memory(platform);
        }
    }

    // SDL
    SDL_Quit();
}

/**
 * Internal structure for handling SDL audio.
 *
 * @internal
 */
typedef struct pntr_sound_sdl {
    MIX_Audio* audio;
    MIX_Track* track;
    float volume;
} pntr_sound_sdl;

#ifndef PNTR_APP_LOAD_SOUND_FROM_MEMORY
#define PNTR_APP_LOAD_SOUND_FROM_MEMORY pntr_app_sdl_load_sound_from_memory
pntr_sound* pntr_app_sdl_load_sound_from_memory(pntr_app* app, pntr_app_sound_type type, unsigned char* data, unsigned int dataSize) {
    (void)type;
    if (data == NULL || dataSize <= 0) {
        return NULL;
    }

    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    if (platform == NULL) {
        pntr_unload_file(data);
        return pntr_set_error(PNTR_ERROR_FAILED_TO_OPEN);
    }

    SDL_IOStream* io = SDL_IOFromMem(data, (size_t)dataSize);
    if (io == NULL) {
        pntr_unload_file(data);
        return NULL;
    }

    pntr_sound_sdl* output = (pntr_sound_sdl*)pntr_load_memory(sizeof(pntr_sound_sdl));
    if (output == NULL) {
        SDL_CloseIO(io);
        return NULL;
    }

    MIX_Audio* mixAudio = MIX_LoadAudio_IO(platform->mixer, io, true, true);
    pntr_unload_file(data);
    if (mixAudio == NULL) {
        pntr_unload_memory(output);
        return NULL;
    }

    output->audio = mixAudio;
    output->track = MIX_CreateTrack(platform->mixer);
    output->volume = 1.0f;

    return (pntr_sound*)output;
}
#endif

#ifndef PNTR_APP_UNLOAD_SOUND
#define PNTR_APP_UNLOAD_SOUND pntr_app_sdl_unload_sound
void pntr_app_sdl_unload_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_sdl* audio = (pntr_sound_sdl*)sound;
    MIX_DestroyTrack(audio->track);
    MIX_DestroyAudio(audio->audio);
    pntr_unload_memory((void*)sound);
}
#endif

#ifndef PNTR_APP_INIT_AUDIO
#define PNTR_APP_INIT_AUDIO pntr_app_sdl_init_audio
void pntr_app_sdl_init_audio(pntr_app* app) {
    MIX_Init();
    ((pntr_app_sdl_platform*)app->platform)->mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
}
#endif

#ifndef PNTR_APP_CLOSE_AUDIO
#define PNTR_APP_CLOSE_AUDIO pntr_app_sdl_close_audio
void pntr_app_sdl_close_audio(pntr_app* app) {
    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    if (platform != NULL) {
        MIX_DestroyMixer(platform->mixer);
        platform->mixer = NULL;
    }
    MIX_Quit();
}
#endif

#ifndef PNTR_APP_PLAY_SOUND
#define PNTR_APP_PLAY_SOUND pntr_app_sdl_play_sound
void pntr_app_sdl_play_sound(pntr_sound* sound, bool loop) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_sdl* audio = (pntr_sound_sdl*)sound;
    MIX_SetTrackAudio(audio->track, audio->audio);
    if (loop) {
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
        MIX_PlayTrack(audio->track, props);
        SDL_DestroyProperties(props);
    } else {
        MIX_PlayTrack(audio->track, 0);
    }
    MIX_SetTrackGain(audio->track, audio->volume);
}
#endif

#ifndef PNTR_APP_STOP_SOUND
#define PNTR_APP_STOP_SOUND pntr_app_sdl_stop_sound
void pntr_app_sdl_stop_sound(pntr_sound* sound) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_sdl* audio = (pntr_sound_sdl*)sound;
    if (audio->track != NULL) {
        MIX_StopTrack(audio->track, 0);
    }
}
#endif

#ifndef PNTR_APP_SOUND_PLAYING
#define PNTR_APP_SOUND_PLAYING pntr_app_sdl_sound_playing
bool pntr_app_sdl_sound_playing(pntr_sound* sound) {
    pntr_sound_sdl* audio = (pntr_sound_sdl*)sound;
    if (audio != NULL && audio->track != NULL) {
        return MIX_TrackPlaying(audio->track);
    }

    return false;
}
#endif

#ifndef PNTR_APP_SET_VOLUME
#define PNTR_APP_SET_VOLUME pntr_app_sdl_set_volume
void pntr_app_sdl_set_volume(pntr_sound* sound, float volume) {
    if (sound == NULL) {
        return;
    }

    pntr_sound_sdl* audio = (pntr_sound_sdl*)sound;
    audio->volume = volume;
    if (audio->track != NULL) {
        MIX_SetTrackGain(audio->track, volume);
    }
}
#endif

/**
 * Internal structure for a raw SDL audio stream.
 *
 * @internal
 */
typedef struct pntr_audio_stream_sdl {
    SDL_AudioStream* stream;
    int frameSize;
    int bytesPerSecond;
} pntr_audio_stream_sdl;

#ifndef PNTR_APP_LOAD_AUDIO_STREAM
#define PNTR_APP_LOAD_AUDIO_STREAM pntr_app_sdl_load_audio_stream
pntr_audio_stream* pntr_app_sdl_load_audio_stream(pntr_app* app, int sampleRate, int channels) {
    (void)app;
    pntr_audio_stream_sdl* output = (pntr_audio_stream_sdl*)pntr_load_memory(sizeof(pntr_audio_stream_sdl));
    if (output == NULL) {
        return NULL;
    }

    // Each device stream is its own logical device, which SDL mixes alongside SDL_mixer's.
    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_S16;
    spec.channels = channels;
    spec.freq = sampleRate;
    output->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (output->stream == NULL) {
        pntr_app_log(PNTR_APP_LOG_ERROR, SDL_GetError());
        pntr_unload_memory(output);
        return NULL;
    }

    output->frameSize = (int)sizeof(int16_t) * channels;
    output->bytesPerSecond = sampleRate * output->frameSize;
    SDL_ResumeAudioStreamDevice(output->stream);

    return (pntr_audio_stream*)output;
}
#endif

#ifndef PNTR_APP_UPDATE_AUDIO_STREAM
#define PNTR_APP_UPDATE_AUDIO_STREAM pntr_app_sdl_update_audio_stream
bool pntr_app_sdl_update_audio_stream(pntr_audio_stream* stream, const int16_t* samples, int frameCount) {
    pntr_audio_stream_sdl* audio = (pntr_audio_stream_sdl*)stream;

    // Drop the samples when playback is too far behind, rather than letting the latency grow.
    float queued = (float)SDL_GetAudioStreamQueued(audio->stream) / (float)audio->bytesPerSecond;
    if (queued > PNTR_APP_AUDIO_STREAM_MAX_LATENCY) {
        return false;
    }

    // Nudge the playback speed to keep the queue from drifting.
    SDL_SetAudioStreamFrequencyRatio(audio->stream, pntr_app_audio_stream_ratio(queued));

    return SDL_PutAudioStreamData(audio->stream, samples, frameCount * audio->frameSize);
}
#endif

#ifndef PNTR_APP_UNLOAD_AUDIO_STREAM
#define PNTR_APP_UNLOAD_AUDIO_STREAM pntr_app_sdl_unload_audio_stream
void pntr_app_sdl_unload_audio_stream(pntr_audio_stream* stream) {
    pntr_audio_stream_sdl* audio = (pntr_audio_stream_sdl*)stream;

    // Destroying a device stream closes its logical device too.
    SDL_DestroyAudioStream(audio->stream);
    pntr_unload_memory(audio);
}
#endif

bool pntr_app_platform_update_delta_time(pntr_app* app) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_sdl_platform* platform = app->platform;

    Uint64 now = SDL_GetTicksNS();

    // Calculate if it's time to update. SDL_HINT_MAIN_CALLBACK_RATE calls this about once a frame,
    // give or take some jitter, so let it come in a little early, and keep to a schedule so that
    // the updates still average out to app->fps.
    if (app->fps > 0) {
        uint64_t frame = SDL_NS_PER_SECOND / (uint64_t)app->fps;
        if (now + frame / 4 < platform->timerNextTime) {
            return false;
        }

        platform->timerNextTime += frame;
        if (platform->timerNextTime < now) {
            platform->timerNextTime = now + frame;
        }
    }

    app->deltaTime = (float)(now - platform->timerLastTime) / 1000000000.0f;
    platform->timerLastTime = now;
    return true;
}

#ifndef PNTR_APP_SET_ICON
#define PNTR_APP_SET_ICON pntr_app_sdl_set_icon
void pntr_app_sdl_set_icon(pntr_app* app, pntr_image* icon) {
    if (app == NULL || icon == NULL || app->platform == NULL) {
        return;
    }

    pntr_app_sdl_platform* platform = app->platform;
    if (platform->window == NULL) {
        return;
    }

    SDL_Surface* sdlIcon = SDL_CreateSurfaceFrom(icon->width, icon->height, SDL_PIXELFORMAT_ARGB8888, icon->data, icon->pitch);
    if (sdlIcon != NULL) {
        SDL_SetWindowIcon(platform->window, sdlIcon);
        SDL_DestroySurface(sdlIcon);
    }
}
#endif

#ifndef PNTR_APP_SET_TITLE
#define PNTR_APP_SET_TITLE pntr_app_platform_set_title
void pntr_app_platform_set_title(pntr_app* app, const char* title) {
    if (app->platform == NULL) {
        return;
    }

    pntr_app_sdl_platform* platform = app->platform;
    if (platform->window == NULL) {
        return;
    }

    SDL_SetWindowTitle(platform->window, title);
}
#endif

bool pntr_app_platform_set_size(pntr_app* app, int width, int height) {
    if (app == NULL || app->platform == NULL) {
        return false;
    }

    pntr_app_sdl_platform* platform = (pntr_app_sdl_platform*)app->platform;
    if (platform->window == NULL) {
        return false;
    }

    // Keep the current window-to-screen scale. app->screen is still the old screen here. A
    // fullscreen, borderless or maximized window stays as it is, and the new screen is letterboxed into it.
    int windowWidth, windowHeight;
    SDL_WindowFlags windowFlags = SDL_GetWindowFlags(platform->window);
    if ((windowFlags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS | SDL_WINDOW_MAXIMIZED)) == 0 &&
            app->screen != NULL && app->screen->width > 0 && app->screen->height > 0 &&
            SDL_GetWindowSize(platform->window, &windowWidth, &windowHeight)) {
        float scaleX = (float)windowWidth / (float)app->screen->width;
        float scaleY = (float)windowHeight / (float)app->screen->height;
        float scale = scaleX < scaleY ? scaleX : scaleY;
        if (scale < 1.0f) {
            scale = 1.0f;
        }
        SDL_SetWindowSize(platform->window, (int)((float)width * scale + 0.5f), (int)((float)height * scale + 0.5f));
        SDL_SetWindowPosition(platform->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }

    // Recreate the screen texture
    if (platform->texture != NULL) {
        SDL_DestroyTexture(platform->texture);
    }
    platform->texture = NULL;

    return true;
}

#endif  // PNTR_APP_SDL_IMPLEMENTATION_ONCE
#endif  // PNTR_APP_IMPLEMENTATION && !PNTR_APP_HEADER_ONLY
#endif  // PNTR_APP_SDL
