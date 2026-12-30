/**
 * pntr_app example: Confetti Garden
 *
 * A tiny night-time playground starring the pntr logo. Walk it around, make it jump, and fill
 * the sky with confetti. The same source runs on every pntr_app platform, so rather than using
 * #ifdefs, it asks pntr_app_has_feature() what the platform can do, and only offers those
 * controls in the on-screen help.
 *
 * Shows off: keyboard, mouse/touch (buttons, wheel and delta), gamepads, sound and music,
 * volume, the random number generator, delta time and FPS, window title and icon,
 * the clipboard, drag and dropped files, command line file arguments, pntr_app_letterbox(),
 * save/load state, the reset and cheat events, and recording the screen to a GIF.
 */
#define PNTR_APP_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_VARGS
#include "pntr_app.h"

#include <stdio.h> // snprintf()

#define MAX_PARTICLES 512
#define MAX_STARS 48
#define HERO_SIZE 32
#define GRAVITY 300.0f
#define CLAMP(value, min, max) ((value) < (min) ? (min) : ((value) > (max) ? (max) : (value)))

typedef struct Particle {
    float x, y;
    float vx, vy;
    float life;     // Seconds left to live. 0 means the slot is free.
    float maxLife;
    int size;
    pntr_color color;
} Particle;

typedef struct AppData {
    pntr_font* font;
    pntr_image* hero;           // The hero sprite, facing right.
    pntr_image* heroFlipped;    // The same sprite, facing left.
    pntr_sound* pop;
    pntr_sound* music;

    // The hero, standing with its feet at (heroX, heroY).
    float heroX, heroY;
    float heroVelocityY;
    float heroSpeed;            // How fast the hero walks, from the "Hero Speed" option.
    bool facingLeft;
    float squash;               // Landing squash, eases back to 0.

    Particle particles[MAX_PARTICLES];
    int nextParticle;
    pntr_vector stars[MAX_STARS];

    int burstSize;              // How many confetti pieces a burst spawns, changed with the wheel.
    int bursts;                 // How many bursts have been popped. Saved with the state.
    bool rainbow;               // Enabled by a cheat code.
    bool showHelp;
    bool musicOn;
    float time;

    // A short message shown in the middle of the screen, like "Saved!".
    char toast[32];
    float toastTime;

    // pntr_app_set_title() keeps the pointer, so the title has to live as long as the app.
    char title[64];
} AppData;

/**
 * The state that is written by PNTR_APP_EVENTTYPE_SAVE and read back by PNTR_APP_EVENTTYPE_LOAD.
 */
typedef struct SaveData {
    float heroX;
    float heroY;
    int bursts;
    int burstSize;
} SaveData;

static void ShowToast(AppData* appData, const char* message) {
    snprintf(appData->toast, sizeof(appData->toast), "%s", message);
    appData->toastTime = 2.0f;
}

static void UpdateTitle(pntr_app* app, AppData* appData) {
    snprintf(appData->title, sizeof(appData->title), "pntr_app: Confetti Garden (%d bursts)", appData->bursts);
    pntr_app_set_title(app, appData->title);
}

/**
 * Swap in a new hero sprite, fitting any size of image into a HERO_SIZE box.
 */
static void SetHero(AppData* appData, pntr_image* image) {
    if (image == NULL) {
        return;
    }

    // pntr_app_letterbox() is what platforms use to fit the screen in the window. It's just as
    // handy for fitting any image into a box while keeping its aspect ratio.
    float width = HERO_SIZE, height = HERO_SIZE;
    pntr_app_letterbox(image->width, image->height, HERO_SIZE, HERO_SIZE, NULL, NULL, &width, &height);
    pntr_image* resized = pntr_image_resize(image, (int)width, (int)height, PNTR_FILTER_BILINEAR);
    pntr_unload_image(image);
    if (resized == NULL) {
        return;
    }

    pntr_unload_image(appData->hero);
    pntr_unload_image(appData->heroFlipped);
    appData->hero = resized;
    appData->heroFlipped = pntr_image_copy(resized);
    pntr_image_flip(appData->heroFlipped, true, false);
}

static pntr_color RandomColor(pntr_app* app) {
    const pntr_color palette[] = {
        PNTR_GOLD, PNTR_ORANGE, PNTR_PINK, PNTR_RED, PNTR_SKYBLUE, PNTR_GREEN, PNTR_PURPLE, PNTR_WHITE
    };
    return palette[pntr_app_random(app, 0, (int)(sizeof(palette) / sizeof(palette[0])) - 1)];
}

