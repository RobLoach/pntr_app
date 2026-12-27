/**
 * pntr_app_tcl: Runs a Tcl script on pntr_app's TCL platform, like Tcl's tclsh.
 *
 *     pntr_app_tcl [--update] [--limit=COMMANDS] [file.tcl ?arg ...?]
 *
 * The screen starts black, at 256x256, for the script to draw on, and the size command can change
 * it. With no file, commands come from stdin. pntr_app_tcl.h describes the options and commands.
 *
 *     pntr_app_tcl drawing.tcl
 *     printf 'fillcircle 128 128 64 gold\nscreenshot circle.png\n' | pntr_app_tcl
 *
 * The script can define procedures for the application's callbacks, all of them optional:
 *
 *     proc init {} {}             Before the first frame or event.
 *     proc update {} {}           Every frame, like with the frame, key and record commands. Return
 *                                 false to close the application.
 *     proc event {type args} {}   An event, as the command that causes it: keydown key, keyup key,
 *                                 mouse x y, mousedown button, mouseup button, wheel y x,
 *                                 gamepaddown button index, gamepadup button index, drop file,
 *                                 cheat code index on|off, cheatreset, or reset.
 *     proc close {} {}            When the application closes, if it was initialized.
 *
 * An error in one of them stops the script, and fails, as does init returning false. By close, the
 * exit code is already decided, so an error there is only printed.
 */
#define PNTR_APP_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#ifndef PNTR_APP_TCL
    #define PNTR_APP_TCL
#endif
#include "pntr_app.h"

/**
 * Stops the script, with a failure, unless it already stopped itself with exit.
 */
static void Fail(pntr_app* app) {
    if (!((pntr_app_tcl_platform*)app->platform)->stopped) {
        // The script may have run all the commands it can, which would leave none for exit.
        TCL* tcl = pntr_app_tcl(app)->tcl;
        TCL_SetCommandLimit(tcl, 0);
        const char* stop[] = {"exit", "1"};
        TCL_Call(tcl, 2, stop);
    }
}

/**
 * Calls one of the script's procedures, if it has it.
 *
 * @return False if it returned false, or failed, which stops the script.
 */
static bool Call(pntr_app* app, int argc, const char* argv[]) {
    TCL* tcl = pntr_app_tcl(app)->tcl;
    const char* exists[] = {"info", "commands", argv[0]};
    if (TCL_Call(tcl, 3, exists) == TCL_OK && TCL_GetResult(tcl)[0] == '\0') {
        return true;
    }

    bool result = true;
    if (TCL_Call(tcl, argc, argv) == TCL_OK) {
        // Only the word, as a procedure returns what its last command did, which could be 0.
        result = strcmp(TCL_GetResult(tcl), "false") != 0;
    }
    else {
        result = false;
        // Calling exit isn't an error to print.
        if (!((pntr_app_tcl_platform*)app->platform)->stopped) {
            char error[512];
            TCL_FormatError(tcl, error, sizeof(error));
            fprintf(stderr, "%s\n", error);
            Fail(app);
        }
    }
    TCL_SetResult(tcl, "");
    return result;
}

/**
 * Calls the script's init, the first time, as the script defines it after the application's init().
 */
static bool Start(pntr_app* app) {
    if (pntr_app_userdata(app) != NULL) {
        return true;
    }
    pntr_app_set_userdata(app, app);
    const char* init[] = {"init"};
    if (!Call(app, 1, init)) {
        pntr_app_set_userdata(app, NULL);
        Fail(app);
        return false;
    }
    return true;
}

static bool Update(pntr_app* app, pntr_image* screen) {
    (void)screen;
    const char* update[] = {"update"};
    return Start(app) && Call(app, 1, update);
}

/**
 * The name of a key, as the key command has it.
 */
static const char* KeyName(pntr_app_key key, char name[8]) {
    static const char* const names[] = {
        "space", "escape", "enter", "tab", "backspace", "insert", "delete", "right", "left", "down", "up", "pageup",
        "pagedown", "home", "end", "shift", "ctrl", "alt", "super", "rshift", "rctrl", "ralt", "rsuper", "menu"
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (pntr_app_key_from_name(names[i]) == key) {
            return names[i];
        }
    }
    if (key >= PNTR_APP_KEY_F1 && key <= PNTR_APP_KEY_F25) {
        snprintf(name, 8, "f%d", (int)(key - PNTR_APP_KEY_F1) + 1);
    }
    else {
        snprintf(name, 8, "%c", (key >= PNTR_APP_KEY_A && key <= PNTR_APP_KEY_Z) ? (int)(key - PNTR_APP_KEY_A) + 'a' : (int)key);
    }
    return name;
}

