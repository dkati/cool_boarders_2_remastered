/* The boards' tracks in the snow (tracks.c) */
#ifndef TRACKS_H
#define TRACKS_H
extern int opt_tracks; /* settings.c: board_tracks */

/* The colours that the cups' prizes give to the spray and to the tracks */
enum { EFFECT_OFF, EFFECT_BLUE, EFFECT_PINK, EFFECT_GREEN, EFFECT_RAINBOW, EFFECTS };
unsigned effect_colour(int kind, float along);
int port_track_colour(void); /* the player's: one of these */

/* A stretch of a track, as it is in the race's packets: for the GPU a quad of one colour, here what it really is */
enum { TRACK_CODE = 0x2B, TRACK_MARK = 0x4B415254 };
typedef struct {
    unsigned tag, code, xy[4];  /* 5 words for the GPU */
    unsigned mark;
    unsigned colour;            /* 0xBBGGRR; 0 = only darker than the snow */
    float x[4], y[4], z[4];     /* its corners, from the middle of the screen, and how far away they are */
    float alpha;
} Track;
#endif
