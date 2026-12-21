/* PC: ENDLESS in the race (port/endless.c has its rules and numbers): the clock that goes on from course to course, what it wins,
   the way to the next course, and the results. Included in free.c */
#include "../port/endless.h"
extern s32 g_RaceStage;
extern s32 g_RaceEnd;
extern s32 g_RaceClock;
extern u32 g_TimeLimit;
extern ShSet12 *g_SectionTimes;
extern s32 g_SaveNeeded;
extern u16 g_FrameCount;
extern ShPrim3 g_FadeMode; /* adding, as Screen_Fade */
extern void Draw_AddMode();

static struct {
    s32 gain, won;  /* frames that they are still shown */
    s32 results;    /* its page is on the screen: no panels */
    s32 fog;        /* frames since the jump of the big kicker began, 0 = none */
    s32 clear;      /* frames left until the fog has gone, on the next course */
} s_endless;

#define ENDLESS_SHOWN 60
#define ENDLESS_START 110
#define ENDLESS_FOG_WAIT 12 /* frames of the jump before the fog comes */
#define ENDLESS_FOG_IN 12   /* until the screen is all fog */
#define ENDLESS_FOG_HOLD 2  /* all fog, then the next course */
#define ENDLESS_FOG_OUT 20  /* until it has gone again */
#define ENDLESS_PUFFS 14    /* clouds that fly past */

/* In the letters of the trick names, w wide and h high; from the middle of the picture. x: where it begins, or its middle */
static void _endless_words(u32 *ot, char *s, s32 x, s32 y, s32 w, s32 h, s32 middle, u32 colour) {
    ShFont *c = &g_Fonts[g_BigTextFont];
    s32 shadow, step = w; /* side by side, as the game puts them (Text_Draw) */

    if (middle) {
        x -= strlen(s) * step / 2;
    }
    for (; *s != 0; s++, x += step) {
        for (shadow = 0; shadow < 2 && *s != ' '; shadow++) { /* what is added last is drawn first */
            POLY_FT4 *p = (POLY_FT4 *)g_NextPrim;
            s32 u = c->u + (*s & 0xF) * 8, v = c->v + ((*s >> 4) - 2) * 12;

            setlen(p, 9);
            setcode(p, 0x2C);
            p->r0 = shadow ? 0 : colour & 255;
            p->g0 = shadow ? 0 : colour >> 8 & 255;
            p->b0 = shadow ? 0 : colour >> 16 & 255;
            p->x0 = p->x2 = x + shadow;
            p->x1 = p->x3 = x + w + shadow;
            p->y0 = p->y1 = y + shadow;
            p->y2 = p->y3 = y + h + shadow;
            p->u0 = p->u2 = u;
            p->u1 = p->u3 = u + 8;
            p->v0 = p->v1 = v;
            p->v2 = p->v3 = v + 12;
            p->clut = GetClut(c->clutX, c->clutY);
            p->tpage = GetTPage(0, 0, c->texX & 0xFFC0, c->texY & 0xFF00);
            addPrim(ot, p);
            g_NextPrim = (u32 *)(p + 1);
        }
    }
}

/* The panels: which course it is, and the seconds that were won */
static void _endless_draw(DrawTable *w, Rider *r, s32 paused) {
    u32 *ot = w->org + 3;
    s32 blink = g_FrameCount >> 2 & 1;

    if (!port_endless() || paused) {
        return;
    }
    if (g_RaceEnd == 0) { /* above the speed: which course of the run */
        _endless_words(ot, port_endless_text(END_LEVEL), 0x6C, 0x3C, 8, 12, 1, 0xFFFFFF);
    }
    if (g_RaceEnd == 0 && r->time < ENDLESS_START) {
        _endless_words(ot, port_endless_text(END_COURSE), 0, -0x10, 10, 14, 1, 0x40E0FF);
    }
    if (s_endless.gain > 0) {
        s_endless.gain--;
        TILE *t = (TILE *)g_NextPrim; /* nothing to see, from the middle: with it the words stay beside the clock on a wide
                                          picture, not at its right edge (port_hud_wide) */

        setlen(t, 3);
        setcode(t, 0x60);
        t->x0 = 0;
        t->y0 = -0x5C;
        t->w = 0x14;
        t->h = 0;
        addPrim(ot, t);
        g_NextPrim = (u32 *)(t + 1);
        _endless_words(ot, port_endless_text(END_GAIN), 0x16, -0x5C, 13, 18, 0, blink && s_endless.gain > ENDLESS_SHOWN - 16 ? 0xFFFFFF : 0x40FF40);
    }
    if (s_endless.won > 0) {
        s_endless.won--;
        _endless_words(ot, "You unlocked Gray!", 0, 0x10, 12, 18, 1, blink ? 0x40E0FF : 0xFFFFFF);
    }
}

