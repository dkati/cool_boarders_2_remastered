/* PC: the screen of the four cups (COMPETITION, CUPS), that of the colours they give (OPTIONS, EFFECTS) and the list of the
   challenges (OPTIONS, CHALLENGES). Included in mode_sel.c. The rules and the prizes are in port/cups.c and challenges.c. */
s32 port_challenges_done(s32 course);
char *port_challenge_course(s32 course);
char *port_challenge_text(s32 course, s32 n);
s32 port_cup_start(s32 cup);
s32 port_cups_won(void);
const char *port_cup_name(s32 cup);
s32 port_cup_prizes(void);
s32 port_effect(s32 tracks);
void port_effect_set(s32 tracks, s32 colour);
u32 port_effect_shade(s32 colour, s32 part);

#define RGB(r, g, b) ((r) | (g) << 8 | (b) << 16)

/* Four corners, left to right and top to bottom, with a colour at the top and one at the bottom; list entry n */
static void _shape(DrawTable *ot, s32 n, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u32 top, u32 low) {
    POLY_G4 *q = (POLY_G4 *)g_NextPrim;

    setlen(q, 8);
    q->r0 = q->r1 = top & 255, q->g0 = q->g1 = top >> 8 & 255, q->b0 = q->b1 = top >> 16 & 255;
    q->r2 = q->r3 = low & 255, q->g2 = q->g3 = low >> 8 & 255, q->b2 = q->b3 = low >> 16 & 255;
    setcode(q, 0x38);
    q->x0 = x0, q->y0 = y0, q->x1 = x1, q->y1 = y1;
    q->x2 = x2, q->y2 = y2, q->x3 = x3, q->y3 = y3;
    addPrim(&ot[GsGetActiveBuff()].org[n], q);
    g_NextPrim = (u32 *)(q + 1);
}

static void _box(DrawTable *ot, s32 n, s32 x0, s32 y0, s32 x1, s32 y1, u32 top, u32 low) {
    _shape(ot, n, x0, y0, x1, y0, x0, y1, x1, y1, top, low);
}

static u32 _shaded(u32 c, s32 shade) { /* 0 to 256 */
    return RGB((c & 255) * shade >> 8, (c >> 8 & 255) * shade >> 8, (c >> 16 & 255) * shade >> 8);
}

/* A disc */
static void _disc(DrawTable *ot, s32 n, s32 x, s32 y, s32 half, u32 c) {
    static const u8 wide[5] = {100, 92, 71, 38, 0}; /* at 0, 22, 45, 67 and 90 degrees */
    static const u8 high[5] = {0, 38, 71, 92, 100};
    s32 i, a, b, at, to;

    for (i = 0; i < 4; i++) {
        a = half * wide[i] / 100, b = half * wide[i + 1] / 100;
        at = half * high[i] / 100, to = half * high[i + 1] / 100;
        _shape(ot, n, x - b, y - to, x + b, y - to, x - a, y - at, x + a, y - at, c, c);
        _shape(ot, n, x - a, y + at, x + a, y + at, x - b, y + to, x + b, y + to, c, c);
    }
}

/* A golden cup, 32 wide and 34 high, its middle at x, its foot at y; won 0 = only its shape, dark */
static void _cup(DrawTable *ot, s32 x, s32 y, s32 won) {
    u32 light = won ? RGB(255, 240, 150) : RGB(46, 46, 54), mid = won ? RGB(240, 180, 30) : RGB(34, 34, 42);
    u32 dark = won ? RGB(150, 90, 0) : RGB(24, 24, 30);
    s32 side;

    if (won) {
        _shape(ot, 3, x - 5, y - 30, x - 2, y - 30, x - 4, y - 18, x - 2, y - 17, RGB(255, 255, 235), light); /* it shines */
    }
    _shape(ot, 4, x - 11, y - 34, x + 11, y - 34, x - 10, y - 22, x + 10, y - 22, light, mid);
    _shape(ot, 4, x - 10, y - 22, x + 10, y - 22, x - 3, y - 13, x + 3, y - 13, mid, dark);
    _box(ot, 4, x - 2, y - 13, x + 2, y - 6, mid, dark);
    _shape(ot, 4, x - 4, y - 6, x + 4, y - 6, x - 8, y - 3, x + 8, y - 3, light, mid);
    _box(ot, 4, x - 9, y - 3, x + 9, y, mid, dark);
    for (side = -1; side <= 1; side += 2) { /* the handles */
        _shape(ot, 5, x + side * 11, y - 32, x + side * 16, y - 32, x + side * 11, y - 29, x + side * 13, y - 29, light, mid);
        _shape(ot, 5, x + side * 13, y - 30, x + side * 16, y - 32, x + side * 12, y - 23, x + side * 15, y - 22, mid, mid);
        _shape(ot, 5, x + side * 12, y - 24, x + side * 15, y - 22, x + side * 7, y - 19, x + side * 8, y - 16, mid, dark);
    }
}

