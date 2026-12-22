/* The page of the guide: how to do the tricks, and how to unlock everything. All of it is from the
 * game's code: the grabs' buttons from Rider_Init, spins and flips from Rider_Move and Rider_WindSpins, points from
 * Trick_CountPoints, names from Trick_GetName; the riders from End_ShowPrize, Run_EnterRecords and Park_Finish,
 * the boards from Run_EnterRecords, the courses from Champ_ShowResults */
#define UNICODE
#include <windows.h>
#include <windowsx.h>
#include <stdio.h>
#include <stdlib.h>
#include "editor.h"
#include "look.h"
#include "../port/controls.h"
#include "../port/challenges.h"

#define CHALLENGE(course, t0, k0, n0, t1, k1, n1, t2, k2, n2) {L"" course, L"" t0 L"  \x2022  " t1 L"  \x2022  " t2, NULL, {0}},

enum { NAV = 10, RIDER = 11 };
enum { RIDER_W = 192, RIDER_H = 250 };

/* keys: the controller's buttons with spaces between them; + is drawn as it is. The keyboard's are found with them */
/* trick: what the rider shows when the line is clicked */
typedef struct { const wchar_t *text, *hint, *keys; Trick trick; } Line;
typedef struct { const wchar_t *name, *about; Line line[17]; } Part;
static const Part parts[] = {
    {L"Grabs", L"In the air, press these quickly one after the other and hold the last one. Let go before you land, or you fall", {
        {L"Shifty", L"50 points", L"L1", {TRICK_JUMP, SHIFTY, 0, 0, 0}},
        {L"Shuffle", L"100 points", L"L1 L2", {TRICK_JUMP, SHUFFLE_GRAB, 0, 0, 0}},
        {L"Mute Grab", L"100 points", L"Up R1", {TRICK_JUMP, MUTE, 0, 0, 0}},
        {L"Indy Grab", L"100 points", L"Up R2", {TRICK_JUMP, INDY, 0, 0, 0}},
        {L"Lien Air", L"80 points", L"Down R1", {TRICK_JUMP, LIEN, 0, 0, 0}},
        {L"Stalefish", L"100 points", L"Down R2", {TRICK_JUMP, STALEFISH, 0, 0, 0}},
        {L"Method", L"80 points", L"Down L2", {TRICK_JUMP, METHOD, 0, 0, 0}},
        {L"Stiffie", L"130 points", L"Up R1 L2", {TRICK_JUMP, STIFFIE, 0, 0, 0}},
        {L"Indy Nosebone", L"140 points", L"Up R2 L2", {TRICK_JUMP, NOSEBONE, 0, 0, 0}},
        {L"Tweak", L"150 points", L"Down R1 L1", {TRICK_JUMP, TWEAK, 0, 0, 0}},
        {L"Melancholy", L"135 points", L"Down R1 L2", {TRICK_JUMP, MELANCHOLY, 0, 0, 0}},
        {L"Nose Grab", L"130 points", L"Up Up R1", {TRICK_JUMP, NOSE_GRAB, 0, 0, 0}},
        {L"Tail Grab", L"125 points", L"Down Down R2", {TRICK_JUMP, TAIL_GRAB, 0, 0, 0}},
        {L"Japan Air", L"110 points. New: not in the PS1 game", L"Up L1", {TRICK_JUMP, JAPAN_AIR, 0, 0, 0}},
        {L"Rocket Air", L"120 points. New: not in the PS1 game", L"Up L2", {TRICK_JUMP, ROCKET_AIR, 0, 0, 0}},
        {L"Roast Beef", L"110 points. New: not in the PS1 game", L"Down L1", {TRICK_JUMP, ROAST_BEEF, 0, 0, 0}},
        {L"Crail", L"130 points. New: not in the PS1 game", L"Up Up R2", {TRICK_JUMP, CRAIL, 0, 0, 0}}}},
    {L"Spins and flips", L"You prepare them on the snow, before the jump, riding fast enough. Rodeo and Cork: new, not in "
                        L"the half pipe", {
        {L"Jump", L"Hold it to crouch, let go to jump", L"X", {TRICK_JUMP, 0, 0, 0, 0}},
        {L"Spin", L"Hold both, then let go of X. The longer you hold them, the more you turn. 50 points for every 180 degrees",
         L"X + Left/Right", {TRICK_JUMP, 0, 0, 2, 0}},
        {L"Flip", L"The same with Up: you turn over forwards. 200 points for each", L"X + Up", {TRICK_JUMP, 0, 0, 0, 1}},
        {L"BackFlip", L"The same with Down: you turn over backwards. 200 points for each", L"X + Down", {TRICK_JUMP, 0, 0, 0, -1}},
        {L"Misty", L"A flip and a spin in one jump: hold Up or Down together with Left or Right. 50 points extra",
         L"X + Up/Down + Left/Right", {TRICK_JUMP, 0, 0, 2, 1}},
        {L"Wind up", L"Turns you half as much again. Hold X and one side, tap the other side, press the first side again and "
                     L"let go of X at once. Here for a spin to the right", L"X + Right Left Right", {TRICK_JUMP, 0, 0, 3, 0}},
        {L"Corkscrew", L"A Misty with a wind up. 100 points extra instead of 50", NULL, {TRICK_JUMP, 0, 0, 3, 1}},
        {L"Rodeo", L"Like the Misty, with Circle: hold X, Circle and Down (with Left or Right for the side; Down alone turns to the right), then let "
                   L"go of X. It starts as you take off and goes on until you land. You flip over backwards, as fast as the game's flips, and turn one and a half times round for each flip. "
                   L"Land after one flip: Rodeo 540, 450 points, riding the other way (fakie). After two: Double Rodeo 1080, "
                   L"900 points; three: Triple Rodeo 1620", L"X + Circle + Down", {TRICK_JUMP, 0, 0, 3, -1}},
        {L"Cork", L"Like the Spin, with Circle: hold X, Circle and Left or Right, then let go of X. With Circle held the game's own spin or flip is not prepared. You spin to that side, as fast as the game's spins, "
                  L"while you lean over: your head below your feet at 360, upright again by 720, and so on. 100 points for "
                  L"every 180 degrees: Cork 540 is 300, Cork 720 is 400. Two times over is a Double Cork",
         L"X + Circle + Left/Right", {TRICK_JUMP, 0, 0, 4, 0}},
        {L"Rodeo and Cork timing", L"How long you crouch sets how fast you turn, and the jump how long you fly: hold just long enough to be "
                    L"upright again when you land. A Rodeo lands within a quarter turn of a whole flip, a Cork when it leans "
                    L"less than 90 degrees, so a Cork 1080 (on its side) falls. A short hold on a big jump: a slow Rodeo 540", NULL,
         {TRICK_JUMP, 0, 0, 3, -1}},
        {L"Grabs in a Rodeo or Cork", L"While it turns, grab as usual. Hold any grab while it turns and its points are 1.5 times; change "
                            L"to a second, different grab while it still turns and they are doubled. The grabs' own points are "
                            L"added on top. Example: a Double Rodeo 1080 with two grabs is 900 x 2 = 1800 points", NULL,
         {TRICK_JUMP, ROCKET_AIR, 0, 3, -1}},
        {L"Landing a Rodeo or Cork", L"Let go of the grab before you land, as always. Land on your side or upside down and you fall and lose "
                     L"the points. In the Big Air contest its points are under SPIN", NULL, {TRICK_JUMP, 0, 0, 3, -1}}}},
    {L"On the snow", L"Hold Circle and press a direction as you ride. The points go to your last jump, or to the first one. New: not in the PS1 game. Not in the half pipe", {
        {L"Nose Press", L"You ride on the front of the board, its back in the air: 30 points for every second you hold it, up to 125", L"Circle + Up",
         {TRICK_SNOW, NOSE_PRESS, 0, 0, 0}},
        {L"Tail Press", L"The same on the back of the board", L"Circle + Down", {TRICK_SNOW, TAIL_PRESS, 0, 0, 0}},
        {L"Butter 360", L"Turns you round once on the front of the board: 75 points",
         L"Circle + Left/Right", {TRICK_SNOW, BUTTER_SPIN, 0, 2, 0}}}},
    {L"More tricks", L"These can go together with the grabs, spins and flips", {
        {L"Two grabs in one jump", L"Do a second grab while you still hold the first. The second one gives half as many points again. "
                                   L"The name is then for example \"Mute Grab to Method\"", NULL, {TRICK_JUMP, MUTE, METHOD, 0, 0}},
        {L"Fakie", L"Turns you round on the snow, so that you ride with the other foot in front. A trick from there gives 40 points more",
         L"L1 / R1", {TRICK_ROUND, 0, 0, 0, 0}},
        {L"BackSide", L"A spin to the right, or to the left when you ride fakie. 30 points extra", L"X + Right", {TRICK_BACKSIDE, 0, 0, 1, 0}},
        {L"Rail slide", L"Press one of them as you ride or jump onto a rail. Left and Right keep your balance, and L1 or R1 takes you off again",
         L"L1 / R1", {TRICK_RAIL, 0, 0, 0, 0}},
        {L"A good landing", L"Your board must point where you are going, and you must not be upside down. "
                            L"After a spin, the straighter you land, the more points: up to 150", NULL, {0}},
        {L"More points", L"Ride fast, jump far and hold your grab for long. All of that counts too", NULL, {0}}}},
    {L"Half pipe", L"The grabs are the same. The judges call flips by other names, and they give more points for turning", {
        {L"Spin", L"The first 180 degrees give nothing, as you need them to ride back. 100 points for each 180 after them, "
                  L"a little less after 900", L"X + Left/Right", {TRICK_PIPE, 0, 0, 2, 0}},
        {L"JohanFlip", L"A flip forwards. 400 points", L"X + Up", {TRICK_PIPE, 0, 0, 0, 1}},
        {L"BackFlip", L"A flip backwards. 400 points", L"X + Down", {TRICK_PIPE, 0, 0, 0, -1}},
        {L"McTwist", L"A flip backwards with a spin to the right", L"X + Down + Right", {TRICK_PIPE_LEFT, 0, 0, 2, -1}},
        {L"Crippler", L"A flip backwards with a spin to the left", L"X + Down + Left", {TRICK_PIPE_RIGHT, 0, 0, 2, -1}},
        {L"JohanTwist", L"A flip forwards with a spin to either side", L"X + Up + Left/Right", {TRICK_PIPE, 0, 0, 2, 1}},
        {L"Rodeo and Cork", L"The same as in big air, also here: X + Circle + Down or Left/Right in the crouch. The judges count a "
                            L"Rodeo as a flip and a Cork as a spin. The walls are short jumps: crouch long, from the flat, "
                            L"to turn fast enough", L"X + Circle + Down", {TRICK_PIPE, 0, 0, 3, -1}},
        {L"FS and BS in the list", L"The list of your tricks at the left names a spin FS (frontside) or BS (backside), "
                                   L"so the two are different tricks there", NULL, {TRICK_PIPE, 0, 0, 2, 0}},
        {L"Alley_Oop", L"A spin of 360 degrees or more to the uphill side: left on one wall, right on the other. 30 points extra", NULL, {TRICK_PIPE, 0, 0, -2, 0}},
        {L"Freshfish", L"A Stalefish that is done backside", L"Down R2", {TRICK_PIPE_LEFT, STALEFISH, 0, 0, 0}},
        {L"Change your grabs", L"The same grab as in the jump before gives only 80 percent of the points", NULL, {TRICK_PIPE, INDY, METHOD, 0, 0}}}},
    {L"Challenges", L"Three on each course, in free style. All three win the course's own board, under CUSTOM", {ALL_CHALLENGES(CHALLENGE)}},
    {L"Unlockables", L"Anything at once: switch it on in Settings, under Gameplay", {
        {L"More courses", L"You start with three. Get through stage 3 of the competition for six, stage 6 for nine, and finish in the top three for all ten", NULL, {0}},
        {L"Mirror mode", L"Finish the competition in the top three. Then hold R1 as you choose the competition or free style", L"R1 + X", {0}},
        {L"Hard mode", L"Finish the competition in mirror mode in the top three. Then hold L1 as you choose the competition", L"L1 + X", {0}},
        {L"Boss", L"Finish the competition in hard mode in the top three", NULL, {0}},
        {L"Gray", L"Finish ten courses in one run of ENDLESS, or get 37.6 points in the half pipe, or reach level 21 in Big Air Master (104 right tricks after the warm-up)", NULL, {0}},
        {L"Snowman", L"Open hard mode, then win the competition, not in mirror mode. Or hold all three records on all ten courses", NULL, {0}},
        {L"Jicchi, Nick and Kelly", L"Win the competition in hard mode. Boss comes with them if you do not have him yet", NULL, {0}},
        {L"Special alpine board", L"Hold the best time on five courses", NULL, {0}},
        {L"Special free style board", L"Hold the best trick on five courses", NULL, {0}},
        {L"Special all-around board", L"Hold the best total on five courses", NULL, {0}},
        {L"Where records count", L"In free style, alone, not in mirror mode. A special board comes after TYPE 3 of its style", NULL, {0}},
        {L"Skeleton suit for Boss", L"Get more than 2600 points for one jump in big air, also in the competition", NULL, {0}},
        {L"Gold clothes", L"Win the trick contest in mirror mode. They are for every rider", NULL, {0}},
        {L"Ice clothes, neon boards, coloured snow spray and tracks",
         L"Win all four cups: COMPETITION, CUPS. Choose the colours in OPTIONS, EFFECTS", NULL, {0}},
        {L"Ten boards, one for each course", L"Do the three challenges of a course", NULL, {0}}}},
};
enum { PARTS = sizeof parts / sizeof parts[0], MOST = sizeof parts[0].line / sizeof parts[0].line[0] };

