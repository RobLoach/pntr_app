# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 26d7ee0eab9f804bba6f326ec380ffc5c586fd37
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
