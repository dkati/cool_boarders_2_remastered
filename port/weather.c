/* Weather for the ten courses: sunny, light snow, heavy snow or rain, and the time of day: day, sunset or night. Both are
 * chosen for each course in cb2.ini (the workshop has a page for each) or at random for each race. They are only seen and
 * heard: speed, grip and records stay the same.
 *
 * What falls is made here, around the camera, and goes into the race's drawing table (port_weather_view). The light and
 * the haze are in gpu.c (the colours) and video_shaders.h (by distance; only with graphics=modern), as weather_look()
 * says. The rain's sound is mixed in by sound.c. Nothing here uses the game's random numbers or memory. */
#include "runtime.h"
#include "big_buffer.h"
#include "weather.h"
#include "cups.h"
#include "endless.h"
#include <math.h>
#include <string.h>
#include <time.h>

extern int opt_effect_volume; /* settings.c: steps of 5 percent */

enum { VIEWS = 2, MOST = 2600, FREEZING_POINT = 6, STEPS_IN = 20 };
enum { MOVES, STILL, BETWEEN }; /* a moment of the race; paused; the picture between two moments (between.c) */

static s32 weather; /* of the race that runs: 0 = none, else WEATHER_... but not RANDOM */
static s32 where;   /* its course */
static s32 hour;    /* 0 = as the course has it, else TIME_DAY... */

enum { SUNSET_DOWNHILL = 1 };
static s32 own_hour(void) { return where == FREEZING_POINT ? TIME_NIGHT : where == SUNSET_DOWNHILL ? TIME_SUNSET : TIME_DAY; }
static float facing; /* where the sun or the moon is: near the way the course begins */
static s32 faced;    /* that is known */
static s32 hour_now(void) { return hour ? hour : own_hour(); }

static u32 seed = 1;
static u32 any(void) /* 0-32767 */
{
    seed = seed * 1103515245u + 12345u;
    return seed >> 16 & 0x7FFF;
}
static float between(float a, float b) { return a + (b - a) * (float)any() / 32767; }

/* ---- what falls ------------------------------------------------------------ */
/* The space of the flakes is half the race's, as that of the game's own (src/ovl/shared/Snowfall_Draw.c), y down */
typedef struct {
    int count;
    float fall, wind, sway;   /* in a moment (1/30 s): down, aside, and how far it is blown to and fro */
    float half0, half1;       /* half the width of a flake */
    float open;               /* the part of a moment for which it is seen: how long the line is */
    u32 colour;
    float alpha;
} Falls;
static const Falls falls[] = {
    [WEATHER_LIGHT_SNOW] = {1500, 11, 1.5f, 1.5f, 0.8f, 1.8f, 0.2f, 0xFFFFFF, 0.95f},
    [WEATHER_HEAVY_SNOW] = {2600, 17, 13, 7, 0.9f, 2.6f, 0.2f, 0xFFFFFF, 1},
    [WEATHER_RAIN] = {1800, 170, 14, 4, 0.4f, 0.7f, 0.5f, 0xF5E6DA, 0.75f},
};
static struct { float x, y, z, size, wave, box; } *flakes; /* MOST of them: a place in a box that repeats */
static struct {
    float at[3];   /* how far all have moved */
    float go[3];   /* in the last moment */
    float outside; /* 0-1: the sky is seen from here, not from inside a tunnel */
    float step;
} views[VIEWS];

static void make_flakes(void)
{
    if (!flakes)
        flakes = big_buffer(MOST * sizeof *flakes);
    for (int i = 0; i < MOST; i++) {
        flakes[i].box = i % 5 < 2 ? 800 : 2000; /* some of them always near */
        flakes[i].x = between(0, flakes[i].box);
        flakes[i].y = between(0, flakes[i].box);
        flakes[i].z = between(0, flakes[i].box);
        flakes[i].size = between(0, 1);
        flakes[i].wave = between(0, 6.283f);
    }
    memset(views, 0, sizeof views);
    for (int i = 0; i < VIEWS; i++)
        views[i].outside = -1; /* not known yet */
}