static void _endless_begin(Rider *r) {
    s_endless.results = 0; /* what was won at the finish stays on the screen */
    if (!port_endless_carry()) {
        s_endless.fog = 0;
        s_endless.clear = 0;
    }
    g_TimeLimit = r->record.splits[0] + port_endless_clock();
}

/* The new time limit after checkpoint n (1, 2) */
static s32 _endless_checkpoint(s32 limit, s32 now, s32 n) {
    s_endless.gain = ENDLESS_SHOWN;
    return now + port_endless_checkpoint(limit - now, g_Race->course, n - 1, (s32 *)g_SectionTimes);
}

/* A jump with a trick has been landed */
static void _endless_trick(s32 points) {
    s32 now = g_RaceClock * 33;

    if (port_endless() && g_RaceEnd == 0 && g_RaceClock >= 0) {
        g_TimeLimit = now + port_endless_trick(g_TimeLimit - now, points);
        s_endless.gain = ENDLESS_SHOWN;
    }
}

/* Each moment of the race: how far, and the end of a course in the tests */
static void _endless_frame(Rider *r) {
    port_endless_moved(Vector_LengthRounded((s16)(r->last.pos[0] - r->last2.pos[0]), (s16)(r->last.pos[2] - r->last2.pos[2])));
    if (port_endless_test() != 0 && r->time >= port_endless_test() * 30) {
        g_RaceEnd = 5;
    }
}

/* The fog of the way from one course to the next, over the whole screen and under the panels: it brightens all,
   clouds fly past out of the middle, and at its thickest it is all white. Drawn after the panels are put at the edges
   of a wide picture (Rider_DrawView.c), so that it does not take them with it */
static void _endless_fog(DrawTable *w) {
    u32 *ot = w->org + 3;
    s32 a, i, j, ph, life, dist, rad, c, x, y, ang;
    POLY_G3 *g;
    TILE *t;

    if (!port_endless() || s_endless.results) {
        return;
    }
    if (s_endless.fog > ENDLESS_FOG_WAIT) {
        a = (s_endless.fog - ENDLESS_FOG_WAIT) * 256 / ENDLESS_FOG_IN;
    } else if (s_endless.clear > 0) {
        a = s_endless.clear * 256 / ENDLESS_FOG_OUT;
    } else {
        return;
    }
    a = a > 256 ? 256 : a;
    if (a >= 256) { /* all of it: the last frame before the next course stays so while that loads */
        t = (TILE *)g_NextPrim;
        setlen(t, 3);
        setcode(t, 0x60);
        t->r0 = 0xF6;
        t->g0 = 0xF8;
        t->b0 = 0xFC;
        t->x0 = -480;
        t->y0 = -160;
        t->w = 960;
        t->h = 320;
        addPrim(ot, t);
        g_NextPrim = (u32 *)(t + 1);
        return;
    }
    for (i = 0; i < ENDLESS_PUFFS; i++) { /* what is added last is drawn first: the clouds over the veil */
        ph = (g_FrameCount * 3 + i * 53) & 127;
        life = ph < 32 ? ph * 8 : (128 - ph) * 8 / 3;
        c = life * a / 256 * 0xB0 / 256;
        ang = i * 0x3D7;
        dist = ph * ph / 48;
        x = rcos(ang) * dist / 4096 * 3 / 2;
        y = rsin(ang) * dist / 4096;
        rad = 40 + ph + a / 4;
        for (j = 0; j < 8; j++) {
            g = (POLY_G3 *)g_NextPrim;
            setlen(g, 6);
            setcode(g, 0x32);
            g->r0 = c;
            g->g0 = c;
            g->b0 = c + (c >> 4) > 255 ? 255 : c + (c >> 4);
            g->r1 = g->g1 = g->b1 = 0;
            g->r2 = g->g2 = g->b2 = 0;
            g->x0 = x;
            g->y0 = y;
            g->x1 = x + rcos(j * 512) * rad / 4096 * 3 / 2;
            g->y1 = y + rsin(j * 512) * rad / 4096;
            g->x2 = x + rcos((j + 1) * 512) * rad / 4096 * 3 / 2;
            g->y2 = y + rsin((j + 1) * 512) * rad / 4096;
            addPrim(ot, g);
            g_NextPrim = (u32 *)(g + 1);
        }
    }
    t = (TILE *)g_NextPrim; /* the veil: everything lighter */
    setlen(t, 3);
    setcode(t, 0x62);
    t->r0 = a * 0xB4 / 256;
    t->g0 = a * 0xB8 / 256;
    t->b0 = a * 0xC0 / 256;
    t->x0 = -480;
    t->y0 = -160;
    t->w = 960;
    t->h = 320;
    addPrim(ot, t);
    g_NextPrim = (u32 *)(t + 1);
    Draw_AddMode(ot, &g_FadeMode); /* adding */
}
