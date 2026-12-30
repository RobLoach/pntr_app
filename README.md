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
- Input with Mouse, Keyboard, or Gamepads, and Touch as the mouse on the web
- Record the screen to an animated *.gif*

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

There are a few options to define as well...

| Define | Description |
| --- | --- |
| `PNTR_APP_GIF_FPS` | The frames per second that `pntr_app_start_recording()` records at. Defaults to `30`, and GIFs top out at `50`. |
| `PNTR_APP_NO_GIF` | Leaves out recording, along with the GIF encoder. This is set for you on libretro and ESP32. |
| `PNTR_APP_ENABLE_GIF` | Brings recording back on libretro and ESP32. |

## API

For rendering, see the [pntr API](https://github.com/RobLoach/pntr). For options, see [docs/API.md](docs/API.md).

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
const char* pntr_app_option(pntr_app* app, const char* key);
int pntr_app_option_int(pntr_app* app, const char* key);
float pntr_app_option_float(pntr_app* app, const char* key);
bool pntr_app_option_bool(pntr_app* app, const char* key);
void pntr_app_set_save_size(pntr_app* app, size_t size);
size_t pntr_app_save_size(pntr_app* app);
bool pntr_app_has_feature(pntr_app* app, pntr_app_feature feature);
bool pntr_app_start_recording(pntr_app* app, const char* fileName);
bool pntr_app_stop_recording(pntr_app* app);
bool pntr_app_recording(pntr_app* app);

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
const char* pntr_app_key_name(pntr_app_key key);
pntr_app_gamepad_button pntr_app_gamepad_button_from_name(const char* name);
const char* pntr_app_gamepad_button_name(pntr_app_gamepad_button button);
pntr_app_mouse_button pntr_app_mouse_button_from_name(const char* name);
const char* pntr_app_mouse_button_name(pntr_app_mouse_button button);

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

Define `PNTR_APP_TCL` to run without a window, driven by a [Tcl](https://www.tcl-lang.org/) script, for tests, screenshots and GIFs. It needs [pntr_tcl](https://github.com/RobLoach/pntr_tcl) on the include path. [pntr_app_tcl.h](include/pntr_app_tcl.h) describes the commands.

``` tcl
# hello.tcl: pntr_app_tcl hello.tcl
proc init {} {
    size 160 80
}

# A face that keeps its eyes on the mouse, and is startled when it gets close.
proc update {} {
    lassign [mouse] mouseX mouseY
    clear skyblue
    fillcircle 80 42 30 gold
    foreach x {68 92} {
        set angle [expr {atan2($mouseY - 34, $mouseX - $x)}]
        fillcircle $x 34 8 white
        fillcircle [expr {round($x + 4 * cos($angle))}] [expr {round(34 + 4 * sin($angle))}] 4 black
    }
    if {hypot($mouseX - 80, $mouseY - 42) < 30} {
        fillcircle 80 56 5 black
    } else {
        arc 80 44 18 25 155 black 2
    }
    text 4 4 black "Hello!"
    cursor
}

# Move the mouse in a figure eight, and record it as a GIF that loops.
fps 30
recordstart hello.gif
for {set i 0} {$i < 60} {incr i} {
    set angle [expr {$i * acos(-1) / 30}]
    mouse [expr {round(80 + 70 * sin($angle))}] [expr {round(40 + 30 * sin(2 * $angle))}]
    frame
}
recordstop
```

![hello.gif](example/hello.gif)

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