static s32 cup = -1;
void port_weather_cup(s32 contest) { cup = port_cup_of(contest); } /* before port_weather_start */

/* A race on this course begins; -1: what comes now has no weather */
void port_weather_start(s32 course)
{
    static int last, last_hour;
    weather = hour = faced = 0;
    if (course < 0 || course >= COURSES_WITH_WEATHER)
        return;
    where = course;
    static const u8 of_cups[CUPS][2] = {{WEATHER_SUNNY, TIME_DAY}, {WEATHER_SUNNY, TIME_NIGHT}, {WEATHER_LIGHT_SNOW, TIME_NIGHT}, {WEATHER_RAIN, TIME_DAY}};
    weather = cup >= 0 ? of_cups[cup][0] : port_endless() ? WEATHER_RANDOM : opt_weather[course];
    if (seed == 1)
        seed = (u32)time(NULL) * 2654435761u | 2;
    make_flakes();
    if (weather == WEATHER_RANDOM) /* not the same twice */
        do
            weather = WEATHER_SUNNY + (s32)(any() >> 4) % 4;
        while (weather == last);
    last = weather;
    hour = cup >= 0 ? of_cups[cup][1] : port_endless() ? TIME_RANDOM : opt_time[course];
    if (hour == TIME_RANDOM)
        do
            hour = TIME_DAY + (s32)(any() >> 4) % 3;
        while (hour == last_hour);
    last_hour = hour;
    if (hour == TIME_ORIGINAL || hour == own_hour())
        hour = 0;
}

void *port_weather_state(void) { return &weather; } /* Race_Loop.c: a saved state has them too */
void *port_hour_state(void) { return &hour; }

static float wrap(float v, float box)
{
    v = fmodf(v, box);
    return (v < 0 ? v + box : v) - box / 2;
}

/* ---- the sun, the moon and the stars ----------------------------------------- */
static Flake *round_light(Flake *p, u32 *org, s32 place, float x, float y, float half, u32 colour, float alpha)
{
    u32 xy = (u32)(u16)(s16)lrintf(x) | (u32)(u16)(s16)lrintf(y) << 16;
    *p = (Flake){(org[place] & 0xFFFFFF) | 5u << 24, colour | (u32)FLAKE_CODE << 24, {xy, xy, xy, xy}, FLAKE_MARK, x, y, x, y, half, alpha};
    org[place] = (u32)(uptr)p & 0xFFFFFF;
    return p + 1;
}

/* Where a place in the sky is on the screen: across and up, in radians. 0 = not on it */
static int in_the_sky(const float *turn, float h, float across, float up, float *x, float *y)
{
    float d[3] = {sinf(across) * cosf(up), -sinf(up), cosf(across) * cosf(up)}, v[3];
    for (int k = 0; k < 3; k++)
        v[k] = turn[k * 3] * d[0] + turn[k * 3 + 1] * d[1] + turn[k * 3 + 2] * d[2];
    if (v[2] < 0.05f)
        return 0;
    *x = v[0] * h / v[2];
    *y = v[1] * h / v[2];
    return fabsf(*x) < 300 && fabsf(*y) < 200;
}

