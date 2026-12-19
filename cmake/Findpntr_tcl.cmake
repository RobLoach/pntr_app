# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG f4d782b126750c4d4833b96744c96d34d39fa895
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
