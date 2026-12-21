/* for: main_sel */
extern s32 g_LinkState;
extern u32 *g_CourseTims[10];      /* course pictures */
extern s16 g_CourseCounted;
extern s16 g_CoursesOpen;         /* number of courses to choose from */
extern s16 g_FirstCourse;         /* the first of them */
extern u32 g_PadsPressed;   /* new presses, port 2 in the upper half */
extern u32 g_PadsRepeated;   /* the same, repeating while held */
extern u32 g_PadsHeld;   /* held buttons */
extern u16 g_Pad1Held, g_Pad2Held;   /* held, ports 1 and 2 */
extern u16 g_Pad1Repeated, g_Pad2Repeated;   /* repeating */
extern u16 g_Pad1Pressed, g_Pad2Pressed;   /* new presses */
extern void Sound_PlayEffect();
extern void Menu_LoadTim(u32 *tim);
extern void *CourseSelect_DrawPicture(DrawTable *ot, void *p, s32 x, s32 y, s16 sel);
extern void *CourseSelect_DrawPanel(DrawTable *ot, void *p, s32 x, s32 y, s16 sel);
extern void *CourseSelect_DrawMap(DrawTable *ot, void *p, s32 x, s32 y, s16 sel);

#ifdef NON_MATCHING
/* The course panel. While R1 is held in state 2, left and right change the
   course. In state 7 the first picture is bright and the rest dark. */
void *CourseSelect_DrawMenuPart(DrawTable *ot, void *p, s16 sel) {
    u32 held, edge;
    s16 n;

    g_CourseCounted = -1;
#ifdef PORT
    if (port_endless()) { /* no course to choose: what it is */
        static char *const lines[3] = {"All courses in a row", "against the clock.", "Tricks win you time."};
        s32 i, on = sel == 2 || sel == 10;

        p = RaceMenu_DrawText(ot, p, "E N D L E S S", 0x34, 0x57, 6, 1);
        for (i = 0; i < 3; i++) {
            p = RaceMenu_DrawText(ot, p, lines[i], 0x12, 0x66 + i * 0xB, on, 1);
        }
        p = RaceMenu_DrawText(ot, p, "Best run:", 0x12, 0x8A, 8, 1);
        p = RaceMenu_DrawText(ot, p, port_endless_text(END_BEST), 0x12, 0x95, 8, 1);
        return CourseSelect_DrawPanel(ot, p, 7, 0x51, sel);
    }
#endif
    if (g_LinkState == 2) {     /* the other console chooses */
        held = 0;
        edge = 0;
        Menu_LoadTim(g_CourseTims[g_SetupBlock.course]);
    } else {
        held = g_Pad1Held | g_Pad2Held;
        edge = g_Pad1Pressed | g_Pad2Pressed;
    }
    if (g_SetupBlock.mode != 0 && (held & 8) && sel == 2) {
        s32 step = 0;

        n = g_SetupBlock.course - g_FirstCourse;
        if (edge & 0x8000) {
            if (n != 0) {
                step = -1;
            }
        } else if ((edge & 0x2000) && n != g_CoursesOpen - 1) {
            step = 1;
        }
        if (step != 0) {
            n += step;
            Sound_PlayEffect(3, 0x7F);
            Menu_LoadTim(g_CourseTims[n]);
            g_SetupBlock.course = n + g_FirstCourse;
            if (g_SetupBlock.mode >= 2 && g_SetupBlock.mode <= 4 && g_SetupBlock.music != 10) {
                g_SetupBlock.music = g_SetupBlock.course;
            }
        }
    }
    if (sel == 7) {
        p = CourseSelect_DrawPicture(ot, p, 0xC, 0x52, 10);
        sel = 11;
    } else {
        p = CourseSelect_DrawPicture(ot, p, 0xC, 0x52, sel);
    }
    p = CourseSelect_DrawPanel(ot, p, 7, 0x51, sel);
    return CourseSelect_DrawMap(ot, p, 0x57, 0x59, sel);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseSelect_DrawMenuPart);
#endif