/* A button of the PS1's controller, or two with a space between them; second = the same as the first: only one */
static const struct { const wchar_t *button; int first, second; } buttons[] = {
    {L"Up", CONTROL_up, CONTROL_up}, {L"Down", CONTROL_down, CONTROL_down}, {L"Left", CONTROL_left, CONTROL_left},
    {L"Right", CONTROL_right, CONTROL_right}, {L"Left/Right", CONTROL_left, CONTROL_right}, {L"Up/Down", CONTROL_up, CONTROL_down},
    {L"L1", CONTROL_l1, CONTROL_l1}, {L"R1", CONTROL_r1, CONTROL_r1}, {L"L2", CONTROL_l2, CONTROL_l2},
    {L"R2", CONTROL_r2, CONTROL_r2}, {L"X", CONTROL_cross, CONTROL_cross}, {L"Circle", CONTROL_circle, CONTROL_circle},
    {L"Triangle", CONTROL_triangle, CONTROL_triangle},
};

static HWND win, nav, rider;
static int has_rider; /* the player's disc is there */
static HFONT font, bold, large;
static int dpi = 96, now;
static int chosen[PARTS], over = -1; /* lines: the one that is shown of each part, and that under the mouse */
static ULONGLONG since;              /* when the trick that is shown began */
static RECT card;                    /* where the lines were drawn last, */
static int lines[MOST + 1];          /* and where each begins */
static int scroll, length;           /* how far the page is moved up, and how long it is */

