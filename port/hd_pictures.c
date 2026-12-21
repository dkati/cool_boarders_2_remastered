/* HD pictures: the player's own finer versions of the game's flat pictures (menus, the race screen, words), in the folder
 * textures beside the game. video.c knows each picture by a fingerprint of the colours it shows (VIDEO_KEY_DIGITS hex
 * digits), so the American and the Japanese menus, which put different pictures at the same place, each have their own.
 * A file's name begins with its fingerprint; what follows is free, for the player's own words. Folders in textures are
 * looked into too, but not textures\dump: there the game puts the pictures it shows (save_pictures), for the player to
 * make finer ones from. Windows' own decoders (WIC) read and write them; they are loaded when the game starts using
 * them, so that the game needs nothing more to start.
 * A picture of the course (on the ground and things in 3D) is a piece of a texture page; its name says which, after an @:
 * page, palette, and the smallest and largest u and v, in hex with _ between ("@19_7a3e_0_0_7f_3f"). Its fingerprint is
 * that of the whole piece, so it fits only where the game has those pictures.
 * A picture the game draws in pieces side by side (the title screens: two halves) can be one file: its name has the
 * fingerprints of the pieces from left to right with + between ("5171279f2e4ac396+8f08eb512a187bcf killing.png"), and
 * each piece is cut from it, all as wide.
 * With two files for one picture, the one nearer to textures itself wins over one in a folder in it. */
#define INITGUID
#define COBJMACROS
#include <windows.h>
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "video.h"

#define FOLDER L"textures"
#define DUMP L"textures\\dump"

typedef struct {
    u64 key;
    wchar_t *path;
    int part, parts; /* of a file with the pieces side by side: which, of how many (else 0 of 1) */
    int depth;       /* folders below textures */
    int bad;         /* it could not be read */
} Found;
static Found *found;
static int found_count, found_room, looked;
typedef struct {
    u32 at;          /* page << 16 | palette */
    u8 edge[4];
} Place;
static Place *places;
static int place_count, place_room;

static IWICImagingFactory *factory(void)
{
    static IWICImagingFactory *f;
    static int tried;
    if (!f && !tried) {
        tried = 1;
        HMODULE ole = LoadLibraryW(L"ole32.dll");
        HRESULT(WINAPI * start)(LPVOID, DWORD) = ole ? (void *)GetProcAddress(ole, "CoInitializeEx") : NULL;
        HRESULT(WINAPI * make)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *) = ole ? (void *)GetProcAddress(ole, "CoCreateInstance") : NULL;
        if (start && make) {
            start(NULL, COINIT_MULTITHREADED); /* already started in another way is good too */
            if (FAILED(make(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void **)&f)))
                f = NULL;
        }
        if (!f)
            fprintf(stderr, "hd pictures: Windows cannot read PNG files here\n");
    }
    return f;
}

#define RELEASE(type, p) do { if (p) type##_Release(p); } while (0)

static int hex(wchar_t c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

static void add(u64 key, const wchar_t *path, int part, int parts, int depth)
{
    if (found_count == found_room) {
        int room = found_room ? found_room * 2 : 256;
        Found *more = realloc(found, (size_t)room * sizeof *found);
        if (!more)
            return;
        found = more, found_room = room;
    }
    found[found_count++] = (Found){key, _wcsdup(path), part, parts, depth, 0};
}

/* A place in the name (after @), if there is one */
static void add_place(const wchar_t *name)
{
    const wchar_t *at = wcschr(name, L'@');
    unsigned n[6];
    if (!at || swscanf(at + 1, L"%x_%x_%x_%x_%x_%x", &n[0], &n[1], &n[2], &n[3], &n[4], &n[5]) != 6 || n[0] > 0x1FF || n[1] > 0xFFFF ||
        n[2] > n[4] || n[3] > n[5] || n[4] > 255 || n[5] > 255)
        return;
    if (place_count == place_room) {
        int room = place_room ? place_room * 2 : 256;
        Place *more = realloc(places, (size_t)room * sizeof *places);
        if (!more)
            return;
        places = more, place_room = room;
    }
    places[place_count++] = (Place){n[0] << 16 | n[1], {(u8)n[2], (u8)n[3], (u8)n[4], (u8)n[5]}};
}

static void look_in(const wchar_t *dir, int depth)
{
    wchar_t pattern[MAX_PATH], path[MAX_PATH];
    WIN32_FIND_DATAW d;
    _snwprintf(pattern, MAX_PATH, L"%ls\\*", dir);
    pattern[MAX_PATH - 1] = 0;
    HANDLE h = FindFirstFileW(pattern, &d);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        _snwprintf(path, MAX_PATH, L"%ls\\%ls", dir, d.cFileName);
        path[MAX_PATH - 1] = 0;
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (d.cFileName[0] != '.' && depth < 4 && _wcsicmp(path, DUMP))
                look_in(path, depth + 1);
            continue;
        }
        size_t n = wcslen(d.cFileName);
        if (n < VIDEO_KEY_DIGITS + 4 || _wcsicmp(d.cFileName + n - 4, L".png"))
            continue;
        enum { MOST_PARTS = 8 };
        u64 keys[MOST_PARTS];
        int parts = 0;
        const wchar_t *c = d.cFileName;
        for (;;) { /* key, or key+key+... */
            u64 key = 0;
            int i = 0;
            for (; i < VIDEO_KEY_DIGITS && hex(c[i]) >= 0; i++)
                key = key << 4 | (u64)hex(c[i]);
            if (i < VIDEO_KEY_DIGITS || hex(c[i]) >= 0 || parts == MOST_PARTS) {
                parts = 0;
                break;
            }
            keys[parts++] = key;
            c += i;
            if (*c != L'+')
                break;
            c++;
        }
        for (int k = 0; k < parts; k++)
            add(keys[k], path, k, parts, depth);
        if (parts == 1)
            add_place(c);
    } while (FindNextFileW(h, &d));
    FindClose(h);
}