/* A picture of what cup c is like, its middle at (x, y), 64 x 76 */
static void _cup_picture(DrawTable *ot, s32 c, s32 x, s32 y, s32 lit, s32 time) {
    static const u32 sky[4][2] = {{RGB(40, 120, 230), RGB(180, 225, 255)}, {RGB(6, 8, 40), RGB(50, 60, 130)},
                                  {RGB(16, 20, 56), RGB(80, 90, 140)}, {RGB(60, 68, 80), RGB(130, 140, 150)}};
    static const u32 snow[4][2] = {{RGB(255, 255, 255), RGB(200, 220, 245)}, {RGB(110, 125, 200), RGB(60, 70, 140)},
                                   {RGB(150, 160, 215), RGB(90, 100, 165)}, {RGB(170, 178, 190), RGB(110, 120, 135)}};
    s32 shade = lit ? 256 : 110, i, px, py;

    for (i = 0; i < 12 && c != 0; i++) { /* stars, snow or rain */
        px = x - 30 + (i * 37 + 11) % 60;
        py = (i * 53 + 7) % 72;
        if (c == 1) {
            _box(ot, 4, px, y - 36 + py / 2, px + 1, y - 35 + py / 2, _shaded(RGB(255, 255, 230), shade), _shaded(RGB(255, 255, 230), shade));
        } else if (c == 2) {
            py = (py + time / 2) % 72;
            _box(ot, 3, px, y - 37 + py, px + 2, y - 35 + py, _shaded(RGB(255, 255, 255), shade), _shaded(RGB(255, 255, 255), shade));
        } else {
            py = (py + time * 5) % 66;
            _shape(ot, 3, px, y - 37 + py, px + 1, y - 37 + py, px - 2, y - 28 + py, px - 1, y - 28 + py, _shaded(RGB(210, 225, 240), shade),
                   _shaded(RGB(160, 180, 205), shade));
        }
    }
    if (c == 0) {
        _disc(ot, 4, x + 16, y - 24, 9, _shaded(RGB(255, 240, 120), shade));
    } else if (c == 1) {
        _disc(ot, 4, x + 16, y - 24, 8, _shaded(RGB(250, 250, 225), shade));
    }
    _shape(ot, 5, x - 32, y + 12, x + 32, y + 2, x - 32, y + 38, x + 32, y + 38, _shaded(snow[c][0], shade), _shaded(snow[c][1], shade));
    _shape(ot, 6, x - 12, y - 16, x - 10, y - 16, x - 18, y - 5, x - 3, y - 5, _shaded(snow[c][0], shade), _shaded(snow[c][0], shade)); /* a mountain's top */
    _shape(ot, 7, x - 12, y - 17, x - 10, y - 17, x - 31, y + 14, x + 14, y + 14, _shaded(sky[c][0], shade / 2), _shaded(sky[c][1], shade * 2 / 3));
    _box(ot, 8, x - 32, y - 38, x + 32, y + 38, _shaded(sky[c][0], shade), _shaded(sky[c][1], shade));
    if (lit) {
        _box(ot, 9, x - 35, y - 41, x + 35, y + 41, RGB(255, 255, 255), RGB(255, 210, 60));
    }
}

static void _small(DrawTable *ot, char *text, s32 y) { /* in the middle, 8 points a letter */
    g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, text, 160 - (s32)strlen(text) * 4, y);
}

/* The four cups. Returns the one that is chosen, or -1 */
static s32 _cups_run(DrawTable *ot) {
    static char *const about[4] = {"In the sun", "At night", "At night, in light snow", "In the rain"};
    static s32 sel;
    s32 time = 0, won = port_cups_won(), i;

    g_OptionsOpen = 1;
    for (;; time++) {
        g_NextPrim = _option_words(ot, g_NextPrim, "CUPS", 0x8A, 0x10, 1);
        for (i = 0; i < 4; i++) {
            _cup_picture(ot, i, -114 + i * 76, 6, i == sel, time);
            _cup(ot, -114 + i * 76, -42, won >> i & 1);
        }
        g_NextPrim = _option_words(ot, g_NextPrim, (char *)port_cup_name(sel), 0xA0 - (s32)strlen(port_cup_name(sel)) * 6, 0xB0, 1);
        _small(ot, about[sel], 0xC4);
        _small(ot, "5 random courses. Tricks and time count", 0xD2);
        MainMenu_EndFrame(ot);
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F);
            g_OptionsOpen = 0;
            return -1;
        }
        if (g_Pad1Pressed & 0x840) {
            Sound_PlayEffect(4, 0x7F);
            g_OptionsOpen = 0;
            return sel;
        }
        if (g_Pad1Pressed & 0xA000) {
            sel = (sel + (g_Pad1Pressed & 0x8000 ? 3 : 1)) % 4;
            Sound_PlayEffect(0, 0x7F);
        }
    }
}

