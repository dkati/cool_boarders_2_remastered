/* PC: the challenges of a free ride (port/challenges.h), shown before the start until a little after it, and at the finish with
   those that were done. Included in free.c */
extern s32 g_RaceStage;
extern u16 g_FrameCount;
s32 port_challenges_done(s32 course);
s32 port_challenges_finish(s32 course, const s32 *run);
char *port_challenge_text(s32 course, s32 n);

static struct { s32 show, before, now; } s_challenges; /* show: the run is over */

#define CHALLENGES_COUNT (g_SetupBlock.noRecords == 0 && !port_endless() && g_RaceStage == 2 && g_Race->course >= 0 && g_Race->course < 10)

static void _challenges_begin(void) {
    memset(&s_challenges, 0, sizeof(s_challenges));
}

static void _challenges_finish(Rider *r) {
    s32 run[8], i, turns, flips, grabs = 0;

    if (!CHALLENGES_COUNT) {
        return;
    }
    memset(run, 0, sizeof(run));
    run[0] = r->record.splits[3];
    run[1] = r->record.falls;
    for (i = 0; i < 6; i++) {
        ShTrick *t = &r->tricks[i];

        if (t->total <= 0) {
            continue;
        }
        turns = t->halfTurns < 0 ? -t->halfTurns : t->halfTurns;
        flips = t->flips != 0;
        if ((t->pad9 & 15) == 1) { /* a Rodeo: one and a half times round for each flip; 2: a Cork (port/new_grabs.h) */
            turns = t->pad12 * 3;
            flips = t->pad12 > 0;
        } else if ((t->pad9 & 15) == 2) {
            turns = t->pad12;
        }
        run[2] += t->total;
        run[4] = t->total > run[4] ? t->total : run[4];
        run[5] = turns > run[5] ? turns : run[5];
        run[6] += flips;
        grabs |= (t->grab1 >= 0 ? 1 << (t->grab1 & 31) : 0) | (t->grab2 >= 0 ? 1 << (t->grab2 & 31) : 0);
    }
    run[3] = run[2] + 2500 + (g_GoalTimes[g_Race->course] - run[0]) / 20 + (run[1] != 0 ? -run[1] * 10 : 500);
    for (i = 0; i < 32; i++) {
        run[7] += grabs >> i & 1;
    }
    s_challenges.before = port_challenges_done(g_Race->course);
    s_challenges.now = port_challenges_finish(g_Race->course, run);
    s_challenges.show = 1;
}

/* In the letters of the trick names, made smaller; from the middle of the picture */
static void _challenge_line(u32 *ot, char *s, s32 x, s32 y, s32 colour) {
    ShFont *c = &g_Fonts[g_BigTextFont];
    s32 shadow;

    for (; *s != 0; s++, x += 6) {
        for (shadow = 0; shadow < 2 && *s != ' '; shadow++) { /* what is added last is drawn first */
            POLY_FT4 *p = (POLY_FT4 *)g_NextPrim;
            s32 u = c->u + (*s & 0xF) * 8, v = c->v + ((*s >> 4) - 2) * 12;

            setlen(p, 9);
            setcode(p, 0x2C);
            p->r0 = shadow ? 0 : colour & 255;
            p->g0 = shadow ? 0 : colour >> 8 & 255;
            p->b0 = shadow ? 0 : colour >> 16 & 255;
            p->x0 = p->x2 = x + shadow;
            p->x1 = p->x3 = x + 7 + shadow;
            p->y0 = p->y1 = y + shadow;
            p->y2 = p->y3 = y + 10 + shadow;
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

static void _challenges_draw(DrawTable *w, Rider *r, s32 paused) {
    s32 course = g_Race->course, done, i, blink = g_FrameCount >> 3 & 1;

    if (!CHALLENGES_COUNT || (!s_challenges.show && (paused || r->time > 90))) {
        return;
    }
    done = s_challenges.show ? s_challenges.before | s_challenges.now : port_challenges_done(course);
    if (done == 7 && s_challenges.now == 0) { /* nothing left to do here */
        return;
    }
    _challenge_line(w->org + 3, "Challenges", -0x98, 0xE, 0x80E0FF);
    for (i = 0; i < 3; i++) { /* done: green, and blinking if in this run */
        _challenge_line(w->org + 3, port_challenge_text(course, i), -0x98, 0x1C + i * 0xC,
                        !(done >> i & 1) ? 0xE0E0E0 : (s_challenges.now >> i & 1) && blink ? 0xC0FFC0 : 0x30FF30);
    }
    if (done == 7) {
        _challenge_line(w->org + 3, "You won a new board!", -0x98, 0x42, blink ? 0x40E0FF : 0xFFFFFF);
    }
}
