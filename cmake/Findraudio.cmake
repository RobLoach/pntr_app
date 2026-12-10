# raudio, for sound on platforms that don't have their own, like minifb.
include(FetchContent)
FetchContent_Declare(
    raudio
    GIT_REPOSITORY https://github.com/raysan5/raudio.git
    GIT_TAG 811c150fe97a2abb8ec67857dc52e022bfaa4e43
)
FetchContent_MakeAvailable(raudio)

if (NOT TARGET raudio)
    # raudio.c is compiled along with pntr_app's implementation, so its warnings are kept out as a system header.
    add_library(raudio INTERFACE)
    target_include_directories(raudio SYSTEM INTERFACE ${raudio_SOURCE_DIR}/src)

    find_package(Threads REQUIRED)
    target_link_libraries(raudio INTERFACE Threads::Threads ${CMAKE_DL_LIBS})
    if (APPLE)
        target_link_libraries(raudio INTERFACE "-framework CoreFoundation" "-framework CoreAudio" "-framework AudioToolbox")
    elseif (UNIX)
        target_link_libraries(raudio INTERFACE m)
    endif()
endif()