static Flake *lights_of_the_sky(Flake *p, u32 *org, s32 length, const float *turn, float h, float step)
{
    s32 now = hour_now(), place = (1 << length) - 1 - 1; /* right before the sky itself */
    float clear = weather == WEATHER_HEAVY_SNOW ? 0 : weather == WEATHER_RAIN ? 0.1f : weather == WEATHER_LIGHT_SNOW ? 0.6f : 1, x, y;
    if (!faced) {
        faced = 1;
        facing = atan2f(turn[6], turn[8]) + (where & 1 ? 0.3f : -0.3f);
    }
    if (now == TIME_NIGHT) { /* (what is put in last is drawn first) */
        if (clear > 0.2f && in_the_sky(turn, h, facing, 0.40f, &x, &y)) {
            p = round_light(p, org, place, x + 4, y - 3, 11, 0xE0D8C8, 0.25f * clear); /* a grey patch on it */
            p = round_light(p, org, place, x, y, 19, 0xF4FAFF, clear);
            p = round_light(p, org, place, x, y, 70, 0xC89070, 0.35f * clear); /* (blue, green, red) */
        }
        u32 s = 7;
        for (int i = 0; i < 420 && clear > 0.2f; i++) {
            float r[4];
            for (int k = 0; k < 4; k++) {
                s = s * 1103515245u + 12345u;
                r[k] = (float)(s >> 16 & 0x7FFF) / 32767;
            }
            if (!in_the_sky(turn, h, r[0] * 6.2832f, 0.28f + r[1] * r[1] * 1.2f, &x, &y))
                continue;
            float size = 0.35f + r[2] * r[2] * r[2] * 0.75f, blink = 0.8f + 0.2f * sinf(step * 0.13f + (float)i);
            p = round_light(p, org, place, x, y, size, i % 5 ? 0xFFF4E8 : 0xC8E0FF, (0.45f + 0.55f * r[3]) * blink * clear);
        }
    } else if (now == TIME_SUNSET && hour && clear > 0.2f && in_the_sky(turn, h, facing, 0.30f, &x, &y)) {
        p = round_light(p, org, place, x, y, 22, 0xC8F0FF, clear);
        p = round_light(p, org, place, x, y, 100, 0x60A8FF, 0.6f * clear);
    }
    return p;
}

/* One view of the race: what falls into its drawing table. m: the view's turn; h: the distance to the screen;
 * dx, dy, dz: how far the rider has moved in this moment; next: where packets go, with room for so many
 * bytes.
 * Returns 0 if the weather is the course's own, which the game draws */
s32 port_weather_view(u32 *org, s32 length, const s16 *m, s32 h, s32 dx, s32 dy, s32 dz, s32 who, s32 how, s32 outside, u8 **next, s32 room)
{
    if (weather <= WEATHER_RANDOM || weather > WEATHER_RAIN)
        return 0;
    const Falls *f = &falls[weather];
    who = who == 1;
    if (views[who].outside < 0)
        views[who].outside = (float)!!outside;
    if (how == MOVES) {
        float to = views[who].outside + (outside ? 1.0f : -1.0f) / STEPS_IN, t = views[who].step += 1;
        views[who].outside = to < 0 ? 0 : to > 1 ? 1 : to;
        float gust = 1 + 0.5f * sinf(t * 0.021f) + 0.3f * sinf(t * 0.057f);
        views[who].go[0] = f->wind * gust - (float)dx / 2;
        views[who].go[1] = f->fall - (float)dy / 2;
        views[who].go[2] = f->wind * 0.5f * gust - (float)dz / 2;
        for (int k = 0; k < 3; k++) /* (the boxes' sizes both fit into this: no flake jumps) */
            views[who].at[k] = fmodf(views[who].at[k] + views[who].go[k], 40000);
    }
    if (views[who].outside <= 0)
        return weather != WEATHER_ORIGINAL;
    const float *go = views[who].go;
    float back = how == BETWEEN ? 0.5f : 0, step = views[who].step - back, turn[9];
    for (int k = 0; k < 9; k++)
        turn[k] = (float)m[k] / 4096;
    Flake *p = (Flake *)(void *)*next;
    room -= 0x4000; /* for the riders and the panels that come after */
    if (outside && room >= 0x8000)
        p = lights_of_the_sky(p, org, length, turn, (float)h, step);
    room -= (s32)((u8 *)p - *next);
    for (int i = 0; i < f->count && room >= (s32)sizeof *p; i++) {
        float box = flakes[i].box, sway = f->sway * 4 * sinf(step * 0.09f + flakes[i].wave), v[2][3], s[2][2];
        float at[3] = {wrap(flakes[i].x + views[who].at[0] - back * go[0] + sway, box),
                       wrap(flakes[i].y + views[who].at[1] - back * go[1], box),
                       wrap(flakes[i].z + views[who].at[2] - back * go[2], box)};
        int seen = 1;
        for (int e = 0; e < 2 && seen; e++) { /* the line's end and, before it, its beginning */
            float a[3];
            for (int k = 0; k < 3; k++)
                a[k] = at[k] - (e ? f->open * go[k] : 0);
            for (int k = 0; k < 3; k++)
                v[e][k] = turn[k * 3] * a[0] + turn[k * 3 + 1] * a[1] + turn[k * 3 + 2] * a[2];
            if (v[e][2] < 40) {
                seen = 0;
                break;
            }
            s[e][0] = v[e][0] * (float)h / v[e][2];
            s[e][1] = v[e][1] * (float)h / v[e][2];
        }
        if (!seen || fabsf(s[0][0]) > 240 || fabsf(s[0][1]) > 135)
            continue;
        float z = v[0][2], half = (f->half0 + (f->half1 - f->half0) * flakes[i].size) * (float)h / z;
        float edge = (box / 2 - z) / (box / 8), near = (z - 40) / 80;
        float alpha = f->alpha * views[who].outside * (edge < 0 ? 0 : edge < 1 ? edge : 1) * (near < 1 ? near : 1);
        if (half < 0.35f) /* it would flicker: as wide as that, and fainter */
            alpha *= half / 0.35f, half = 0.35f;
        if (alpha < 0.02f)
            continue;
        s32 place = (s32)(z / 4) >> (12 - length);
        if (place < 1 || place >= 1 << length)
            continue;
        u32 xy = (u32)(u16)(s16)lrintf(s[0][0]) | (u32)(u16)(s16)lrintf(s[0][1]) << 16;
        *p = (Flake){org[place] & 0xFFFFFF, f->colour | (u32)FLAKE_CODE << 24, {xy, xy, xy, xy}, FLAKE_MARK,
                     s[1][0], s[1][1], s[0][0], s[0][1], half, alpha};
        p->tag |= 5u << 24;
        org[place] = (u32)(uptr)p & 0xFFFFFF;
        p++;
        room -= (s32)sizeof *p;
    }
    *next = (u8 *)p;
    return weather != WEATHER_ORIGINAL;
}

