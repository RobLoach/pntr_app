# pntr_tcl, for the TCL platform, unless it's already there.
if (NOT TARGET pntr_tcl)
    include(FetchContent)
    FetchContent_Declare(
        pntr_tcl
        GIT_REPOSITORY https://github.com/robloach/pntr_tcl.git
        GIT_TAG 3da348003a404527102f334dd5d74418ff88e6f7
    )
    FetchContent_MakeAvailable(pntr_tcl)
endif()
