/* The versions, for the bottom left of the main menu (src/ovl/mode_sel.c). The game's is the file VERSION (port/build.sh
 * gives it as APP_VERSION). The HD pictures come in a zip of their own, so they carry theirs: textures\version.txt, which
 * tools/release.sh writes with the same number. */
#include <stdio.h>
#include "runtime.h"
#include "video.h"

#define TEXT_(x) #x
#define TEXT(x) TEXT_(x)

extern int opt_hd_pictures; /* settings.c */

/* Line 0: the game; 1: the HD pictures, NULL if none are used */
const char *port_version_line(s32 n)
{
    static char pictures[32];
    if (n == 0)
        return "Version " TEXT(APP_VERSION);
    if (!opt_hd_pictures || !hd_any())
        return NULL;
    if (!pictures[0]) {
        char v[12] = "";
        FILE *f = fopen("textures\\version.txt", "r");
        if (f) {
            if (fscanf(f, "%11[0-9.]", v) != 1)
                v[0] = 0;
            fclose(f);
        }
        snprintf(pictures, sizeof pictures, "HD textures %s", v); /* without a number: from before it was written there */
    }
    return pictures;
}
