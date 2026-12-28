# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 6dfd8d4b1a44921b50b975036ae04629349dfefa
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
