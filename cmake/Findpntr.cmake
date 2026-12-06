# pntr
include(FetchContent)
FetchContent_Declare(
    pntr
    # TODO: Use a pntr release with extensions/pntr_tcl.h, once RobLoach/pntr#282 is merged.
    URL https://github.com/RobLoach/pntr/archive/refs/heads/pntr-script.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(pntr)
