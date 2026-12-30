# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG d93a567c600d0f3f84322ad2457eeb53c78ed53c
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