/* The colours of the snow spray and of the board's tracks */
static void _effects_run(DrawTable *ot) {
    static char *const colours[5] = {"OFF", "BLUE", "PINK", "GREEN", "RAINBOW"};
    s32 sel = 0, open = port_cup_prizes(), i, k, y, way;

    for (;;) {
        g_NextPrim = _option_words(ot, g_NextPrim, "EFFECTS", 0x76, 0x20, 1);
        for (i = 0; i < 2; i++) {
            y = 0x58 + i * 0x34;
            g_NextPrim = _option_words(ot, g_NextPrim, i ? "TRACKS" : "SPRAY", 0x30, y, i == sel);
            g_NextPrim = _option_words(ot, g_NextPrim, open ? colours[port_effect(i)] : "LOCKED", 0xA8, y, i == sel && open);
            for (k = 0; k < 16 && open && port_effect(i); k++) { /* the colour itself */
                _box(ot, 3, 8 + k * 6, y - 0x78 + 0x13, 14 + k * 6, y - 0x78 + 0x18, port_effect_shade(port_effect(i), k), port_effect_shade(port_effect(i), k));
            }
        }
        if (open) {
            _small(ot, "Left and right: another colour", 0xC8);
        } else {
            _small(ot, "Win all four cups to unlock them", 0xC8);
        }
        MainMenu_EndFrame(ot);
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F);
            return;
        }
        if (g_Pad1Pressed & 0x5000) {
            sel = !sel;
            Sound_PlayEffect(0, 0x7F);
        }
        way = g_Pad1Pressed & 0x8000 ? -1 : g_Pad1Pressed & 0x2040 ? 1 : 0;
        if (way != 0) {
            Sound_PlayEffect(open ? 3 : 6, 0x7F);
            if (open) {
                port_effect_set(sel, port_effect(sel) + way);
            }
        }
    }
}

/* The challenges, a page for each course */
static void _challenges_run(DrawTable *ot) {
    static s32 course;
    s32 i, k, done, x, way;

    for (;;) {
        done = port_challenges_done(course);
        g_NextPrim = _option_words(ot, g_NextPrim, "CHALLENGES", 0x64, 0x18, 1);
        for (i = 0; i < 10; i++) { /* all the courses: what is done there */
            x = -117 + i * 24;
            for (k = 0; k < 3; k++) {
                u32 c = port_challenges_done(i) >> k & 1 ? RGB(60, 230, 70) : RGB(52, 52, 62);

                _box(ot, 3, x + k * 6, -70, x + 5 + k * 6, -62, c, _shaded(c, 180));
            }
            if (i == course) {
                _box(ot, 4, x - 3, -73, x + 20, -59, RGB(255, 255, 255), RGB(255, 210, 60));
                _box(ot, 4, x - 2, -72, x + 19, -60, 0, 0);
            }
        }
        _small(ot, port_challenge_course(course), 0x54);
        for (i = 0; i < 3; i++) {
            u32 c = done >> i & 1 ? RGB(60, 230, 70) : RGB(52, 52, 62);

            _box(ot, 3, -0x78, -0x0E + i * 0x18, -0x6E, -0x04 + i * 0x18, c, _shaded(c, 180));
            g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, port_challenge_text(course, i), 0x3A, 0x6B + i * 0x18);
        }
        _small(ot, done == 7 ? "Its board is yours: under CUSTOM" : "All three win this course's board", 0xC0);
        _small(ot, "Play them in free style", 0xCE);
        MainMenu_EndFrame(ot);
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F);
            return;
        }
        way = g_Pad1Pressed & 0x9000 ? 9 : g_Pad1Pressed & 0x6000 ? 1 : 0;
        if (way != 0) {
            course = (course + way) % 10;
            Sound_PlayEffect(0, 0x7F);
        }
    }
}