static void SpawnParticle(pntr_app* app, AppData* appData, float x, float y, float vx, float vy, pntr_color color) {
    // Recycle the oldest slot when the pool is full, so there's always room for more confetti.
    Particle* p = &appData->particles[appData->nextParticle];
    appData->nextParticle = (appData->nextParticle + 1) % MAX_PARTICLES;

    p->x = x;
    p->y = y;
    p->vx = vx;
    p->vy = vy;
    p->maxLife = p->life = pntr_app_random_float(app, 1.0f, 2.5f);
    p->size = pntr_app_random(app, 1, 3);
    p->color = color;
}

static void Burst(pntr_app* app, AppData* appData, float x, float y) {
    for (int i = 0; i < appData->burstSize; i++) {
        float angle = pntr_app_random_float(app, 0.0f, PNTR_PI * 2.0f);
        float speed = pntr_app_random_float(app, 20.0f, 110.0f);
        SpawnParticle(app, appData, x, y, PNTR_COSF(angle) * speed, PNTR_SINF(angle) * speed - 40.0f, RandomColor(app));
    }

    pntr_play_sound(appData->pop, false);
    appData->bursts++;
    UpdateTitle(app, appData);
}

static void ResetGarden(pntr_app* app, AppData* appData) {
    appData->heroX = (float)(pntr_app_width(app) / 2);
    appData->heroY = (float)(pntr_app_height(app) - 12);
    appData->heroVelocityY = 0.0f;
    appData->squash = 0.0f;
    appData->bursts = 0;
    appData->burstSize = 24;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        appData->particles[i].life = 0.0f;
    }
    UpdateTitle(app, appData);
}

/**
 * Read the "Hero Speed" option.
 */
static void UpdateSpeed(pntr_app* app, AppData* appData) {
    const char* speed = pntr_app_option(app, "pntr_app_example_speed");
    appData->heroSpeed = 90.0f;
    if (speed != NULL && speed[0] == 'f') {
        appData->heroSpeed = 270.0f;
    }
    else if (speed != NULL && speed[0] == 's') {
        appData->heroSpeed = 30.0f;
    }
}

bool Init(pntr_app* app) {
    AppData* appData = pntr_load_memory(sizeof(AppData));
    if (appData == NULL) {
        return false;
    }
    *appData = (AppData){0};
    pntr_app_set_userdata(app, appData);

    appData->font = pntr_load_font_default();
    appData->showHelp = true;
    UpdateSpeed(app, appData);

    // The logo is both the window icon and the hero.
    pntr_image* logo = pntr_load_image("resources/logo.png");
    if (logo == NULL) {
        pntr_app_log(PNTR_APP_LOG_WARNING, "Failed to load resources/logo.png, using a plain square");
        logo = pntr_gen_image_color(HERO_SIZE, HERO_SIZE, PNTR_GOLD);
    }
    pntr_app_set_icon(app, logo);
    SetHero(appData, logo);

    // A file passed on the command line, or loaded as content in libretro, becomes the hero.
    unsigned int size = 0;
    unsigned char* data = (unsigned char*)pntr_app_load_arg_file(app, &size);
    if (data != NULL) {
        pntr_image_type type = app->argFile != NULL ? pntr_get_file_image_type(app->argFile) : PNTR_IMAGE_TYPE_PNG;
        SetHero(appData, pntr_load_image_from_memory(type, data, size));
        pntr_unload_memory(data);
    }

    // Sounds. On platforms without sound these come back NULL, and playing them does nothing.
    appData->pop = pntr_load_sound(app, "resources/sound.wav");
    appData->music = pntr_load_sound(app, "resources/music.ogg");
    pntr_set_volume(appData->music, 0.5f);
    pntr_play_sound(appData->music, true);
    appData->musicOn = appData->music != NULL;

    // Scatter some stars across the sky.
    for (int i = 0; i < MAX_STARS; i++) {
        appData->stars[i].x = pntr_app_random(app, 0, pntr_app_width(app) - 1);
        appData->stars[i].y = pntr_app_random(app, 0, pntr_app_height(app) - 30);
    }

    // libretro asks for the state size up front, so tell it how small our state is.
    pntr_app_set_save_size(app, sizeof(SaveData));

    ResetGarden(app, appData);
    pntr_app_log_ex(PNTR_APP_LOG_INFO, "Confetti Garden: %dx%d, random seed %llu",
        pntr_app_width(app), pntr_app_height(app), (unsigned long long)pntr_app_random_seed(app));

    return true;
}

