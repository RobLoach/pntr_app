#ifndef PNTR_APP_PLATFORM_H__
#define PNTR_APP_PLATFORM_H__

// Platform detection.
#if !defined(PNTR_APP_CLI) && \
    !defined(PNTR_APP_WEB) && \
    !defined(PNTR_APP_LIBRETRO) && \
    !defined(PNTR_APP_RAYLIB) && \
    !defined(PNTR_APP_SDL) && \
    !defined(PNTR_APP_RGFW) && \
    !defined(PNTR_APP_ESP32) && \
    !defined(PNTR_APP_TCL)
    // libretro
    #if defined(__LIBRETRO__)
        #define PNTR_APP_LIBRETRO

    // Emscripten
    #elif defined(__EMSCRIPTEN__)
        #define PNTR_APP_WEB

    // ESP32
    #elif defined(ESP_PLATFORM)
        #define PNTR_APP_ESP32

    // SDL
    #elif defined(SDL_VERSION)
        #define PNTR_APP_SDL

    // Raylib
    #elif defined(RAYLIB_VERSION)
        #define PNTR_APP_RAYLIB

    // RGFW
    #elif defined(RGFW_HEADER)
        #define PNTR_APP_RGFW

    #else
        // Fall back to the CLI
        #define PNTR_APP_CLI
        #define PNTR_APP_DISABLE_TERMBOX
    #endif
#endif

// GIF recording is left out by default where it's not much use. It keeps two copies of the
// screen and a few megabytes of tables in memory, which is more than a microcontroller has to
// spare, and libretro frontends record for themselves. PNTR_APP_ENABLE_GIF brings it back.
#if (defined(PNTR_APP_ESP32) || defined(PNTR_APP_LIBRETRO)) && !defined(PNTR_APP_ENABLE_GIF) && !defined(PNTR_APP_NO_GIF)
    #define PNTR_APP_NO_GIF
#endif

// Pixel Format
#if defined(PNTR_APP_SDL) || defined(PNTR_APP_LIBRETRO)
    #ifndef PNTR_PIXELFORMAT_ARGB
        #define PNTR_PIXELFORMAT_ARGB
    #endif
    #ifdef PNTR_PIXELFORMAT_RGBA
        #undef PNTR_PIXELFORMAT_RGBA
    #endif
#else
    #ifndef PNTR_PIXELFORMAT_RGBA
        #define PNTR_PIXELFORMAT_RGBA
    #endif
    #ifdef PNTR_PIXELFORMAT_ARGB
        #undef PNTR_PIXELFORMAT_ARGB
    #endif
#endif

#endif  // PNTR_APP_PLATFORM_H__
