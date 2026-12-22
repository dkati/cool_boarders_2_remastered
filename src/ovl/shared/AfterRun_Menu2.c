/* for: hp omt tm */
typedef struct { s32 v[3]; } MenuCodes3;
extern s16 g_DrawBuffer;
extern u16 g_FrameCount;
extern void Screen_InitBuffers();
extern u32 Pad_Read(s32 port, u8 *info);
extern s32 Heap_Free(void *ptr);
extern void Sound_PlayEffect();
extern void *MenuBackground_Draw();
extern void *AfterRun_Draw2();
#if defined(OVL_TM)
#define LAST_ITEM 1
extern TexCell g_AfterRunTitlePicture;
extern void *ParkRecords_DrawTable(u_long *ot, void *p, s32 x, s32 y, s32 sel, s32 glow);
#elif defined(OVL_OMT)
#define LAST_ITEM 2
extern char *g_CourseNames[10];          /* course names */
extern u8 g_AfterRunTitle[0xC];    /* title */
extern u8 g_AfterRunTitleFont[8];      /* font */
extern u8 g_AfterRunTitleColour[4];
extern MenuCodes3 g_AfterRunCodes2;
extern void *Draw_Text();
extern void *BigAirRecords_DrawTable();
#else
#define LAST_ITEM 2
extern TexCell g_AfterRunTitlePicture;
extern MenuCodes3 g_AfterRunCodes2;
extern void *HalfPipeRecords_DrawTable();
#endif
extern void *Draw_Sprite();
extern void *Draw_TexturePage();

#if defined(PORT) && defined(OVL_OMT)
extern s32 g_SkeletonNow; /* Run_EnterRecords__omt.c */
#endif

#ifdef NON_MATCHING
/* The menu after a run in HP, OMT and TM, with its own draw loop: slides in
   over the ranking for 28 frames, then up/down move and X picks. Returns the
   code of the picked item. TM fills the grade's bar meanwhile. */
#if defined(OVL_TM)
s32 AfterRun_Menu2(s32 rank, s32 grade, s32 made, s32 missed, s32 time) {
#elif defined(OVL_OMT)
s32 AfterRun_Menu2(s32 who, s32 rank, s32 v, u8 *name0, u8 *name1) {
#else
s32 AfterRun_Menu2(s32 rank, s32 v, u8 *name0, u8 *name1) {
#endif
    MenuBuffer db[2];
    u_long ot0[3];
    u_long ot1[3];
    MenuBuffer *d;
    s32 dx = 0, dy = 0;
    s32 state = 0, next;
    s32 slide = 0x1C;
    s32 item = 0;
    s32 pad = -1, old, hit;
    s32 buf, k;
#if defined(OVL_TM)
    TexCell title = g_AfterRunTitlePicture;
    s32 codes[2];
    s32 fill = 0, limit;

    codes[0] = 0;
    codes[1] = 3;
#elif defined(OVL_OMT)
    FontBytes font = *(FontBytes *)g_AfterRunTitleFont;
    TexCell title = *(TexCell *)g_AfterRunTitle;
    RgbBytes rgb = *(RgbBytes *)g_AfterRunTitleColour;
    MenuCodes3 codes = g_AfterRunCodes2;
#else
    TexCell title = g_AfterRunTitlePicture;
    MenuCodes3 codes = g_AfterRunCodes2;
#endif

    Screen_InitBuffers(db, 0x2000);
    db[0].ot = ot0;
    db[1].ot = ot1;
    Sound_PlayEffect(0xF, 0xC8);
#ifdef OVL_TM
    limit = grade == 0 ? 0xFF : 0xFF - (grade - 1) * 0xFF / 10;
#endif
    buf = g_DrawBuffer;
    do {
        next = state;
        old = pad;
        pad = Pad_Read(0, 0);
        hit = pad ^ (old & pad);
        if (state == 0) {
            if (slide < 3) {
                k = slide - 2;
                dx = k * k - 4;
                dy = -dx;
            } else if (slide - 3 < 7) {
                k = slide - 7;
                dx = k * k - 0x10;
                dy = -dx;
            } else {
                k = slide - 10;
                dx = -(k << 8) / 19;
                dy = k * 0xF0 / 19;
            }
            if (slide == 0) {
                next = 1;
            }
        } else if (state == 1) {
            dx = 0;
            dy = 0;
            k = 0;
            if (hit & 0x40) {
                Sound_PlayEffect(0x12, 0x80);
                next = -1;
            } else if ((hit & 0x1000) && item > 0) {
                Sound_PlayEffect(0x11, 0x80);
                item--;
                k = 1;
            } else if ((hit & 0x4000) && item < LAST_ITEM) {
                Sound_PlayEffect(0x11, 0x80);
                item++;
                k = 1;
            }
#ifdef OVL_TM
            if (k == 0 && fill < limit) {
                fill++;
            }
#endif
        }
        d = &db[buf];
        d->cur = d->pk;
        ClearOTag(d->ot, 3);
        if (state == 0) {
            d->cur = Draw_Sprite(d->ot, d->cur, 0x10, 0x10, &title, 0x80);
            d->cur = Draw_TexturePage(d->ot, d->cur, title.tpage);
#if defined(OVL_TM)
            d->cur = ParkRecords_DrawTable(d->ot, d->cur, 0, 0, rank, 0);
#elif defined(OVL_OMT)
            d->cur = Draw_Text(d->ot, d->cur, &font, 0x733E, 0x80, 0x18, g_CourseNames[who], &rgb, 0);
            d->cur = BigAirRecords_DrawTable(d->ot, d->cur, who - 10, 0, 0, rank, 0);
#else
            d->cur = HalfPipeRecords_DrawTable(d->ot, d->cur, 0, 0, rank, 0);
#endif
        }
        d->cur = MenuBackground_Draw(d->ot + 1, d->cur, dx, dy, 0, 0);
#ifdef OVL_TM
        d->cur = AfterRun_Draw2(d->ot + 2, d->cur, dx, dy, state != 0 ? item : -1, rank, grade, made, missed, time,
                               fill);
#else
        d->cur = AfterRun_Draw2(d->ot + 2, d->cur, dx, dy, state != 0 ? item : -1, rank, v, name0, name1);
#endif
#if defined(PORT) && defined(OVL_OMT)
        if (state == 1 && g_SkeletonNow) {
            d->cur = Draw_Text(d->ot + 2, d->cur, &font, 0x733E, 0x20, 0xC4, "YOU WON THE SKELETON", &rgb, 0);
            d->cur = Draw_Text(d->ot + 2, d->cur, &font, 0x733E, 0x20, 0xD4, "SUIT FOR BOSS", &rgb, 0);
        }
#endif
        DrawSync(0);
        VSync(0);
        PutDispEnv(&d->disp);
        PutDrawEnv(&d->draw);
        DrawOTag(d->ot);
        buf = (buf + 1) % 2;
        if (slide >= 0) {
            slide--;
        }
        state = next;
        g_FrameCount++;
    } while (state >= 0);
    DrawSync(0);
    Heap_Free(db[0].pk);
    Heap_Free(db[1].pk);
    g_DrawBuffer = buf;
#ifdef OVL_TM
    return codes[item];
#else
    return codes.v[item];
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, AfterRun_Menu2);
#endif
#undef LAST_ITEM