static int px(int n) { return MulDiv(n, dpi, 96); }

/* The buttons as small keys, from x on; keyboard: those there. Returns where they end; c NULL: only that */
static int keys(Canvas *c, HDC dc, const wchar_t *s, int x, int middle, int keyboard)
{
    while (*s) {
        wchar_t one[20], cap_text[40];
        size_t n = wcscspn(s, L" ");
        const wchar_t *show = one;
        int cap = 0;
        SIZE z;
        wcsncpy(one, s, n);
        one[n] = 0;
        s += n + (s[n] == L' ');
        for (size_t i = 0; i < sizeof buttons / sizeof buttons[0]; i++)
            if (!wcscmp(one, buttons[i].button)) {
                const wchar_t *(*text)(int) = keyboard ? control_key_text : control_pad_text;
                int two = buttons[i].second != buttons[i].first;
                _snwprintf(cap_text, 40, L"%ls%ls%ls", text(buttons[i].first), two ? L" " : L"", two ? text(buttons[i].second) : L"");
                cap_text[39] = 0;
                show = cap_text;
                cap = 1;
            }
        if (!cap && one[0] == L'/')
            show = L"or";
        SelectObject(dc, cap ? bold : font);
        GetTextExtentPoint32W(dc, show, (int)wcslen(show), &z);
        int wide = cap ? z.cx + px(14) : z.cx;
        if (cap && wide < px(26))
            wide = px(26);
        RECT r = {x, middle - px(12), x + wide, middle + px(12)};
        if (c && cap) {
            box(c, r.left, r.top, r.right, r.bottom, px(5), mix(COLOR_WINDOWTEXT, COLOR_WINDOW, 35));
            box(c, r.left + 1, r.top + 1, r.right - 1, r.bottom - px(2), px(5) - 1, mix(COLOR_WINDOWTEXT, COLOR_WINDOW, 4));
        }
        if (c)
            words(c, show, r, cap ? bold : font, cap ? GetSysColor(COLOR_WINDOWTEXT) : quiet(), DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        x += wide + px(5);
    }
    return x - px(5);
}

static int rider_top(void) { return px(18) + PARTS * px(38) + px(48); }
static int rider_shown(void)
{
    RECT r;
    GetClientRect(win, &r);
    return has_rider && parts[now].line[0].trick.kind && r.bottom >= rider_top() + px(RIDER_H) + px(8);
}

static void paint(HDC to)
{
    Canvas c;
    RECT all, r;
    const Part *p = &parts[now];
    int wide = 0, top = px(80) - scroll, count = 0, short_lines = 1;
    GetClientRect(win, &all);
    if (!canvas_begin(&c, to, all))
        return;
    FillRect(c.dc, &all, GetSysColorBrush(COLOR_BTNFACE));
    int left = px(232), right = all.right - px(24);
    if (right > left + px(860))
        right = left + px(860);
    while (count < MOST && p->line[count].text) {
        const Line *q = &p->line[count++];
        int n = q->keys ? keys(NULL, c.dc, q->keys, 0, 0, 0) : 0;
        wide = n > wide ? n : wide;
        n = q->keys ? keys(NULL, c.dc, q->keys, 0, 0, 1) : 0;
        wide = n > wide ? n : wide;
        short_lines &= wcslen(q->hint) < 12;
    }
    wide = wide && wide < px(90) ? px(90) : wide;
    int second = right - px(16) - wide, first = second - px(24) - wide; /* the two columns of buttons */
    r = (RECT){left, px(18) - scroll, right, px(48) - scroll};
    words(&c, p->name, r, large, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE);
    r = (RECT){left, px(48) - scroll, right, px(70) - scroll};
    words(&c, p->about, r, font, quiet(), DT_SINGLELINE | DT_END_ELLIPSIS);
    if (wide) {
        top += px(20);
        r = (RECT){first, px(76) - scroll, second, top};
        words(&c, L"Controller", r, font, quiet(), DT_SINGLELINE);
        r = (RECT){second, px(76) - scroll, right, top};
        words(&c, L"Keyboard", r, font, quiet(), DT_SINGLELINE);
    }

    int y[MOST + 1] = {0}, text_right = first - px(20); /* a line without buttons is as wide as the card */
    y[0] = top;
    for (int i = 0; i < count; i++) {
        RECT t = {0, 0, (p->line[i].keys ? text_right : right - px(16)) - left - px(16), 0};
        SelectObject(c.dc, font);
        DrawTextW(c.dc, p->line[i].hint, -1, &t, DT_CALCRECT | DT_NOPREFIX | DT_WORDBREAK);
        y[i + 1] = y[i] + (short_lines ? px(36) : px(8) + px(19) + t.bottom + px(9));
    }
    card = (RECT){left, top, right, y[count]};
    memcpy(lines, y, sizeof lines);
    box(&c, left, top, right, y[count], px(8), line_colour());
    box(&c, left + 1, top + 1, right - 1, y[count] - 1, px(8) - 1, GetSysColor(COLOR_WINDOW));
    for (int i = 0; i < count; i++) {
        const Line *q = &p->line[i];
        int middle = (y[i] + y[i + 1]) / 2;
        if (i)
            box(&c, left, y[i], right, y[i] + 1, 0, line_colour());
        if (rider_shown() && q->trick.kind && (i == chosen[now] || i == over))
            box(&c, left + px(4), y[i] + px(3), right - px(4), y[i + 1] - px(2), px(5),
                mix(COLOR_HIGHLIGHT, COLOR_WINDOW, i == over ? 20 : 10));
        if (rider_shown() && q->trick.kind && i == chosen[now])
            box(&c, left + px(6), middle - px(8), left + px(9), middle + px(8), px(1), GetSysColor(COLOR_HIGHLIGHT));
        if (short_lines) {
            r = (RECT){left + px(16), y[i], left + px(170), y[i + 1]};
            words(&c, q->text, r, bold, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE | DT_VCENTER);
            r = (RECT){left + px(170), y[i], first, y[i + 1]};
            words(&c, q->hint, r, font, quiet(), DT_SINGLELINE | DT_VCENTER);
        } else {
            r = (RECT){left + px(16), y[i] + px(8), q->keys ? text_right : right - px(16), y[i + 1]};
            words(&c, q->text, r, bold, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE | DT_END_ELLIPSIS);
            r.top += px(19);
            words(&c, q->hint, r, font, quiet(), DT_WORDBREAK);
        }
        if (q->keys) {
            keys(&c, c.dc, q->keys, first, middle, 0);
            keys(&c, c.dc, q->keys, second, middle, 1);
        }
    }
    if (wide) {
        r = (RECT){left, y[count] + px(8), right, y[count] + px(30)};
        words(&c, L"These are your own keys and buttons, as you set them in Controls. The controller's are called as on a PlayStation", r, font, quiet(),
              DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    if (rider_shown()) {
        r = (RECT){px(16), rider_top() - px(28), px(16 + RIDER_W), rider_top()};
        words(&c, parts[now].line[chosen[now]].text, r, bold, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE | DT_CENTER);
    }
    canvas_end(&c);
    if (y[count] + px(wide ? 46 : 24) + scroll != length) { /* the scroll bar, after the painting */
        length = y[count] + px(wide ? 46 : 24) + scroll;
        PostMessageW(win, WM_APP, 0, 0);
    }
}

/* ---- the rider under the list, who does a trick again and again ---- */
static void paint_rider(HDC dc)
{
    RECT r;
    GetClientRect(rider, &r);
    BITMAPINFO i = {.bmiHeader = {sizeof i.bmiHeader, r.right, -r.bottom, 1, 32, BI_RGB, 0, 0, 0, 0, 0}};
    uint32_t *p = calloc((size_t)(r.right * r.bottom) + 1, sizeof *p);
    if (!p)
        return;
    rider_draw(p, r.right, r.bottom, &parts[now].line[chosen[now]].trick, (int)((GetTickCount64() - since) * 30 / 1000 % 1000000));
    SetDIBitsToDevice(dc, 0, 0, (DWORD)r.right, (DWORD)r.bottom, 0, 0, 0, (UINT)r.bottom, p, &i, DIB_RGB_COLORS);
    free(p);
}

static LRESULT CALLBACK rider_proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    PAINTSTRUCT p;
    switch (m) {
    case WM_CREATE:
        SetTimer(w, 1, 33, NULL);
        return 0;
    case WM_TIMER:
        if (IsWindowVisible(w) && !IsIconic(GetAncestor(w, GA_ROOT)))
            InvalidateRect(w, NULL, FALSE);
        return 0;
    case WM_SIZE: /* round corners, like the cards */
        SetWindowRgn(w, CreateRoundRectRgn(0, 0, LOWORD(lp) + 1, HIWORD(lp) + 1, px(16), px(16)), TRUE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paint_rider(BeginPaint(w, &p));
        EndPaint(w, &p);
        return 0;
    case WM_PRINTCLIENT:
        paint_rider((HDC)wp);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

/* The line at a place of the page that has something to show, or -1 */
static int line_at(int x, int y)
{
    POINT p = {x, y};
    if (rider_shown() && PtInRect(&card, p))
        for (int i = 0; i < MOST && parts[now].line[i].text; i++)
            if (y >= lines[i] && y < lines[i + 1])
                return parts[now].line[i].trick.kind ? i : -1;
    return -1;
}

/* The scroll bar as long as the page; n: where the page is to be */
static void scroll_to(int n)
{
    RECT r;
    GetClientRect(win, &r);
    n = n > length - r.bottom ? length - r.bottom : n;
    n = n < 0 ? 0 : n;
    SCROLLINFO i = {sizeof i, SIF_RANGE | SIF_PAGE | SIF_POS, 0, length - 1, (UINT)r.bottom, n, 0};
    SetScrollInfo(win, SB_VERT, &i, TRUE);
    if (n != scroll) {
        scroll = n;
        over = -1;
        InvalidateRect(win, NULL, FALSE);
    }
}

static void hover(int line)
{
    if (line != over) {
        over = line;
        InvalidateRect(win, NULL, FALSE);
    }
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    RECT r;
    switch (m) {
    case WM_CREATE:
        win = w;
        nav = CreateWindowExW(0, L"LISTBOX", L"Guide", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS |
                              LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 0, 0, 10, 10, w, (HMENU)(INT_PTR)NAV, GetModuleHandleW(NULL), NULL);
        SendMessageW(nav, WM_SETFONT, (WPARAM)font, 0);
        SendMessageW(nav, LB_SETITEMHEIGHT, 0, px(38));
        for (int i = 0; i < PARTS; i++)
            SendMessageW(nav, LB_ADDSTRING, 0, (LPARAM)parts[i].name);
        SendMessageW(nav, LB_SETCURSEL, 0, 0);
        rider = CreateWindowExW(0, L"cb2_rider", L"", WS_CHILD, 0, 0, 10, 10, w, (HMENU)(INT_PTR)RIDER, GetModuleHandleW(NULL), NULL);
        return 0;
    case WM_APP:
        scroll_to(scroll);
        return 0;
    case WM_VSCROLL: {
        SCROLLINFO i = {sizeof i, SIF_ALL, 0, 0, 0, 0, 0};
        GetScrollInfo(w, SB_VERT, &i);
        GetClientRect(w, &r);
        switch (LOWORD(wp)) {
        case SB_LINEUP: scroll_to(scroll - px(40)); break;
        case SB_LINEDOWN: scroll_to(scroll + px(40)); break;
        case SB_PAGEUP: scroll_to(scroll - r.bottom + px(40)); break;
        case SB_PAGEDOWN: scroll_to(scroll + r.bottom - px(40)); break;
        case SB_TOP: scroll_to(0); break;
        case SB_BOTTOM: scroll_to(length); break;
        case SB_THUMBTRACK: scroll_to(i.nTrackPos); break;
        }
        return 0;
    }
    case WM_MOUSEWHEEL:
        scroll_to(scroll - GET_WHEEL_DELTA_WPARAM(wp) * px(40) * 3 / WHEEL_DELTA);
        return 0;
    case WM_SIZE:
        GetClientRect(w, &r);
        scroll_to(scroll);
        MoveWindow(nav, px(16), px(18), px(192), PARTS * px(38), TRUE);
        MoveWindow(rider, px(16), rider_top(), px(RIDER_W), px(RIDER_H), TRUE);
        ShowWindow(rider, rider_shown() ? SW_SHOWNA : SW_HIDE);
        InvalidateRect(w, NULL, FALSE);
        return 0;
    case WM_SHOWWINDOW: /* the files are only read when the guide is opened */
        if (wp && !has_rider && (has_rider = rider_load())) {
            ShowWindow(rider, rider_shown() ? SW_SHOWNA : SW_HIDE);
            InvalidateRect(w, NULL, FALSE);
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT p;
        paint(BeginPaint(w, &p));
        EndPaint(w, &p);
        return 0;
    }
    case WM_PRINTCLIENT:
        paint((HDC)wp);
        return 0;
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT leave = {sizeof leave, TME_LEAVE, w, 0};
        TrackMouseEvent(&leave);
        hover(line_at(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
        return 0;
    }
    case WM_MOUSELEAVE:
        hover(-1);
        return 0;
    case WM_SETCURSOR: {
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(w, &p);
        if ((HWND)wp == w && LOWORD(lp) == HTCLIENT && line_at(p.x, p.y) >= 0) {
            SetCursor(LoadCursorW(NULL, IDC_HAND));
            return TRUE;
        }
        break;
    }
    case WM_LBUTTONDOWN: {
        int line = line_at(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (line >= 0) {
            chosen[now] = line;
            since = GetTickCount64();
            InvalidateRect(w, NULL, FALSE);
            InvalidateRect(rider, NULL, FALSE);
        }
        return 0;
    }
    case WM_CTLCOLORLISTBOX:
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_DRAWITEM:
        if (((const DRAWITEMSTRUCT *)lp)->itemID < PARTS)
            group_line((const DRAWITEMSTRUCT *)lp, parts[((const DRAWITEMSTRUCT *)lp)->itemID].name, font, bold);
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wp) == NAV && HIWORD(wp) == LBN_SELCHANGE) {
            LRESULT n = SendMessageW(nav, LB_GETCURSEL, 0, 0);
            now = n < 0 ? now : (int)n;
            over = -1;
            scroll_to(0);
            since = GetTickCount64();
            ShowWindow(rider, rider_shown() ? SW_SHOWNA : SW_HIDE);
            InvalidateRect(w, NULL, FALSE);
        }
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

HWND guide_page(HWND parent)
{
    NONCLIENTMETRICSW metrics = {.cbSize = sizeof metrics};
    WNDCLASSW c = {.lpfnWndProc = proc, .lpszClassName = L"cb2_guide"};
    HDC dc = GetDC(NULL);
    dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    font = CreateFontIndirectW(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfWeight = FW_SEMIBOLD;
    bold = CreateFontIndirectW(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfHeight = metrics.lfMessageFont.lfHeight * 5 / 3;
    large = CreateFontIndirectW(&metrics.lfMessageFont);
    c.hInstance = GetModuleHandleW(NULL);
    c.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&c);
    c.lpfnWndProc = rider_proc;
    c.lpszClassName = L"cb2_rider";
    RegisterClassW(&c);
    return CreateWindowExW(WS_EX_CONTROLPARENT, L"cb2_guide", L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 10, 10, parent, NULL,
                           c.hInstance, NULL);
}