/* ---- the light and the haze ------------------------------------------------- */
const WeatherLook *weather_look(void)
{
    static const WeatherLook looks[] = {
        [WEATHER_ORIGINAL] = {.tint = {1, 1, 1}},
        [WEATHER_SUNNY] = {.tint = {1.08f, 1.07f, 1.03f}, .haze = {1, 1, 1}},
        [WEATHER_LIGHT_SNOW] = {.tint = {0.93f, 0.95f, 1}, .haze = {0.80f, 0.85f, 0.92f}, .start = 3000, .thick = 1.0f / 22000, .most = 0.6f, .sky = 0.3f},
        [WEATHER_HEAVY_SNOW] = {.tint = {0.80f, 0.83f, 0.90f}, .haze = {0.72f, 0.76f, 0.82f}, .start = 1200, .thick = 1.0f / 7000, .most = 0.97f, .sky = 0.9f},
        [WEATHER_RAIN] = {.tint = {0.58f, 0.63f, 0.72f}, .haze = {0.36f, 0.40f, 0.46f}, .start = 2000, .thick = 1.0f / 13000, .most = 0.9f, .sky = 0.8f},
    };
    /* Another time of day than the course's own: its light, what it makes of the haze, and the sky */
    static const struct { float tint[3], haze[3], top[3], low[3], plain, by_light; } hours[] = {
        [TIME_DAY] = {{1, 1, 1}, {1, 1, 1}, {0.16f, 0.36f, 0.74f}, {0.78f, 0.88f, 1}, 0.45f, 0.75f},
        [TIME_SUNSET] = {{1.02f, 0.83f, 0.77f}, {1, 0.74f, 0.64f}, {0.36f, 0.27f, 0.52f}, {1, 0.56f, 0.30f}, 0.45f, 0.95f},
        [TIME_NIGHT] = {{0.31f, 0.38f, 0.58f}, {0.22f, 0.27f, 0.42f}, {0.03f, 0.05f, 0.13f}, {0.10f, 0.15f, 0.32f}, 0.45f, 0.95f},
    };
    static WeatherLook now;
    s32 own = own_hour(), is = hour_now();
    if (weather <= WEATHER_RANDOM || weather > WEATHER_RAIN || (weather == WEATHER_ORIGINAL && !hour))
        return NULL;
    float k = views[0].outside > views[1].outside ? views[0].outside : views[1].outside;
    k = k < 0 ? 1 : k;
    now = looks[weather];
    if (hour && !now.most) /* a little of it, so that what is far away has the colour of the sky */
        now.start = 4000, now.thick = 1.0f / 25000, now.most = 0.45f;
    for (int i = 0; i < 3; i++) {
        float light = 1, rider = 1;
        if (is == TIME_NIGHT) /* it is dark already */
            now.tint[i] = weather == WEATHER_SUNNY ? 1 : 1 + (now.tint[i] - 1) * 0.5f;
        if (hour) {
            static const float by_day[][3] = {[TIME_DAY] = {1, 1, 1}, [TIME_SUNSET] = {0.97f, 0.92f, 0.96f}, [TIME_NIGHT] = {0.62f, 0.62f, 0.68f}};
            light = hours[is].tint[i] / by_day[own][i]; /* how light the course's own pictures are made */
            rider = hours[is].tint[i] / by_day[own == TIME_NIGHT ? TIME_DAY : own][i];
            now.top[i] = hours[is].top[i];
            now.low[i] = hours[is].low[i];
            now.haze[i] = weather > WEATHER_SUNNY ? now.haze[i] * hours[is].haze[i] : now.low[i];
        } else if (is == TIME_NIGHT) {
            now.haze[i] *= 0.3f;
        }
        now.rider[i] = (1 + (now.tint[i] - 1) * k) * (1 + (rider - 1) * (0.4f + 0.6f * k));
        now.tint[i] = (1 + (now.tint[i] - 1) * k) * (1 + (light - 1) * (0.4f + 0.6f * k)); /* inside less of it */
    }
    if (hour) {
        now.plain = own == TIME_NIGHT ? 1 : hours[is].plain; /* that sky is black */
        now.by_light = own == TIME_NIGHT ? 0 : hours[is].by_light;
        now.dyed = 1;
    }
    now.most *= k;
    return &now;
}

