# minifb
set(MINIFB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(MINIFB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(MINIFB_BUILD_VERSION_INFO OFF CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(
    minifb
    GIT_REPOSITORY https://github.com/emoon/minifb.git
    GIT_TAG f92be8e966f194004853c10196e704f4510f58d4
)
FetchContent_MakeAvailable(minifb)

# minifb's headers warn under -Wpedantic, so treat them as system headers.
get_target_property(minifb_include_directories minifb INTERFACE_INCLUDE_DIRECTORIES)
set_target_properties(minifb PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${minifb_include_directories}")
