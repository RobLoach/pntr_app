# pntr_app

Build [pntr](https://github.com/robloach/pntr) applications with the same code for a number of different targets, including SDL, raylib, libretro, the web, and more.

## Features

- Compile for a number of platforms...
    - [raylib](https://www.raylib.com/)
    - [SDL 3](https://www.libsdl.org/)
    - [RGFW](https://github.com/ColleagueRiley/RGFW)
    - Web with [Emscripten](https://emscripten.org/)
    - [libretro](https://www.libretro.com/) and RetroArch
    - Command Line Interfaces with [termbox2](https://github.com/termbox/termbox2)
    - [ESP32](https://www.espressif.com/en/products/socs/esp32) microcontrollers with an SPI display
- Software rendering with [pntr](https://github.com/robloach/pntr)
- Audio (*.wav* or *.ogg*)
- Input with Mouse, Keyboard, or Gamepads

## Example

``` c
#define PNTR_APP_IMPLEMENTATION
#include "pntr_app.h"

bool Init(pntr_app* app) {
    // Initialize the application, return false on failure.
    return true;
}

bool Update(pntr_app* app, pntr_image* screen) {
    // Clear the screen.
    pntr_clear_background(screen, PNTR_WHITE);

    // Draw a circle.
    pntr_draw_circle_fill(screen, screen->width / 2, screen->height / 2, 100, PNTR_BLUE);

    // Continue running the application.
    return true;
}

void Close(pntr_app* app) {
    // Uninitialize the application.
}

pntr_app Main(int argc, char* argv[]) {
    return (pntr_app) {
        .width = 800,
        .height = 450,
        .title = "pntr_app",
        .init = Init,
        .update = Update,
        .close = Close,
        .fps = 60
    };
}
```

## Configuration

When compiling, define one of the following to determine which platform you are targeting...
```
PNTR_APP_SDL
PNTR_APP_RAYLIB
PNTR_APP_RGFW
PNTR_APP_LIBRETRO
PNTR_APP_CLI
PNTR_APP_WEB
PNTR_APP_ESP32
PNTR_APP_TCL
```

## API

For rendering, see the [pntr API](https://github.com/RobLoach/pntr).

``` c
// Application
pntr_app Main(int argc, char* argv[]);
int pntr_app_width(pntr_app* app);
int pntr_app_height(pntr_app* app);
void pntr_app_set_title(pntr_app* app, const char* title);
const char* pntr_app_title(pntr_app* app);
void* pntr_app_userdata(pntr_app* app);
void pntr_app_set_userdata(pntr_app* app, void* userData);
bool pntr_app_set_size(pntr_app* app, int width, int height);
void pntr_app_set_icon(pntr_app* app, pntr_image* icon);
float pntr_app_delta_time(pntr_app* app);
int pntr_app_fps(pntr_app* app);
void pntr_app_set_clipboard(pntr_app* app, const char* text, int len);
const char* pntr_app_clipboard(pntr_app* app);
void pntr_app_set_save_size(pntr_app* app, size_t size);
size_t pntr_app_save_size(pntr_app* app);
bool pntr_app_has_feature(pntr_app* app, pntr_app_feature feature);

// Input
bool pntr_app_key_pressed(pntr_app* app, pntr_app_key key);
bool pntr_app_key_down(pntr_app* app, pntr_app_key key);
bool pntr_app_key_released(pntr_app* app, pntr_app_key key);
bool pntr_app_key_up(pntr_app* app, pntr_app_key key);
bool pntr_app_gamepad_button_pressed(pntr_app* app, int gamepad, pntr_app_gamepad_button key);
bool pntr_app_gamepad_button_down(pntr_app* app, int gamepad, pntr_app_gamepad_button key);
bool pntr_app_gamepad_button_released(pntr_app* app, int gamepad, pntr_app_gamepad_button key);
float pntr_app_mouse_x(pntr_app* app);
float pntr_app_mouse_y(pntr_app* app);
float pntr_app_mouse_delta_x(pntr_app* app);
float pntr_app_mouse_delta_y(pntr_app* app);
bool pntr_app_mouse_button_pressed(pntr_app* app, pntr_app_mouse_button button);
bool pntr_app_mouse_button_down(pntr_app* app, pntr_app_mouse_button button);
bool pntr_app_mouse_button_released(pntr_app* app, pntr_app_mouse_button button);
bool pntr_app_mouse_button_up(pntr_app* app, pntr_app_mouse_button button);
int pntr_app_mouse_wheel(pntr_app* app);
int pntr_app_mouse_wheel_x(pntr_app* app);
bool pntr_app_show_mouse(pntr_app* app, bool toggle);
pntr_app_key pntr_app_key_from_name(const char* name);
pntr_app_gamepad_button pntr_app_gamepad_button_from_name(const char* name);
pntr_app_mouse_button pntr_app_mouse_button_from_name(const char* name);

// Utility
int pntr_app_random(pntr_app* app, int min, int max);
float pntr_app_random_float(pntr_app* app, float min, float max);
uint64_t pntr_app_random_seed(pntr_app* app);
void pntr_app_random_set_seed(pntr_app* app, uint64_t seed);
void pntr_app_log(pntr_app_log_type type, const char* message);
void pntr_app_log_ex(pntr_app_log_type type, const char* message, ...);
void* pntr_app_load_arg_file(pntr_app* app, unsigned int* size);
bool pntr_app_letterbox(int screenWidth, int screenHeight, int surfaceWidth, int surfaceHeight, float* outX, float* outY, float* outWidth, float* outHeight);
bool pntr_app_unproject_mouse(int screenWidth, int screenHeight, float destX, float destY, float destWidth, float destHeight, float* x, float* y);

// Sounds
pntr_sound* pntr_load_sound(pntr_app* app, const char* fileName);
pntr_sound* pntr_load_sound_from_memory(pntr_app* app, pntr_app_sound_type type, unsigned char* data, unsigned int dataSize);
void pntr_unload_sound(pntr_sound* sound);
void pntr_play_sound(pntr_sound* sound, bool loop);
void pntr_stop_sound(pntr_sound* sound);
void pntr_set_volume(pntr_sound* sound, float volume);
bool pntr_sound_playing(pntr_sound* sound);
pntr_app_sound_type pntr_app_get_file_sound_type(const char* fileName);
```

## Build

There are a few platforms supported by pntr_app, which have their own build methods...

### Desktop

To build the raylib, SDL and RGFW applications, use [CMake](https://cmake.org/). Depends on either [raylib](https://www.raylib.com/), [SDL](https://www.libsdl.org/) along with [SDL_mixer](https://github.com/libsdl-org/SDL_mixer), or [RGFW](https://github.com/ColleagueRiley/RGFW)...

``` bash
cmake -B build
cmake --build build
```

The RGFW example fetches RGFW automatically. On Linux, it needs the X11 and Xrandr development packages, like `libx11-dev` and `libxrandr-dev`.

You can disable building some examples by using...

``` bash
cmake -B build -DPNTR_APP_BUILD_EXAMPLE_SDL=false -DPNTR_APP_BUILD_EXAMPLE_RAYLIB=false -DPNTR_APP_BUILD_EXAMPLE_RGFW=false
cmake --build build
```

### TCL

Define `PNTR_APP_TCL` to run without a window, driven by a [Tcl](https://www.tcl-lang.org/) script, from a file or stdin. It runs on [pntr_tcl](https://github.com/RobLoach/pntr_tcl), which needs to be on the include path, with the screen as its image, so scripts have variables, loops, procedures and `format`. Frames only advance when a command asks for them, so the same script always produces the same pixels. Use it to test with assertions and reference images, or to record screenshots and GIF frames for documentation.

``` tcl
# hello.tcl: cd example && ../build/example/pntr_app_example_tcl hello.tcl
frame 30
key h
hold key right 40
click 180 50
key space
frame 6
screenshot hello.png 2
```

![hello.png](example/hello.png)

``` bash
# Commands from stdin, each running once it's complete, and replying with one line: its result,
# or "error: stdin:3: ...", with newlines escaped as \n. puts goes to stderr, so another program
# can drive the application this way, reading a line for each command.
printf 'frame 10\nkey space\nframe 5\nscreenshot out.png 2\n' | ./build/example/pntr_app_example_tcl

# A script from a file, where errors say which line they're on, like "test.tcl:5: ...".
# Use --update to save new reference images.
./build/example/pntr_app_example_tcl test.tcl

# The arguments after the script are its $argv, so one script can cover many cases.
./build/example/pntr_app_example_tcl test.tcl 60 "two words"
```

Along with Tcl, and pntr_tcl's drawing, image and assertion commands, the application gets commands for frames, the keyboard, the mouse, gamepads, file drops, save states, cheats and sounds. [pntr_app_tcl.h](include/pntr_app_tcl.h) describes each one. `rand()` and `srand()` in `expr` use the application's random numbers.

Add the application's own commands with `pntr_app_tcl()`, which only the TCL platform has:

``` c
#ifdef PNTR_APP_TCL
static TCL_Result get_score(TCL* tcl, int argc, const char* argv[], void* userdata) {
    return TCL_SetResultInt(tcl, score);
}
#endif

bool Init(pntr_app* app) {
    #ifdef PNTR_APP_TCL
        TCL_CreateCommand(pntr_app_tcl(app)->tcl, "score", get_score, NULL, NULL); // assert {[score] > 10}
    #endif
    return true;
}
```

[example/pntr_app_tcl.c](example/pntr_app_tcl.c) is an application without anything of its own, to run any script like Tcl's tclsh does:

``` bash
./build/example/pntr_app_tcl drawing.tcl
```

### ESP32

Build for an ESP32 with an SPI display using [PlatformIO](https://platformio.org/). The
default board profile is the ESP32-2432S028R "Cheap Yellow Display".

``` bash
cd example/esp32
pio run -e cyd -t upload -t monitor
```

Keep the screen small. pntr allocates it as one contiguous RGBA8888 buffer, and a board
without PSRAM cannot hand out 320x240x4 bytes in one block, so declare something like
160x120 in `Main()` and let the platform upscale it onto the panel.

Define `PNTR_APP_ESP32_SD` to mount a microSD card and point `pntr_load_file()` and
`pntr_save_file()` at it. See [example/esp32](example/esp32) for the details.

### Web

Build for the web with [Emscripten](https://emscripten.org/) and raylib. Depends on [emsdk](https://emscripten.org/docs/tools_reference/emsdk.html).

``` bash
emcmake cmake -B build -DPNTR_APP_BUILD_EXAMPLE_RAYLIB=false -DPNTR_APP_BUILD_EXAMPLE_WEB=true
emmake make -C build
emrun build/example/index.html
```

## License

Unless stated otherwise, all works are:

- Copyright (c) 2023 [Rob Loach](https://robloach.net)

... and licensed under:

- [zlib License](LICENSE)

The vendored third-party headers in `include/external/` keep their own licences, which are listed in [include/external/README.md](include/external/README.md).
