/* The picture through Direct3D 11 (video.c). gpu.c tells it everything that it draws itself. */
#ifndef VIDEO_H
#define VIDEO_H
#include "runtime.h"
#include "weather.h"

typedef struct {
    float x, y;    /* in VRAM, with a fraction if it is known */
    float w;       /* distance, for textures in perspective; 1 = flat */
    u32 rgb;
    float u, v;
    float z;       /* depth 0-1 for the depth test (VideoPrim depth), else 0 */
} VideoVtx;

typedef struct {                /* how a primitive is drawn */
    int x0, y0, x1, y1;         /* drawing area, inclusive */
    int textured, raw, semi;    /* semi: half transparent, with texpage's kind */
    u32 texpage, clut, window;  /* as in the GPU's commands */
    int grow;                   /* a triangle of a course: close the gaps to its neighbours */
    int soft;                   /* VIDEO_SOFT_... << 8 | its number, or 0 (gpu.c, port_soft) */
    int depth;                  /* a face of a rider: drawn where nothing of a rider is nearer (z of the corners) */
    int shape;                  /* from the 3D maths (a course, a rider): its edges are smoothed */
    int weather;                /* VIDEO_HAZY: the weather's haze is over it, by its distance; VIDEO_SKY; VIDEO_FLAKE: a
                                   line with round soft ends: u along, v across in halves of its width, window its length * 256 */
} VideoPrim;
enum { VIDEO_HAZY = 1, VIDEO_SKY, VIDEO_FLAKE, VIDEO_TRACK }; /* TRACK: a board's: v -1 to 1 across it, u 1 = it has a colour */
enum { VIDEO_SOFT_SPRAY = 0x5A, VIDEO_SOFT_SHADOW = 0x5B }; /* a puff of snow, a rider's shadow: soft edges */

extern int video_renders; /* the primitives are wanted */

/* cb2.ini (settings.c) */
extern int opt_graphics, opt_resolution, opt_smooth, opt_smooth_edges, opt_effect, opt_fullscreen, opt_wide;
enum { GRAPHICS_MODERN, GRAPHICS_PS1 };
enum { EFFECT_NONE, EFFECT_SCANLINES, EFFECT_CRT };

int video_start(void *window, int warp); /* 0 = no Direct3D. warp: Windows' own software renderer (tests) */
void video_resize(int w, int h);         /* of the window */
void video_options(void);                /* an option has changed */

void video_triangle(const VideoVtx *v, const VideoPrim *p);
void video_quad(const VideoVtx *v, const VideoPrim *p); /* corners: 0 1 / 2 3 */
void video_fill(int x, int y, int w, int h, u32 rgb);
void video_touch(int x, int y, int w, int h);           /* this part of VRAM has changed */
void video_loaded(int x, int y, int w, int h);          /* a picture came from the game into VRAM */
void video_copied(int sx, int sy, int x, int y, int w, int h);

/* Clothes of the player's own in full colours and SHARP times as fine (clothes_sharp) over a rider's picture that is now at
   x, y of VRAM, 128 x 256 points of 4 bits or 8 (deep). They are seen for as long as it stays there */
enum { SHARP = 8 };
int video_has_clothes(void); /* can they be shown? */
void video_clothes(int x, int y, int deep, const u8 *rgba);

/* HD pictures (hd_pictures.c): finer versions of the game's flat pictures (menus, the race screen), each known by a
   fingerprint of the colours it shows. cb2.ini: high_quality (use them, with three others), save_pictures (keep the game's in textures\dump) */
extern int opt_hd_pictures, opt_save_pictures;
enum { VIDEO_KEY_DIGITS = 16 };
void hd_look(void);                                  /* look into the folder again */
int hd_any(void);                                    /* is there one at all? */
int hd_known(u64 key);                               /* is there one for this fingerprint? */
/* a piece of a course picture in the names (after @) that has this page, palette and edge in it: 1, and its edge */
int hd_place(u32 page, u32 clut, const u32 *edge, u32 *piece, int *from);
int hd_place_at(int i, u32 *page, u32 *clut, u32 *edge); /* piece i of them; 0 = there is none */
u8 *hd_load(u64 key, int *w, int *h);                /* its points, RGBA premultiplied; free() them */
void hd_dump(u64 key, const u8 *rgba, int w, int h); /* keep the game's picture */

void video_wide(int y);
void video_weather(const WeatherLook *l); /* the haze of the frame that is drawn from now on; NULL = none */
void video_frame_done(void);
int port_side_room(void);
s32 port_view_shift(s32 x, s32 w);

void video_state(int *v, int loaded);                    /* state.c */
/* Words over the picture: a message for a moment; the sign of fast forward until its pixels are NULL */
enum { WORDS_MESSAGE, WORDS_FAST };
void video_words(int place, const u32 *pixels, int w, int h);

/* Show the w x h picture at x, y of VRAM; pixels: show these instead */
void video_show(int x, int y, int w, int h, const u32 *pixels);
void video_read(int x, int y, int w, int h, u32 *out, int *scale); /* what has been drawn (tests) */
void video_read_window(u32 *out); /* what is shown (tests) */
#endif