bool Update(pntr_app* app, pntr_image* screen) {
    AppData* appData = (AppData*)pntr_app_userdata(app);
    float dt = pntr_app_delta_time(app);
    float ground = (float)(screen->height - 12);
    float mouseX = pntr_app_mouse_x(app);
    float mouseY = pntr_app_mouse_y(app);
    appData->time += dt;

    // Move the hero with the keyboard or a gamepad's D-pad.
    float move = 0.0f;
    if (pntr_app_key_down(app, PNTR_APP_KEY_LEFT) || pntr_app_key_down(app, PNTR_APP_KEY_A) ||
        pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_LEFT)) {
        move -= 1.0f;
    }
    if (pntr_app_key_down(app, PNTR_APP_KEY_RIGHT) || pntr_app_key_down(app, PNTR_APP_KEY_D) ||
        pntr_app_gamepad_button_down(app, -1, PNTR_APP_GAMEPAD_BUTTON_RIGHT)) {
        move += 1.0f;
    }

    // Without a keyboard or gamepad, like a touch screen, the hero walks toward a held finger.
    if (!pntr_app_has_feature(app, PNTR_APP_FEATURE_KEYBOARD) && !pntr_app_has_feature(app, PNTR_APP_FEATURE_GAMEPAD) &&
        pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT) && PNTR_FABSF(mouseX - appData->heroX) > 4.0f) {
        move = mouseX < appData->heroX ? -1.0f : 1.0f;
    }

    if (move != 0.0f) {
        appData->facingLeft = move < 0.0f;
    }
    appData->heroX += move * appData->heroSpeed * dt;
    appData->heroX = CLAMP(appData->heroX, (float)(HERO_SIZE / 2), (float)(screen->width - HERO_SIZE / 2));

    // Jump, and pop some confetti at the hero's feet.
    bool onGround = appData->heroY >= ground;
    if (onGround && (pntr_app_key_pressed(app, PNTR_APP_KEY_SPACE) || pntr_app_key_pressed(app, PNTR_APP_KEY_UP) ||
        pntr_app_key_pressed(app, PNTR_APP_KEY_W) || pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_A))) {
        appData->heroVelocityY = -170.0f;
        Burst(app, appData, appData->heroX, ground);
    }

    // Gravity, and a squash when landing.
    appData->heroVelocityY += GRAVITY * 1.5f * dt;
    appData->heroY += appData->heroVelocityY * dt;
    if (appData->heroY >= ground) {
        if (!onGround) {
            appData->squash = 0.35f;
        }
        appData->heroY = ground;
        appData->heroVelocityY = 0.0f;
    }
    appData->squash = PNTR_MAX(0.0f, appData->squash - dt * 1.5f);

    // Dragging the mouse, or a finger, leaves a sparkly trail that follows the mouse delta.
    if (pntr_app_mouse_button_down(app, PNTR_APP_MOUSE_BUTTON_LEFT)) {
        float dx = pntr_app_mouse_delta_x(app);
        float dy = pntr_app_mouse_delta_y(app);
        if (dx != 0.0f || dy != 0.0f) {
            for (int i = 0; i < 3; i++) {
                SpawnParticle(app, appData, mouseX, mouseY,
                    dx * 8.0f + pntr_app_random_float(app, -15.0f, 15.0f),
                    dy * 8.0f + pntr_app_random_float(app, -15.0f, 15.0f),
                    appData->rainbow ? RandomColor(app) : PNTR_GOLD);
            }
        }
    }

    // Toggles and actions on the keyboard and gamepad.
    if (pntr_app_key_pressed(app, PNTR_APP_KEY_H) || pntr_app_key_pressed(app, PNTR_APP_KEY_F1) ||
        pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_START)) {
        appData->showHelp = !appData->showHelp;
    }
    if (pntr_app_key_pressed(app, PNTR_APP_KEY_M) || pntr_app_gamepad_button_pressed(app, -1, PNTR_APP_GAMEPAD_BUTTON_SELECT)) {
        appData->musicOn = !appData->musicOn;
        if (appData->musicOn) {
            pntr_play_sound(appData->music, true);
        }
        else {
            pntr_stop_sound(appData->music);
        }
    }
    if (pntr_app_key_pressed(app, PNTR_APP_KEY_C)) {
        char message[64];
        snprintf(message, sizeof(message), "I popped %d confetti bursts in pntr_app!", appData->bursts);
        pntr_app_set_clipboard(app, message, 0);
        ShowToast(appData, "Copied to clipboard");
    }
    if (pntr_app_key_pressed(app, PNTR_APP_KEY_V)) {
        const char* clipboard = pntr_app_clipboard(app);
        ShowToast(appData, (clipboard != NULL && clipboard[0] != '\0') ? clipboard : "Clipboard is empty");
    }

    // Ctrl+F12 records the screen to a GIF, and saves it when pressed again. There's no toast
    // for starting, as it would end up in the recording.
    if (pntr_app_key_pressed(app, PNTR_APP_KEY_F12) &&
        (pntr_app_key_down(app, PNTR_APP_KEY_LEFT_CONTROL) || pntr_app_key_down(app, PNTR_APP_KEY_RIGHT_CONTROL))) {
        if (pntr_app_recording(app)) {
            ShowToast(appData, pntr_app_stop_recording(app) ? "Saved pntr_app_example.gif" : "Couldn't save the recording");
        }
        else if (pntr_app_start_recording(app, "pntr_app_example.gif")) {
            pntr_app_log(PNTR_APP_LOG_INFO, "Recording to pntr_app_example.gif");
        }
    }

    // Particles: gravity, bounce on the ground, and fade out.
    int alive = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle* p = &appData->particles[i];
        if (p->life <= 0.0f) {
            continue;
        }
        alive++;
        p->life -= dt;
        p->vy += GRAVITY * dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        if (p->y > ground && p->vy > 0.0f) {
            p->y = ground;
            p->vy *= -0.45f;
            p->vx *= 0.7f;
        }
    }

    // Night sky, twinkling stars, and the ground.
    pntr_draw_rectangle_gradient(screen, 0, 0, screen->width, screen->height,
        pntr_new_color(16, 18, 48, 255), pntr_new_color(16, 18, 48, 255),
        pntr_new_color(84, 40, 110, 255), pntr_new_color(84, 40, 110, 255));
    for (int i = 0; i < MAX_STARS; i++) {
        float twinkle = 0.5f + 0.5f * PNTR_SINF(appData->time * 2.0f + (float)i * 1.7f);
        pntr_draw_point(screen, (int)appData->stars[i].x, (int)appData->stars[i].y, pntr_color_fade(PNTR_WHITE, twinkle - 1.0f));
    }
    pntr_draw_rectangle_fill(screen, 0, (int)ground, screen->width, screen->height - (int)ground, pntr_new_color(30, 90, 50, 255));
    pntr_draw_line_horizontal(screen, 0, (int)ground, screen->width, pntr_new_color(60, 160, 80, 255));

    // The hero, with a shadow, squashed a little after landing.
    pntr_image* hero = appData->facingLeft ? appData->heroFlipped : appData->hero;
    if (hero != NULL) {
        float height = ground - appData->heroY;
        int shadow = PNTR_MAX(2, hero->width / 2 - (int)(height / 8.0f));
        pntr_draw_ellipse_fill(screen, (int)appData->heroX, (int)ground + 1, shadow, 2, pntr_new_color(0, 0, 0, 90));

        pntr_rectangle dest;
        dest.width = (int)((float)hero->width * (1.0f + appData->squash));
        dest.height = (int)((float)hero->height * (1.0f - appData->squash));
        dest.x = (int)appData->heroX - dest.width / 2;
        dest.y = (int)appData->heroY - dest.height;
        pntr_draw_image_dest_rec(screen, hero, (pntr_rectangle){0, 0, hero->width, hero->height}, dest, PNTR_FILTER_NEARESTNEIGHBOR, PNTR_WHITE);
    }

    // Confetti, fading out as it dies.
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle* p = &appData->particles[i];
        if (p->life > 0.0f) {
            pntr_color color = appData->rainbow ? RandomColor(app) : p->color;
            pntr_draw_rectangle_fill(screen, (int)p->x, (int)p->y, p->size, p->size, pntr_color_fade(color, p->life / p->maxLife - 1.0f));
        }
    }

    // A ring around the mouse that shows the burst size.
    if (pntr_app_has_feature(app, PNTR_APP_FEATURE_MOUSE)) {
        int radius = 2 + appData->burstSize / 12;
        pntr_draw_circle(screen, (int)mouseX, (int)mouseY, radius, PNTR_WHITE);
        pntr_draw_point(screen, (int)mouseX, (int)mouseY, PNTR_WHITE);
    }

    // The HUD: FPS, frame time, confetti count and bursts.
    pntr_draw_text_ex(screen, appData->font, 4, 4, PNTR_WHITE, 0, "%d FPS %.1fms", pntr_app_fps(app), (double)(dt * 1000.0f));
    pntr_draw_text_ex(screen, appData->font, 4, 14, PNTR_GOLD, 0, "Confetti: %d", alive);
    pntr_draw_text_ex(screen, appData->font, 4, 24, PNTR_PINK, 0, "Bursts: %d", appData->bursts);

    // Help, listing only the controls this platform actually has.
    if (appData->showHelp) {
        const char* lines[16];
        int count = 0;
        bool keyboard = pntr_app_has_feature(app, PNTR_APP_FEATURE_KEYBOARD);
        if (keyboard) {
            lines[count++] = "Arrows/WASD walk";
            lines[count++] = "Space: jump";
        }
        if (pntr_app_has_feature(app, PNTR_APP_FEATURE_GAMEPAD)) {
            lines[count++] = "Pad: D-pad + A";
        }
        if (pntr_app_has_feature(app, PNTR_APP_FEATURE_MOUSE)) {
            lines[count++] = keyboard ? "Click: confetti" : "Tap: pop/walk";
            lines[count++] = "Drag: sparkles";
            if (keyboard) {
                lines[count++] = "R-click: big pop";
                lines[count++] = "Wheel: pop size";
            }
        }
        if (keyboard && pntr_app_has_feature(app, PNTR_APP_FEATURE_SOUND)) {
            lines[count++] = "M: music";
        }
        if (keyboard && pntr_app_has_feature(app, PNTR_APP_FEATURE_CLIPBOARD)) {
            lines[count++] = "C/V: copy/paste";
        }
        if (pntr_app_has_feature(app, PNTR_APP_FEATURE_FILE_DROPPED)) {
            lines[count++] = "Drop img: hero";
        }
        if (pntr_app_has_feature(app, PNTR_APP_FEATURE_SAVE_LOAD)) {
            // The desktop platforms bind F5/F9, while web and libretro have their own buttons.
            #if defined(PNTR_APP_WEB) || defined(PNTR_APP_LIBRETRO)
                lines[count++] = "Save/load state";
            #else
                lines[count++] = "F5/F9 save/load";
            #endif
        }
        if (keyboard && pntr_app_has_feature(app, PNTR_APP_FEATURE_RECORDING)) {
            lines[count++] = "Ctrl+F12: record";
        }
        if (keyboard) {
            lines[count++] = "H: hide help";
        }

        int width = 0;
        for (int i = 0; i < count; i++) {
            width = PNTR_MAX(width, pntr_measure_text(appData->font, lines[i]));
        }
        int left = screen->width - width - 8;
        pntr_draw_rectangle_rounded_fill(screen, left - 4, 2, width + 10, count * 10 + 6, 3, pntr_new_color(0, 0, 0, 140));
        for (int i = 0; i < count; i++) {
            pntr_draw_text(screen, appData->font, lines[i], left, 6 + i * 10, PNTR_RAYWHITE);
        }
    }

    // The toast fades out over its last half second.
    if (appData->toastTime > 0.0f) {
        appData->toastTime -= dt;
        float fade = PNTR_MIN(1.0f, appData->toastTime * 2.0f) - 1.0f;
        int y = screen->height / 2 - 20;
        int width = pntr_measure_text(appData->font, appData->toast);
        pntr_draw_rectangle_fill(screen, screen->width / 2 - width / 2 - 4, y - 3, width + 8, 14, pntr_color_fade(pntr_new_color(0, 0, 0, 160), fade));
        pntr_draw_text_aligned(screen, appData->font, appData->toast, screen->width / 2, y, PNTR_TEXT_ALIGN_CENTER, pntr_color_fade(PNTR_WHITE, fade));
    }

    return true;
}

