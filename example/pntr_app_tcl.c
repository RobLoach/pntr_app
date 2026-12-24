/**
 * pntr_app_tcl: Runs a Tcl script on pntr_app's TCL platform, like Tcl's tclsh.
 *
 *     pntr_app_tcl [--update] [--limit=COMMANDS] [file.tcl ?arg ...?]
 *
 * The screen starts black, at 256x256, for the script to draw on, and the size command can change
 * it. With no file, commands come from stdin. pntr_app_tcl.h describes the options and commands.
 *
 *     pntr_app_tcl drawing.tcl
 *     printf 'fillcircle 128 128 64 gold\nscreenshot circle.png\n' | pntr_app_tcl
 */
#define PNTR_APP_IMPLEMENTATION
#define PNTR_ENABLE_DEFAULT_FONT
#ifndef PNTR_APP_TCL
    #define PNTR_APP_TCL
#endif
#include "pntr_app.h"

pntr_app Main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    return (pntr_app) {
        .width = 256,
        .height = 256,
        .title = "pntr_app_tcl",
        .fps = 60
    };
}