static int by_place(const void *a, const void *b)
{
    u32 x = ((const Place *)a)->at, y = ((const Place *)b)->at;
    return x < y ? -1 : x > y;
}

static int by_key(const void *a, const void *b)
{
    const Found *x = a, *y = b;
    if (x->key != y->key)
        return x->key < y->key ? -1 : 1;
    return x->depth != y->depth ? x->depth - y->depth : _wcsicmp(x->path, y->path);
}

/* What is in the folder now */
void hd_look(void)
{
    for (int i = 0; i < found_count; i++)
        free(found[i].path);
    found_count = place_count = 0;
    looked = 1;
    look_in(FOLDER, 0);
    qsort(found, (size_t)found_count, sizeof *found, by_key);
    int kept = 0;
    for (int i = 0; i < found_count; i++) { /* the first of each picture */
        if (kept && found[kept - 1].key == found[i].key)
            free(found[i].path);
        else
            found[kept++] = found[i];
    }
    found_count = kept;
    qsort(places, (size_t)place_count, sizeof *places, by_place);
    if (found_count)
        fprintf(stderr, "hd pictures: %d in textures\n", found_count);
}

static const Found *find(u64 key)
{
    if (!looked)
        hd_look();
    int lo = 0, hi = found_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (found[mid].key == key)
            return &found[mid];
        if (found[mid].key < key)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return NULL;
}

int hd_any(void)
{
    if (!looked)
        hd_look();
    return found_count > 0;
}

/* A piece of the page with this palette that holds edge, from the from-th on (0 = the first): courses share a picture but
   each was cut with its own box, so the caller tries them until one has an HD picture. *from is where to go on. */
int hd_place(u32 page, u32 clut, const u32 *edge, u32 *piece, int *from)
{
    if (!looked)
        hd_look();
    u32 at = page << 16 | (clut & 0xFFFF);
    int lo = 0, hi = place_count;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (places[mid].at < at)
            lo = mid + 1;
        else
            hi = mid;
    }
    for (lo += *from; lo < place_count && places[lo].at == at; lo++, ++*from) {
        const u8 *e = places[lo].edge;
        if ((edge[0] & 0xFFFF) >= e[0] && edge[1] >= e[1] && edge[2] <= e[2] && edge[3] <= e[3]) {
            for (int i = 0; i < 4; i++)
                piece[i] = e[i];
            ++*from;
            return 1;
        }
    }
    return 0;
}

int hd_place_at(int i, u32 *page, u32 *clut, u32 *edge)
{
    if (!looked)
        hd_look();
    if (i < 0 || i >= place_count)
        return 0;
    *page = places[i].at >> 16;
    *clut = places[i].at & 0xFFFF;
    for (int k = 0; k < 4; k++)
        edge[k] = places[i].edge[k];
    return 1;
}

int hd_known(u64 key)
{
    const Found *f = find(key);
    return f && !f->bad;
}

/* The picture of this fingerprint, in RGBA with the colours already times how solid they are (premultiplied), to free
   with free(); NULL = there is none, or it cannot be read */