void Close(pntr_app* app) {
    AppData* appData = (AppData*)pntr_app_userdata(app);
    if (appData == NULL) {
        return;
    }

    pntr_unload_image(appData->hero);
    pntr_unload_image(appData->heroFlipped);
    pntr_unload_font(appData->font);
    pntr_unload_sound(appData->pop);
    pntr_unload_sound(appData->music);
    pntr_unload_memory(appData);
}

void Event(pntr_app* app, pntr_app_event* event) {
    AppData* appData = (AppData*)pntr_app_userdata(app);
    if (appData == NULL) {
        return;
    }

    switch (event->type) {
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN: {
            // Left click or tap: pop a burst. Right click: a big one.
            if (event->mouseButton == PNTR_APP_MOUSE_BUTTON_LEFT || event->mouseButton == PNTR_APP_MOUSE_BUTTON_RIGHT) {
                int size = appData->burstSize;
                if (event->mouseButton == PNTR_APP_MOUSE_BUTTON_RIGHT) {
                    appData->burstSize = PNTR_MIN(size * 3, MAX_PARTICLES);
                }
                Burst(app, appData, event->mouseX, event->mouseY);
                appData->burstSize = size;
            }
        }
        break;

        case PNTR_APP_EVENTTYPE_MOUSE_WHEEL: {
            // The wheel changes how much confetti each burst throws.
            appData->burstSize = CLAMP(appData->burstSize + event->mouseWheel * 8, 8, 128);
        }
        break;

        case PNTR_APP_EVENTTYPE_FILE_DROPPED: {
            pntr_image* image = pntr_load_image(event->fileDropped);
            if (image != NULL) {
                SetHero(appData, image);
                ShowToast(appData, "Meet your new hero!");
            }
            else {
                ShowToast(appData, "That's not an image");
            }
            pntr_app_log_ex(PNTR_APP_LOG_INFO, "File dropped: %s", event->fileDropped);
        }
        break;

        case PNTR_APP_EVENTTYPE_SAVE: {
            // The buffer is zeroed and at least pntr_app_save_size() bytes. Report how much we used.
            SaveData* save = (SaveData*)event->save;
            save->heroX = appData->heroX;
            save->heroY = appData->heroY;
            save->bursts = appData->bursts;
            save->burstSize = appData->burstSize;
            event->save_size = sizeof(SaveData);
            ShowToast(appData, "Saved!");
        }
        break;

        case PNTR_APP_EVENTTYPE_LOAD: {
            if (event->save == NULL || event->save_size < sizeof(SaveData)) {
                ShowToast(appData, "No save to load");
                break;
            }
            SaveData* save = (SaveData*)event->save;
            appData->heroX = save->heroX;
            appData->heroY = save->heroY;
            appData->bursts = save->bursts;
            appData->burstSize = CLAMP(save->burstSize, 8, 128);
            UpdateTitle(app, appData);
            ShowToast(appData, "Loaded!");
        }
        break;

        case PNTR_APP_EVENTTYPE_OPTIONS_CHANGED: {
            UpdateSpeed(app, appData);
        }
        break;

        case PNTR_APP_EVENTTYPE_RESET: {
            ResetGarden(app, appData);
            ShowToast(appData, "Fresh garden");
        }
        break;

        case PNTR_APP_EVENTTYPE_CHEAT: {
            // Any cheat code throws a rainbow party.
            appData->rainbow = event->cheatEnabled;
            ShowToast(appData, event->cheatEnabled ? "Rainbow mode!" : "Rainbow off");
        }
        break;

        case PNTR_APP_EVENTTYPE_CHEAT_RESET: {
            appData->rainbow = false;
        }
        break;

        default:
            break;
    }
}

// Shown as core options in libretro. Elsewhere, pntr_app_option() reports the first value.
static const pntr_app_option_definition options[] = {
    { "pntr_app_example_speed", "Hero Speed", "normal|fast|slow" },
};

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return (pntr_app) {
        .width = 256,
        .height = 144,
        .title = "pntr_app: Confetti Garden",
        .init = Init,
        .update = Update,
        .close = Close,
        .event = Event,
        .fps = 60,
        .options = options,
        .optionsCount = (int)(sizeof(options) / sizeof(options[0]))
    };
}