static const char* MouseButtonName(pntr_app_mouse_button button) {
    static const char* const names[] = {"left", "right", "middle", "x1", "x2"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (pntr_app_mouse_button_from_name(names[i]) == button) {
            return names[i];
        }
    }
    return "";
}

static const char* GamepadButtonName(pntr_app_gamepad_button button) {
    static const char* const names[] = {
        "up", "right", "down", "left", "y", "b", "a", "x", "lb", "lt", "rb", "rt", "select", "menu", "start", "l3", "r3"
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (pntr_app_gamepad_button_from_name(names[i]) == button) {
            return names[i];
        }
    }
    return "";
}

static void Event(pntr_app* app, pntr_app_event* event) {
    const char* argv[5] = {"event"};
    int argc = 2;
    char name[8];
    char x[16];
    char y[16];
    switch (event->type) {
        case PNTR_APP_EVENTTYPE_KEY_DOWN:
        case PNTR_APP_EVENTTYPE_KEY_UP:
            argv[1] = (event->type == PNTR_APP_EVENTTYPE_KEY_DOWN) ? "keydown" : "keyup";
            argv[argc++] = KeyName(event->key, name);
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN:
        case PNTR_APP_EVENTTYPE_MOUSE_BUTTON_UP:
            argv[1] = (event->type == PNTR_APP_EVENTTYPE_MOUSE_BUTTON_DOWN) ? "mousedown" : "mouseup";
            argv[argc++] = MouseButtonName(event->mouseButton);
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_MOVE:
            argv[1] = "mouse";
            snprintf(x, sizeof(x), "%d", (int)pntr_app_mouse_x(app));
            snprintf(y, sizeof(y), "%d", (int)pntr_app_mouse_y(app));
            argv[argc++] = x;
            argv[argc++] = y;
            break;
        case PNTR_APP_EVENTTYPE_MOUSE_WHEEL:
            argv[1] = "wheel";
            snprintf(y, sizeof(y), "%d", event->mouseWheel);
            snprintf(x, sizeof(x), "%d", event->mouseWheelX);
            argv[argc++] = y;
            argv[argc++] = x;
            break;
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN:
        case PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_UP:
            argv[1] = (event->type == PNTR_APP_EVENTTYPE_GAMEPAD_BUTTON_DOWN) ? "gamepaddown" : "gamepadup";
            snprintf(x, sizeof(x), "%d", event->gamepad);
            argv[argc++] = GamepadButtonName(event->gamepadButton);
            argv[argc++] = x;
            break;
        case PNTR_APP_EVENTTYPE_FILE_DROPPED:
            argv[1] = "drop";
            argv[argc++] = event->fileDropped;
            break;
        case PNTR_APP_EVENTTYPE_CHEAT:
            argv[1] = "cheat";
            snprintf(x, sizeof(x), "%d", event->cheatIndex);
            argv[argc++] = event->cheat;
            argv[argc++] = x;
            argv[argc++] = event->cheatEnabled ? "on" : "off";
            break;
        case PNTR_APP_EVENTTYPE_CHEAT_RESET:
            argv[1] = "cheatreset";
            break;
        case PNTR_APP_EVENTTYPE_RESET:
            argv[1] = "reset";
            break;
        default:
            return;
    }
    if (Start(app)) {
        Call(app, argc, argv);
    }
}

static void Close(pntr_app* app) {
    if (pntr_app_userdata(app) != NULL) {
        // exit leaves the script without any more commands to run.
        TCL_SetCommandLimit(pntr_app_tcl(app)->tcl, 1000000);
        const char* close[] = {"close"};
        Call(app, 1, close);
    }
}

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return (pntr_app) {
        .width = 256,
        .height = 256,
        .title = "pntr_app_tcl",
        .update = Update,
        .event = Event,
        .close = Close,
        .fps = 60
    };
}