u8 *hd_load(u64 key, int *w, int *h)
{
    const Found *f = find(key);
    IWICImagingFactory *wic = f ? factory() : NULL;
    IWICBitmapDecoder *file = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICFormatConverter *colours = NULL;
    UINT pw = 0, ph = 0;
    WICRect cut; /* this piece of the file */
    u8 *p = NULL;
    if (wic && SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(wic, f->path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &file)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(file, 0, &frame)) && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(wic, &colours)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(colours, (IWICBitmapSource *)frame, &GUID_WICPixelFormat32bppPRGBA, WICBitmapDitherTypeNone,
                                                 NULL, 0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(IWICFormatConverter_GetSize(colours, &pw, &ph)) && pw && ph && pw <= 8192 && ph <= 8192 &&
        (pw /= (UINT)f->parts) && (p = malloc((size_t)pw * ph * 4)) &&
        (cut = (WICRect){(INT)(pw * (UINT)f->part), 0, (INT)pw, (INT)ph}, 1) &&
        FAILED(IWICBitmapSource_CopyPixels((IWICBitmapSource *)colours, &cut, pw * 4, pw * ph * 4, p))) {
        free(p);
        p = NULL;
    }
    RELEASE(IWICFormatConverter, colours);
    RELEASE(IWICBitmapFrameDecode, frame);
    RELEASE(IWICBitmapDecoder, file);
    if (f && !p) {
        fprintf(stderr, "hd pictures: %ls cannot be read\n", f->path);
        ((Found *)f)->bad = 1;
    }
    *w = (int)pw, *h = (int)ph;
    return p;
}

/* The points in the order the PNG writer takes: as they are, or blue and red swapped (some Windows take no RGBA);
   NULL = in neither */
static const u8 *in_order(const u8 *rgba, int n, const WICPixelFormatGUID *format)
{
    static u8 *swapped;
    static int room;
    if (IsEqualGUID(format, &GUID_WICPixelFormat32bppRGBA))
        return rgba;
    if (!IsEqualGUID(format, &GUID_WICPixelFormat32bppBGRA))
        return NULL;
    if (n > room) {
        u8 *more = realloc(swapped, (size_t)n * 4);
        if (!more)
            return NULL;
        swapped = more, room = n;
    }
    for (int i = 0; i < n * 4; i += 4) {
        swapped[i] = rgba[i + 2], swapped[i + 1] = rgba[i + 1], swapped[i + 2] = rgba[i], swapped[i + 3] = rgba[i + 3];
    }
    return swapped;
}

/* Keep a picture the game shows in textures\dump, once: rgba w x h, see-through where it is 0 */
void hd_dump(u64 key, const u8 *rgba, int w, int h)
{
    wchar_t path[MAX_PATH];
    IWICImagingFactory *wic = factory();
    IWICStream *file = NULL;
    IWICBitmapEncoder *png = NULL;
    IWICBitmapFrameEncode *frame = NULL;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppRGBA;
    _snwprintf(path, MAX_PATH, DUMP L"\\%0*llx_%dx%d.png", VIDEO_KEY_DIGITS, (unsigned long long)key, w, h);
    path[MAX_PATH - 1] = 0;
    if (!wic || GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES)
        return;
    CreateDirectoryW(FOLDER, NULL);
    CreateDirectoryW(DUMP, NULL);
    int good = SUCCEEDED(IWICImagingFactory_CreateStream(wic, &file)) && SUCCEEDED(IWICStream_InitializeFromFilename(file, path, GENERIC_WRITE)) &&
               SUCCEEDED(IWICImagingFactory_CreateEncoder(wic, &GUID_ContainerFormatPng, NULL, &png)) &&
               SUCCEEDED(IWICBitmapEncoder_Initialize(png, (IStream *)file, WICBitmapEncoderNoCache)) &&
               SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(png, &frame, NULL)) && SUCCEEDED(IWICBitmapFrameEncode_Initialize(frame, NULL)) &&
               SUCCEEDED(IWICBitmapFrameEncode_SetSize(frame, (UINT)w, (UINT)h)) &&
               SUCCEEDED(IWICBitmapFrameEncode_SetPixelFormat(frame, &format)) && (rgba = in_order(rgba, w * h, &format)) != NULL &&
               SUCCEEDED(IWICBitmapFrameEncode_WritePixels(frame, (UINT)h, (UINT)w * 4, (UINT)(w * h * 4), (BYTE *)rgba)) &&
               SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) && SUCCEEDED(IWICBitmapEncoder_Commit(png));
    RELEASE(IWICBitmapFrameEncode, frame);
    RELEASE(IWICBitmapEncoder, png);
    RELEASE(IWICStream, file);
    if (!good) {
        DeleteFileW(path);
        fprintf(stderr, "hd pictures: cannot write %ls\n", path);
    }
}
