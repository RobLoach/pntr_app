# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 81cbe428049de60587abe8eb1157e589425e6767
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
