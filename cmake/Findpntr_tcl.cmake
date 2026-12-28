# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG b0524a7566f89cd32dca3c5fcb5cf4c1e28272b6
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