/* ---- the sound of the rain ---------------------------------------------------- */
static volatile int raining; /* samples until it stops if the race does not say again that it rains */
static volatile float rain_level;

void port_weather_heard(s32 who) /* a moment of the race has passed */
{
    if (weather != WEATHER_RAIN)
        return;
    rain_level = 0.25f + 0.75f * (views[who == 1].outside < 0 ? 1 : views[who == 1].outside); /* faint inside */
    raining = 44100 / 5;
}

void weather_sound(int *left, int *right)
{
    static float loud, low[2][3], drop[2], drop_at[2], drop_step[2];
    static u32 noise = 1;
    float want = raining > 0 ? rain_level * (float)opt_effect_volume / 20 : 0;
    if (raining > 0)
        raining--;
    loud += (want - loud) * 0.0001f;
    if (loud < 0.001f && want == 0)
        return;
    int *out[2] = {left, right};
    for (int i = 0; i < 2; i++) {
        noise = noise * 1664525u + 1013904223u;
        float n = (float)(s32)noise / 2147483648.0f;
        low[i][0] += (n - low[i][0]) * 0.45f;              /* the hiss, not too sharp */
        low[i][1] += (low[i][0] - low[i][1]) * 0.07f;      /* (what is low is taken out of it) */
        low[i][2] += (n - low[i][2]) * 0.012f;             /* and the rumble of the rain further away */
        if ((noise >> 8) % 1500 == 0 && drop[i] < 0.05f) { /* a drop near the ear */
            drop[i] = 0.3f + (float)(noise >> 20 & 255) / 400;
            drop_at[i] = 0;
            drop_step[i] = 0.15f + (float)(noise >> 12 & 255) / 900;
        }
        drop_at[i] += drop_step[i];
        drop[i] *= 0.992f;
        float s = (low[i][0] - low[i][1]) * 4200 + low[i][2] * 9000 + sinf(drop_at[i]) * drop[i] * 1500;
        *out[i] += (int)(s * loud);
    }
}
