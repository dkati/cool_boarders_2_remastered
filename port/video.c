/* The picture through Direct3D 11.
 *
 * gpu.c is the PS1's GPU in software and always runs: its VRAM is where textures come from and
 * what the game reads back. With graphics=modern everything it draws into the part of VRAM with
 * the pictures is drawn here once more, at a higher resolution, into `screen`, and that is shown.
 * With graphics=ps1 the software picture is shown.
 *
 * `screen` is columns LEFT to LEFT + WIDE of VRAM (the room on the left and right is for the wide
 * picture) and all its 512 lines, `scale` times as large. VRAM itself is in `vram` on the graphics
 * card; the parts of it that have changed (`stale`) are sent when a texture needs them.
 *
 * Everything with Direct3D runs on a thread of its own, one job at a time while the game waits:
 * the game's stack is small and drivers may need a lot. */
#define COBJMACROS
#define INITGUID
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include "video.h"
#include "big_buffer.h"
#include "video_shaders.h"
#include "graphics_cards.h"
#include "settings.h"

extern u16 gpu_vram[512][1024];

enum { LEFT = -64, WIDE = 64 + 640 + 64, HIGH = 512, MAX_VTX = 3 * 16384, MAX_RUNS = 4096, MAX_SCALE = 12 };

int video_renders;

/* ---- what is waiting to be drawn ------------------------------------------- */
typedef struct {
    float x, y, w, z; /* z: depth, see VideoPrim */
    u32 rgb;
    float u, v;
    u32 texpage, clut, window, flags;
    u32 edge[4];
} Vtx;
enum { F_TEXTURE = 1, F_RAW = 2, F_SEMI = 4, F_KIND = 3 /* shift */, F_COPY = 32, F_CLOTHES = 64,
       F_SPRAY = 128, F_SHADOW = 256, F_HD = 512, F_SHAPE = 1024, F_HAZY = 2048, F_SKY = 4096, F_FLAKE = 8192, F_TRACK = 16384,
       F_NUMBER = 16 /* shift: of a soft one, 0-255 */ };
enum { ADD, MINUS, MINUS_TEXTURE }; /* kind 2 takes the colour away, which needs another blend state */
enum { NO_DEPTH, DEPTH, DEPTH_SEEN }; /* a face of a rider; one that is see-through only looks at the depth */
typedef struct {
    int first, count, how, clothes, hd; /* clothes, hd: which, -1 = none */
    RECT area;
    int depth;
} Run;

static Vtx *vtx; /* MAX_VTX of them */
static Run runs[MAX_RUNS];
static int vtx_count, run_count;
static int scale, want_scale = 1, win_w, win_h;
static int shown_w = 320; /* width of the pictures: what is to the right of them in VRAM is textures */

/* The wide picture: while a race draws a frame (wide_now), what reaches the sides of the picture goes
   on for ROOM pixels on both. A picture stays wide until something else is drawn into it. */
enum { ROOM = -LEFT };
static int wide_now;
static int view_shift; /* of the view that is being drawn, see port_view_shift */
static u8 wide_pic[2]; /* upper and lower half of VRAM */

enum { TILE_W = 64, TILE_H = 32, TILE_ROWS = 512 / TILE_H };
static u16 stale[TILE_ROWS]; /* a bit for each tile of VRAM */

/* ---- the player's own clothes ---- */
enum { SHEETS = 8, SHEET_W = 128, SHEET_H = 256 };
typedef struct {
    int x, y, w, deep;  /* in VRAM */
    u32 age;
    int known, there;   /* there: VRAM still has the picture they belong to, as far as that is known */
    u16 *points;        /* that picture, and where the clothes are in it */
    u8 *own;
    ID3D11Texture2D *texture;
    ID3D11ShaderResourceView *view;
} Sheet;
static Sheet sheets[SHEETS];

/* ---- HD pictures (hd_pictures.c) ----
   A flat picture (a sprite, or a quad whose picture is not turned or bent: menus, the race screen, words) is known by a
   fingerprint of the colours it shows. Working it out takes a while, so it is kept (Memo) until that part of VRAM or its
   palette changes: video_touch notes when each tile last did */
enum { MEMOS = 2048, HDS = 512, MOST_POINTS = 256 * 256 };
enum { SKY_X = 640, SKY_W = 768, SKY_H = 256, SKY_CLUT = 0x7FF0 }; /* the sky's strip in VRAM, 8-bit (Sky_Draw.c) */
typedef struct {
    u32 page, clut, rect, stamp; /* stamp: when it was worked out */
    u64 key;
    int hd, used;                /* hd: in hds; -1 not there yet, -2 there is none */
} Memo;
static Memo *memos; /* MEMOS of them (big_buffer) */
static u32 touch_clock = 1, tile_stamp[TILE_ROWS][16];
typedef struct {
    u64 key;
    u32 used;
    ID3D11Texture2D *texture;
    ID3D11ShaderResourceView *view;
} Hd;
static Hd hds[HDS];
static u32 hd_clock;

/* ---- Direct3D -------------------------------------------------------------- */
static ID3D11Device *dev;
static ID3D11DeviceContext *ctx;
static IDXGISwapChain *chain;
static ID3D11RenderTargetView *back;
static ID3D11Texture2D *vram, *screen, *spare, *plain;
static ID3D11ShaderResourceView *vram_view, *screen_view, *plain_view;
static ID3D11RenderTargetView *screen_rt;
static ID3D11Buffer *vbuf, *cbuf;
static ID3D11VertexShader *draw_vs, *show_vs;
static ID3D11PixelShader *draw_ps[3], *show_ps;
static ID3D11InputLayout *layout;
static ID3D11BlendState *blend_add, *blend_minus;
static ID3D11Texture2D *depth;
static ID3D11DepthStencilView *depth_view;
static ID3D11DepthStencilState *depth_states[3];
static ID3D11RasterizerState *raster;
static ID3D11SamplerState *sampler, *sharp_sampler;
enum { PLAIN_W = 640, PLAIN_H = 480 };

typedef struct { float size[4], from[4], look[4], texels[4], haze[4], fog[4], light[4], top[4], low[4]; } Consts;
static WeatherLook haze = {.tint = {1, 1, 1}, .rider = {1, 1, 1}};

static HANDLE job_there, job_done;
static void (*job)(void);

static DWORD WINAPI worker(LPVOID arg)
{
    (void)arg;
    for (;;) {
        WaitForSingleObject(job_there, INFINITE);
        job();
        SetEvent(job_done);
    }
    return 0;
}

static void run_job(void (*f)(void))
{
    job = f;
    SetEvent(job_there);
    /* Windows may ask the window something meanwhile; without an answer both would wait for ever. It must be
       QS_ALLINPUT: with only QS_SENDMESSAGE Windows takes the game for one that does not respond, 5 s after the
       last key, and can put a frozen picture in its place when it is minimized. The messages stay for plat_frame */
    while (MsgWaitForMultipleObjects(1, &job_done, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
        MSG m;
        PeekMessageA(&m, NULL, 0, 0, PM_NOREMOVE);
    }
}

#define DROP(p) do { if (p) IUnknown_Release((IUnknown *)(p)); (p) = NULL; } while (0)

static void set_consts(const Consts *c)
{
    ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)cbuf, 0, NULL, c, 0, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(ctx, 0, 1, &cbuf);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &cbuf);
}

static ID3DBlob *compile(const char *text, const char *name, const char *model, const char *pass)
{
    static HRESULT(WINAPI *compiler)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR,
                                     UINT, UINT, ID3DBlob **, ID3DBlob **);
    D3D_SHADER_MACRO defs[] = {{"PASS", pass}, {NULL, NULL}};
    ID3DBlob *code = NULL, *errors = NULL;
    if (!compiler) {
        HMODULE m = LoadLibraryA("d3dcompiler_47.dll");
        compiler = m ? (void *)GetProcAddress(m, "D3DCompile") : NULL;
    }
    if (!compiler)
        return NULL;
    if (FAILED(compiler(text, strlen(text), "video", defs, NULL, name, model, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors)))
        fprintf(stderr, "video: %s: %s\n", name, errors ? (char *)ID3D10Blob_GetBufferPointer(errors) : "?");
    DROP(errors);
    return code;
}

/* A texture, with what it is needed for */
static int texture(int w, int h, DXGI_FORMAT format, UINT bind, ID3D11Texture2D **t, ID3D11ShaderResourceView **view)
{
    D3D11_TEXTURE2D_DESC d = {0};
    d.Width = (UINT)w;
    d.Height = (UINT)h;
    d.MipLevels = d.ArraySize = 1;
    d.Format = format;
    d.SampleDesc.Count = 1;
    d.BindFlags = bind;
    if (FAILED(ID3D11Device_CreateTexture2D(dev, &d, NULL, t)))
        return 0;
    return !view || SUCCEEDED(ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource *)*t, NULL, view));
}

static int make_shaders(void)
{
    static const D3D11_INPUT_ELEMENT_DESC in[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(Vtx, x), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(Vtx, rgb), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vtx, u), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_UINT, 0, offsetof(Vtx, texpage), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_UINT, 0, offsetof(Vtx, edge), D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    static const char *const pass[3] = {"0", "1", "2"};
    ID3DBlob *b = compile(draw_text, "draw_vs", "vs_4_0", "0");
    int ok = b && SUCCEEDED(ID3D11Device_CreateVertexShader(dev, ID3D10Blob_GetBufferPointer(b),
                                                            ID3D10Blob_GetBufferSize(b), NULL, &draw_vs)) &&
             SUCCEEDED(ID3D11Device_CreateInputLayout(dev, in, sizeof in / sizeof in[0], ID3D10Blob_GetBufferPointer(b),
                                                      ID3D10Blob_GetBufferSize(b), &layout));
    DROP(b);
    b = ok ? compile(show_text, "show_vs", "vs_4_0", "0") : NULL;
    ok = b && SUCCEEDED(ID3D11Device_CreateVertexShader(dev, ID3D10Blob_GetBufferPointer(b),
                                                        ID3D10Blob_GetBufferSize(b), NULL, &show_vs));
    DROP(b);
    for (int i = 0; i < 4 && ok; i++) {
        b = compile(i < 3 ? draw_text : show_text, i < 3 ? "draw_ps" : "show_ps", "ps_4_0", pass[i % 3]);
        ok = b && SUCCEEDED(ID3D11Device_CreatePixelShader(dev, ID3D10Blob_GetBufferPointer(b),
                                                           ID3D10Blob_GetBufferSize(b), NULL, i < 3 ? &draw_ps[i] : &show_ps));
        DROP(b);
    }
    return ok;
}

static int make_states(void)
{
    D3D11_BLEND_DESC b = {0};
    D3D11_RENDER_TARGET_BLEND_DESC *t = &b.RenderTarget[0];
    t->BlendEnable = TRUE;
    t->SrcBlend = t->SrcBlendAlpha = D3D11_BLEND_ONE;
    t->DestBlend = D3D11_BLEND_SRC1_COLOR; /* the shader says how much of the colour behind is left */
    t->DestBlendAlpha = D3D11_BLEND_ZERO;
    t->BlendOp = t->BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(ID3D11Device_CreateBlendState(dev, &b, &blend_add)))
        return 0;
    t->BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
    if (FAILED(ID3D11Device_CreateBlendState(dev, &b, &blend_minus)))
        return 0;
    for (int i = 0; i < 3; i++) {
        D3D11_DEPTH_STENCIL_DESC d = {0};
        d.DepthEnable = i != NO_DEPTH;
        d.DepthWriteMask = i == DEPTH ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
        d.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        if (FAILED(ID3D11Device_CreateDepthStencilState(dev, &d, &depth_states[i])))
            return 0;
    }
    D3D11_RASTERIZER_DESC r = {0};
    r.FillMode = D3D11_FILL_SOLID;
    r.CullMode = D3D11_CULL_NONE;
    r.ScissorEnable = TRUE;
    D3D11_SAMPLER_DESC s = {0};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    D3D11_SAMPLER_DESC k = s;
    k.Filter = D3D11_FILTER_ANISOTROPIC;
    k.MaxAnisotropy = 8;
    k.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_BUFFER_DESC v = {0};
    v.ByteWidth = MAX_VTX * sizeof(Vtx);
    v.Usage = D3D11_USAGE_DYNAMIC;
    v.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    v.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    D3D11_BUFFER_DESC c = {0};
    c.ByteWidth = sizeof(Consts);
    c.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    return SUCCEEDED(ID3D11Device_CreateRasterizerState(dev, &r, &raster)) &&
           SUCCEEDED(ID3D11Device_CreateSamplerState(dev, &s, &sampler)) &&
           SUCCEEDED(ID3D11Device_CreateSamplerState(dev, &k, &sharp_sampler)) &&
           SUCCEEDED(ID3D11Device_CreateBuffer(dev, &v, NULL, &vbuf)) &&
           SUCCEEDED(ID3D11Device_CreateBuffer(dev, &c, NULL, &cbuf));
}

static HWND start_window;
static int start_warp, started;

static void start_job(void)
{
    /* loaded by hand: the game still starts where there is no Direct3D, and the DLLs must not
       take the addresses that the game needs */
    HMODULE m = LoadLibraryA("d3d11.dll");
    PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN create =
        m ? (void *)GetProcAddress(m, "D3D11CreateDeviceAndSwapChain") : NULL;
    DXGI_SWAP_CHAIN_DESC s = {0};
    s.BufferCount = 1;
    s.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    s.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    s.OutputWindow = start_window;
    s.SampleDesc.Count = 1;
    s.Windowed = TRUE;
    static const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_10_0;
    /* the card of the setting graphics_card; when it is not there (any more), the one Windows chooses */
    IDXGIAdapter *card = !create || start_warp ? NULL : graphics_card_find(opt_card);
    if (opt_card[0] && !card && !start_warp)
        fprintf(stderr, "video: no graphics card \"%s\", Windows chooses\n", opt_card);
    HRESULT made = !create ? E_FAIL : create(card, card ? D3D_DRIVER_TYPE_UNKNOWN : start_warp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE,
                                            NULL, 0, &level, 1, D3D11_SDK_VERSION, &s, &chain, &dev, NULL, &ctx);
    if (card && FAILED(made)) /* that card cannot: as without the setting */
        made = create(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, &level, 1, D3D11_SDK_VERSION, &s, &chain, &dev, NULL, &ctx);
    if (card)
        IDXGIAdapter_Release(card);
    if (FAILED(made))
        return;
    IDXGIDevice *d;
    IDXGIAdapter *used;
    DXGI_ADAPTER_DESC about;
    if (SUCCEEDED(ID3D11Device_QueryInterface(dev, &IID_IDXGIDevice, (void **)&d))) { /* which card it is, for the log */
        if (SUCCEEDED(IDXGIDevice_GetAdapter(d, &used))) {
            if (SUCCEEDED(IDXGIAdapter_GetDesc(used, &about)))
                fprintf(stderr, "video: drawing with %ls\n", about.Description);
            DROP(used);
        }
        DROP(d);
    }
    IDXGIFactory *f;
    if (SUCCEEDED(IDXGISwapChain_GetParent(chain, &IID_IDXGIFactory, (void **)&f))) { /* no keys of its own */
        IDXGIFactory_MakeWindowAssociation(f, start_window, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
        DROP(f);
    }
    started = make_shaders() && make_states() &&
              texture(1024, 512, DXGI_FORMAT_R16_UINT, D3D11_BIND_SHADER_RESOURCE, &vram, &vram_view) &&
              texture(PLAIN_W, PLAIN_H, DXGI_FORMAT_B8G8R8X8_UNORM, D3D11_BIND_SHADER_RESOURCE, &plain, &plain_view);
}

/* ---- drawing --------------------------------------------------------------- */
static int send_x, send_y, send_w, send_h;

static void send_job(void) /* a part of VRAM to the graphics card */
{
    D3D11_BOX b = {(UINT)send_x, (UINT)send_y, 0, (UINT)(send_x + send_w), (UINT)(send_y + send_h), 1};
    ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)vram, 0, &b, &gpu_vram[send_y][send_x], 2048, 0);
}

static void draw_job(void)
{
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ID3D11DeviceContext_Map(ctx, (ID3D11Resource *)vbuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return;
    memcpy(m.pData, vtx, (size_t)vtx_count * sizeof vtx[0]);
    ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource *)vbuf, 0);
    /* at the PS1's size pixels are drawn where the PS1 does: by their corner, not by their middle */
    Consts c = {.size = {LEFT, WIDE, HIGH, scale == 1 ? 0.5f : 0}, .look = {(float)opt_smooth},
                .haze = {haze.haze[0], haze.haze[1], haze.haze[2], haze.sky}, .fog = {haze.start, haze.thick, haze.most},
                .light = {haze.rider[0], haze.rider[1], haze.rider[2], haze.dyed},
                .top = {haze.top[0], haze.top[1], haze.top[2], haze.plain}, .low = {haze.low[0], haze.low[1], haze.low[2], haze.by_light}};
    set_consts(&c);
    UINT stride = sizeof vtx[0], zero = 0;
    D3D11_VIEWPORT vp = {0, 0, (float)(WIDE * scale), (float)(HIGH * scale), 0, 1};
    ID3D11ShaderResourceView *none = NULL;
    ID3D11DeviceContext_PSSetShaderResources(ctx, 1, 1, &none);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &screen_rt, depth_view);
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    ID3D11DeviceContext_RSSetState(ctx, raster);
    ID3D11DeviceContext_IASetInputLayout(ctx, layout);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vbuf, &stride, &zero);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, draw_vs, NULL, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &vram_view);
    ID3D11DeviceContext_PSSetSamplers(ctx, 1, 1, &sharp_sampler);
    for (int i = 0; i < run_count; i++) {
        const Run *r = &runs[i];
        if (r->clothes >= 0)
            ID3D11DeviceContext_PSSetShaderResources(ctx, 2, 1, &sheets[r->clothes].view);
        if (r->hd >= 0)
            ID3D11DeviceContext_PSSetShaderResources(ctx, 3, 1, &hds[r->hd].view);
        RECT a = {(r->area.left - LEFT) * scale, r->area.top * scale, (r->area.right - LEFT) * scale, r->area.bottom * scale};
        ID3D11DeviceContext_RSSetScissorRects(ctx, 1, &a);
        ID3D11DeviceContext_OMSetDepthStencilState(ctx, depth_states[depth_view ? r->depth : NO_DEPTH], 0);
        if (r->how != MINUS) { /* all, or only what is not see-through */
            ID3D11DeviceContext_OMSetBlendState(ctx, blend_add, NULL, ~0u);
            ID3D11DeviceContext_PSSetShader(ctx, draw_ps[r->how == ADD ? 0 : 1], NULL, 0);
            ID3D11DeviceContext_Draw(ctx, (UINT)r->count, (UINT)r->first);
        }
        if (r->how != ADD) {
            ID3D11DeviceContext_OMSetBlendState(ctx, blend_minus, NULL, ~0u);
            ID3D11DeviceContext_PSSetShader(ctx, draw_ps[2], NULL, 0);
            ID3D11DeviceContext_Draw(ctx, (UINT)r->count, (UINT)r->first);
        }
    }
}

static void flush(void)
{
    if (run_count)
        run_job(draw_job);
    run_count = vtx_count = 0;
}

static void clip_tiles(int *x0, int *y0, int *x1, int *y1)
{
    *x0 = *x0 < 0 ? 0 : *x0;
    *y0 = *y0 < 0 ? 0 : *y0;
    *x1 = *x1 > 1023 ? 1023 : *x1;
    *y1 = *y1 > 511 ? 511 : *y1;
}

/* The primitives from here on read this part of VRAM: is the copy on the card up to date? What is
   waiting is drawn first, because it still needs the old one. */
static void need(int x0, int y0, int x1, int y1)
{
    int flushed = 0;
    clip_tiles(&x0, &y0, &x1, &y1);
    if (x0 > x1)
        return;
    u32 bits = (2u << x1 / TILE_W) - (1u << x0 / TILE_W);
    for (int row = y0 / TILE_H; row <= y1 / TILE_H; row++) {
        u32 b = stale[row] & bits;
        if (!b)
            continue;
        if (!flushed)
            flush();
        flushed = 1;
        stale[row] &= (u16)~b;
        for (int i = 0; i < 16; i++) {
            if (!(b >> i & 1))
                continue;
            int n = 1;
            while (i + n < 16 && b >> (i + n) & 1)
                n++;
            send_x = i * TILE_W;
            send_w = n * TILE_W;
            send_y = row * TILE_H;
            send_h = TILE_H;
            run_job(send_job);
            i += n;
        }
    }
}

void video_touch(int x, int y, int w, int h)
{
    int x0 = x, y0 = y, x1 = x + w - 1, y1 = y + h - 1;
    if (!video_renders)
        return;
    if (x1 > 1023 || y1 > 511) /* goes on at the other side */
        x0 = 0, y0 = 0, x1 = 1023, y1 = 511;
    clip_tiles(&x0, &y0, &x1, &y1);
    if (x0 > x1)
        return;
    for (Sheet *s = sheets; s < sheets + SHEETS; s++)
        if (x0 < s->x + s->w && x1 >= s->x && y0 < s->y + SHEET_H && y1 >= s->y)
            s->known = 0;
    touch_clock++;
    for (int row = y0 / TILE_H; row <= y1 / TILE_H; row++) {
        stale[row] |= (u16)((2u << x1 / TILE_W) - (1u << x0 / TILE_W));
        for (int col = x0 / TILE_W; col <= x1 / TILE_W; col++)
            tile_stamp[row][col] = touch_clock;
    }
}

/* Has VRAM between these corners changed since `stamp`? x may go on at the left */
static int touched_since(int x0, int y0, int x1, int y1, u32 stamp)
{
    if (x1 > 1023 && touched_since(0, y0, x1 - 1024, y1, stamp))
        return 1;
    clip_tiles(&x0, &y0, &x1, &y1);
    for (int row = y0 / TILE_H; row <= y1 / TILE_H; row++)
        for (int col = x0 / TILE_W; col <= x1 / TILE_W; col++)
            if (tile_stamp[row][col] > stamp)
                return 1;
    return 0;
}

/* Is it a flat picture: along the screen's x only u changes, along y only v? */
static int flat_picture(const VideoVtx *v, int n)
{
    int across = 0, down = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            if (v[i].x == v[j].x && v[i].y == v[j].y) /* the same corner twice, in a quad */
                continue;
            if (v[i].y == v[j].y) {
                if (v[i].v != v[j].v)
                    return 0;
                across = 1;
            }
            if (v[i].x == v[j].x) {
                if (v[i].u != v[j].u)
                    return 0;
                down = 1;
            }
        }
    return across && down;
}

/* The fingerprint of the picture between edge's corners of the page at tx, ty, with this palette; and its points into
   rgba, if it is not NULL */
static u64 picture_key(int tx, int ty, int depth, u32 clut, const u32 *edge, u8 *rgba)
{
    int cx = (int)(clut & 63) * 16, cy = (int)(clut >> 6 & 511);
    int w = (int)(edge[2] - edge[0]) + 1, h = (int)(edge[3] - edge[1]) + 1;
    u64 k = 14695981039346656037ull;
    k = (k ^ (u64)((u32)w | (u32)h << 12 | (u32)depth << 24)) * 1099511628211ull;
    for (int v = (int)edge[1]; v <= (int)edge[3]; v++) {
        const u16 *row = gpu_vram[(ty + v) & 511];
        for (int u = (int)edge[0]; u <= (int)edge[2]; u++) {
            u16 c = depth == 0 ? gpu_vram[cy][(cx + (row[(tx + u / 4) & 1023] >> (u % 4 * 4) & 15)) & 1023]
                    : depth == 1 ? gpu_vram[cy][(cx + (row[(tx + u / 2) & 1023] >> (u % 2 * 8) & 255)) & 1023]
                                 : row[(tx + u) & 1023];
            k = (k ^ c) * 1099511628211ull;
            if (rgba) {
                *rgba++ = (u8)((c & 31) * 255 / 31);
                *rgba++ = (u8)((c >> 5 & 31) * 255 / 31);
                *rgba++ = (u8)((c >> 10 & 31) * 255 / 31);
                *rgba++ = c ? 255 : 0;
            }
        }
    }
    return k;
}

static Hd *new_hd;
static const u8 *hd_pixels;
static int hd_w, hd_h;

static void hd_job(void)
{
    Hd *s = new_hd;
    D3D11_TEXTURE2D_DESC d = {.Width = (UINT)hd_w, .Height = (UINT)hd_h, .MipLevels = 0, .ArraySize = 1, .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
                              .SampleDesc = {1, 0}, .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,
                              .MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS};
    if (FAILED(ID3D11Device_CreateTexture2D(dev, &d, NULL, &s->texture)) ||
        FAILED(ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource *)s->texture, NULL, &s->view))) {
        DROP(s->texture);
        return;
    }
    ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)s->texture, 0, NULL, hd_pixels, (UINT)hd_w * 4, 0);
    ID3D11DeviceContext_GenerateMips(ctx, s->view);
}

/* The HD picture with this fingerprint on the card: its place in hds, -1 = none */
static int hd_texture(u64 key)
{
    Hd *s = hds;
    for (int i = 0; i < HDS; i++) {
        if (hds[i].view && hds[i].key == key) {
            hds[i].used = ++hd_clock;
            return i;
        }
        if (!s->view ? 0 : !hds[i].view || hds[i].used < s->used)
            s = &hds[i];
    }
    u8 *p = hd_load(key, &hd_w, &hd_h);
    if (!p)
        return -1;
    if (s->view) { /* the one not seen for longest makes room: what waits to be drawn may still need it */
        flush();
        DROP(s->view);
        DROP(s->texture);
    }
    new_hd = s;
    hd_pixels = p;
    run_job(hd_job);
    free(p);
    s->key = key;
    s->used = ++hd_clock;
    return s->view ? (int)(s - hds) : -1;
}

/* The HD picture for what is drawn from between edge's corners of the page at tx, ty: its place in hds, -1 = none.
   Each new one that is seen is kept in textures\dump if save_pictures is on */
static int hd_for(int tx, int ty, int depth, u32 clut, const u32 *edge)
{
    static u8 *points; /* of a picture that is kept */
    if ((!opt_save_pictures && (!opt_hd_pictures || !hd_any())) || edge[2] < edge[0] || edge[3] < edge[1])
        return -1;
    int shift = depth == 0 ? 2 : depth == 1 ? 1 : 0;
    u32 page = (u32)tx | (u32)ty << 10 | (u32)depth << 20, c = depth < 2 ? clut : 0;
    u32 rect = edge[0] | edge[1] << 8 | edge[2] << 16 | edge[3] << 24;
    u32 at = page * 2654435761u ^ rect * 40503u ^ c * 2246822519u;
    at ^= at >> 16; /* the box's right and bottom too: pieces of one picture often differ only there */
    at = (at * 0x45D9F3Bu ^ at >> 13) % MEMOS;
    if (!memos) {
        memos = big_buffer(MEMOS * sizeof *memos);
        points = big_buffer(MOST_POINTS * 4);
    }
    Memo *m = &memos[at];
    int x0 = tx + ((int)edge[0] >> shift), x1 = tx + ((int)edge[2] >> shift), cx = (int)(c & 63) * 16, cy = (int)(c >> 6 & 511);
    if (!m->used || m->page != page || m->rect != rect || m->clut != c || touched_since(x0, ty + (int)edge[1], x1, ty + (int)edge[3], m->stamp) ||
        (depth < 2 && touched_since(cx, cy, cx + (depth ? 255 : 15), cy, m->stamp))) {
        int w = (int)(edge[2] - edge[0]) + 1, h = (int)(edge[3] - edge[1]) + 1;
        int save = opt_save_pictures && w * h <= MOST_POINTS;
        *m = (Memo){page, c, rect, touch_clock, picture_key(tx, ty, depth, clut, edge, save ? points : NULL), -1, 1};
        if (save)
            hd_dump(m->key, points, w, h);
        if (!hd_known(m->key))
            m->hd = -2;
    }
    if (m->hd == -2 || !opt_hd_pictures)
        return -1;
    if (m->hd < 0 || hds[m->hd].key != m->key || !hds[m->hd].view)
        m->hd = hd_texture(m->key);
    if (m->hd < 0) {
        m->hd = -2; /* it cannot be read: not again until it changes */
        return -1;
    }
    hds[m->hd].used = ++hd_clock;
    return m->hd;
}

/* The clothes for what has these points (edge) of the page at x, y; -1 = none */
static int clothes_for(int x, int y, int depth, const u32 *edge)
{
    if (depth > 1)
        return -1;
    for (int i = 0; i < SHEETS; i++) {
        Sheet *s = &sheets[i];
        int per = depth ? 2 : 4;
        if (!s->view || s->deep != depth || s->y != y || x + (int)edge[0] / per < s->x || x + (int)edge[2] / per >= s->x + s->w)
            continue;
        if (!s->known) {
            s->known = s->there = 1;
            for (int k = 0; k < s->w * SHEET_H && s->there; k++)
                s->there = !s->own[k] || s->points[k] == gpu_vram[s->y + k / s->w][s->x + k % s->w];
        }
        if (s->there)
            return i;
    }
    return -1;
}

static Vtx *room(int n, int how, int clothes, int hd, const RECT *area, int depth) /* for n corners */
{
    if (!vtx)
        vtx = big_buffer(MAX_VTX * sizeof(Vtx));
    if (vtx_count + n > MAX_VTX || run_count == MAX_RUNS)
        flush();
    Run *r = run_count ? &runs[run_count - 1] : NULL;
    if (!r || r->how != how || (clothes >= 0 && r->clothes != clothes) || (hd >= 0 && r->hd != hd) || how == MINUS_TEXTURE ||
        r->depth != depth || memcmp(&r->area, area, sizeof *area)) {
        r = &runs[run_count++];
        *r = (Run){vtx_count, 0, how, clothes, hd, *area, depth};
    }
    Vtx *v = &vtx[vtx_count];
    vtx_count += n;
    r->count += n;
    return v;
}

void video_wide(int y) /* the frame that is drawn from now on, into the picture at line y, is wide */
{
    wide_now = video_renders;
    wide_pic[y >= HIGH / 2 - 16] = (u8)wide_now;
}

void video_weather(const WeatherLook *l)
{
    static const WeatherLook none = {.tint = {1, 1, 1}, .rider = {1, 1, 1}};
    l = l ? l : &none;
    if (!memcmp(&haze, l, sizeof haze))
        return;
    flush(); /* what waits has the one before */
    haze = *l;
}

static void clear_depth_job(void)
{
    if (depth_view)
        ID3D11DeviceContext_ClearDepthStencilView(ctx, depth_view, D3D11_CLEAR_DEPTH, 1, 0);
}

/* How much was loaded into the right half of VRAM, where the courses' pictures are, since the last frame */
static u32 loaded_right;

/* A course's pictures were loaded (a sheet of DATA/CRSFBD is 512 x 512): its HD pieces are read now, while the game
   loads, and not when each first comes into view in the race, which would make it miss pictures */
static void hd_course_early(void)
{
    u32 page, clut, edge[4];
    int ready = 0;
    for (int i = 0; hd_place_at(i, &page, &clut, edge); i++) {
        int depth = (int)(page >> 7 & 3);
        ready += hd_for((int)(page & 15) * 64, (int)(page >> 4 & 1) * 256, depth, clut, edge) >= 0;
    }
    if (ready)
        fprintf(stderr, "hd pictures: %d of the course ready\n", ready);
}

void video_frame_done(void)
{
    gte_exact_frame();
    if (loaded_right >= 256 * 256 && video_renders && opt_hd_pictures && !opt_save_pictures && hd_any())
        hd_course_early();
    loaded_right = 0;
    wide_now = 0;
    view_shift = 0;
    if (video_renders) { /* the next frame's riders start with nothing in front of them */
        flush();
        run_job(clear_depth_job);
    }
}

static void not_wide(int y0, int y1)
{
    if (!wide_now) {
        if (y0 < HIGH / 2 - 16)
            wide_pic[0] = 0;
        if (y1 >= HIGH / 2)
            wide_pic[1] = 0;
    }
}

/* Room on the left and right that is seen, for a picture that is 320 wide */
int port_side_room(void)
{
    int room = opt_wide && video_renders && win_h > 0 ? (240 * win_w / win_h - 320) / 2 : 0;
    return room < 0 ? 0 : room > ROOM ? ROOM : room;
}

/* Two players side by side: in the wide picture the left half goes on to the left and the right half
   to the right, so the middle of each is further out. x, w: the view on the 320 wide screen */
s32 port_view_shift(s32 x, s32 w)
{
    int half = wide_now && shown_w == 320 && w * 2 == shown_w;
    view_shift = !half ? 0 : x ? port_side_room() / 2 : -(port_side_room() / 2);
    return view_shift;
}

/* The PS1 puts corners on whole pixels, and splits a near triangle but not always the one beside it: the new corner is
   then up to a pixel off the neighbour's side, and the sky shines through. So each side goes GROW further out. The
   pictures on the screen (right angles along its sides) stay as they are. */
#define GROW 0.5f
static void grow(Vtx *t)
{
    float nx[3], ny[3], to[3][2], area = (t[1].x - t[0].x) * (t[2].y - t[0].y) - (t[2].x - t[0].x) * (t[1].y - t[0].y);
    int flat = 0, upright = 0;
    for (int i = 0; i < 3; i++) { /* the side from corner i to the next: the direction out */
        const Vtx *a = &t[i], *b = &t[(i + 1) % 3];
        float x = b->x - a->x, y = b->y - a->y, len = sqrtf(x * x + y * y);
        flat |= y == 0;
        upright |= x == 0;
        if (len == 0)
            return;
        len = area > 0 ? len : -len;
        nx[i] = y / len;
        ny[i] = -x / len;
    }
    if (area == 0 || (flat && upright))
        return;
    for (int i = 0; i < 3; i++) {
        int j = (i + 2) % 3;
        float x = nx[i] + nx[j], y = ny[i] + ny[j], k = GROW / (1 + nx[i] * nx[j] + ny[i] * ny[j]);
        float len = sqrtf(x * x + y * y) * k;
        if (!(len < 3 * GROW)) /* a sharp corner would go very far */
            k *= 3 * GROW / len;
        if (!(k < 1e6f))
            return;
        to[i][0] = x * k;
        to[i][1] = y * k;
    }
    for (int i = 0; i < 3; i++)
        t[i].x += to[i][0], t[i].y += to[i][1];
}

static void corners(const VideoVtx *v, int n, const VideoPrim *p)
{
    RECT area = {p->x0, p->y0, p->x1 + 1, p->y1 + 1};
    VideoVtx wider[6];
    if (area.right > shown_w)
        area.right = shown_w;
    if (area.left >= area.right || area.top >= area.bottom)
        return;
    not_wide(p->y0, p->y1);
    int whole = area.left == 0 && area.right == shown_w;
    if (wide_now && (whole || (area.right - area.left) * 2 == shown_w)) {
        int sides = 0;
        float left = (float)(area.left + view_shift), right = (float)(area.right + view_shift);
        if (area.left == 0)
            area.left -= ROOM;
        if (area.right == shown_w)
            area.right += ROOM;
        for (int i = 0; i < n; i++)
            sides += v[i].x == left || v[i].x == right;
        if (sides == n && !p->textured) { /* over the whole view: darkness, background */
            for (int i = 0; i < n; i++) {
                wider[i] = v[i];
                wider[i].x = (float)(v[i].x == left ? area.left : area.right);
            }
            v = wider;
        }
    }
    static const u32 weather[] = {0, F_HAZY, F_SKY, F_FLAKE, F_TRACK};
    u32 flags = (p->shape ? F_SHAPE : 0) | weather[p->weather], edge[4] = {0, 0, 255, 255}, kind = p->texpage >> 5 & 3;
    u32 piece[4];
    int clothes = -1, hd = -1;
    float add_u = 0, add_v = 0; /* so that mirrored ones stay above 0 */
    if (p->textured) {
        float u0 = v[0].u, u1 = u0, v0 = v[0].v, v1 = v0;
        for (int i = 1; i < n; i++) {
            u0 = v[i].u < u0 ? v[i].u : u0;
            u1 = v[i].u > u1 ? v[i].u : u1;
            v0 = v[i].v < v0 ? v[i].v : v0;
            v1 = v[i].v > v1 ? v[i].v : v1;
        }
        int depth = p->texpage >> 7 & 3, shift = depth == 0 ? 2 : depth == 1 ? 1 : 0;
        int tx = (p->texpage & 15) * 64, ty = (p->texpage >> 4 & 1) * 256;
        if (p->window || u0 < -0.01f || v0 < -0.01f || u1 > 256 || v1 > 256) { /* it repeats */
            edge[0] = edge[1] = 0;
            edge[2] = edge[3] = 2047;
            add_u = u0 < 0 ? 512 : 0;
            add_v = v0 < 0 ? 512 : 0;
            need(tx, ty, tx + (255 >> shift), ty + 255);
            if (tx + (255 >> shift) > 1023)
                need(0, ty, tx + (255 >> shift) - 1024, ty + 255);
        } else {
            /* the last row and column are never reached, and what is there may be another picture */
            edge[0] = (u32)(int)(u0 + 0.01f);
            edge[1] = (u32)(int)(v0 + 0.01f);
            edge[2] = (u32)(int)(u1 > u0 ? u1 - 0.01f : u1) & 255;
            edge[3] = (u32)(int)(v1 > v0 ? v1 - 0.01f : v1) & 255;
            int x0 = tx + ((int)edge[0] >> shift), x1 = tx + ((int)edge[2] >> shift);
            need(x0, ty + (int)edge[1], x1, ty + (int)edge[3]);
            if (x1 > 1023)
                need(0, ty + (int)edge[1], x1 - 1024, ty + (int)edge[3]);
            /* a slice of the sky (Sky_Draw.c): its strip of 768 x 256 is on six pages from x 640, and its HD picture is
               the whole strip, so the slice's u goes on from where its page is in the strip */
            int sky = depth == 1 && p->clut == SKY_CLUT && ty == 0 && tx >= SKY_X && !p->soft &&
                      (p->shape || !flat_picture(v, n)); /* the title screen has that palette and pages too, flat */
            static const u32 whole_sky[4] = {0, 0, SKY_W - 1, SKY_H - 1};
            if (sky && (hd = hd_for(SKY_X, 0, 1, p->clut, whole_sky)) >= 0) {
                memcpy(edge, whole_sky, sizeof edge);
                add_u = (float)((tx - SKY_X) << shift);
                flags |= F_HD;
            }
            clothes = sky ? -1 : clothes_for(tx, ty, depth, edge);
            if (clothes >= 0) { /* and how far the page is to the right of them */
                edge[0] |= (u32)(1024 + (tx - sheets[clothes].x) * (depth ? 2 : 4)) << 16;
                flags |= F_CLOTHES;
            } else if (!p->soft && !sky) {
                /* in a piece of a course picture: the whole piece, the first of those round it that has an HD picture
                   (courses share pictures, each cut with its own box); a flat picture as it is */
                int from = 0, placed = 0;
                if (opt_hd_pictures && hd_any())
                    while (hd < 0 && hd_place(p->texpage & 0x19F, depth < 2 ? p->clut : 0, edge, piece, &from)) {
                        placed = 1;
                        if ((hd = hd_for(tx, ty, depth, p->clut, piece)) >= 0)
                            memcpy(edge, piece, sizeof edge);
                    }
                if (!placed && !p->depth && flat_picture(v, n))
                    hd = hd_for(tx, ty, depth, p->clut, edge);
                if (hd >= 0)
                    flags |= F_HD;
            }
        }
        if (shift) {
            int cx = (p->clut & 63) * 16, cy = p->clut >> 6 & 511;
            need(cx, cy, cx + (depth ? 255 : 15), cy);
        }
        flags |= F_TEXTURE | (p->raw ? F_RAW : 0);
    }
    if (p->semi)
        flags |= F_SEMI | kind << F_KIND;
    if (p->textured && p->soft)
        flags |= (p->soft >> 8 == VIDEO_SOFT_SPRAY ? F_SPRAY : F_SHADOW) | (u32)(p->soft & 255) << F_NUMBER;
    Vtx *o = room(n, !p->semi || kind != 2 ? ADD : p->textured ? MINUS_TEXTURE : MINUS, clothes, hd, &area,
                  !p->depth ? NO_DEPTH : p->semi ? DEPTH_SEEN : DEPTH);
    for (int i = 0; i < n; i++, o++) {
        *o = (Vtx){v[i].x, v[i].y, v[i].w, v[i].z, v[i].rgb, v[i].u + add_u, v[i].v + add_v, p->texpage, p->clut, p->window, flags, {0}};
        memcpy(o->edge, edge, sizeof edge);
    }
    if (p->grow && n == 3 && wide_now && !p->semi && scale > 1)
        grow(o - 3);
}

void video_triangle(const VideoVtx *v, const VideoPrim *p)
{
    corners(v, 3, p);
}

void video_quad(const VideoVtx *v, const VideoPrim *p)
{
    VideoVtx t[6] = {v[0], v[1], v[2], v[1], v[2], v[3]};
    corners(t, 6, p);
}

static void block(int x, int y, int w, int h, u32 rgb, int sx, int sy, int copy)
{
    RECT all = {-ROOM, 0, shown_w + ROOM, HIGH};
    if (x >= shown_w || w <= 0 || h <= 0)
        return;
    not_wide(y, y + h - 1);
    if (w > shown_w - x)
        w = shown_w - x;
    if (wide_now && !copy && x == 0 && w == shown_w)
        x -= ROOM, w += 2 * ROOM;
    if (copy)
        need(sx, sy, sx + w - 1, sy + h - 1);
    Vtx *o = room(6, ADD, -1, -1, &all, NO_DEPTH);
    for (int i = 0; i < 6; i++) {
        int right = i == 1 || i == 3 || i == 5, low = i == 2 || i >= 4;
        o[i] = (Vtx){(float)(x + right * w), (float)(y + low * h), 1, 0, rgb, (float)(sx + right * w), (float)(sy + low * h),
                     0, 0, 0, copy ? F_TEXTURE | F_RAW | F_COPY : 0, {0, 0, 1023, 511}};
    }
}

/* tests: CB2_CRACKS clears to magenta and Sky_Draw.c leaves the sky out, so that gaps between the faces of a course
   show */
int port_no_sky(void)
{
    static int cracks = -1;
    if (cracks < 0)
        cracks = getenv("CB2_CRACKS") != NULL;
    return cracks;
}

void video_fill(int x, int y, int w, int h, u32 rgb)
{
    if (port_no_sky())
        rgb = 0xFF00FF;
    if (video_renders)
        block(x, y, w, h, rgb, 0, 0, 0);
}

void video_loaded(int x, int y, int w, int h)
{
    if (x >= 512 && w > 0 && h > 0)
        loaded_right += (u32)w * (u32)h;
    if (video_renders)
        block(x, y, w, h, 0, x, y, 1);
}

static int copy_from[2], copy_to[2], copy_size[2];

static void copy_job(void)
{
    D3D11_BOX a = {(UINT)((copy_from[0] - LEFT) * scale), (UINT)(copy_from[1] * scale), 0,
                   (UINT)((copy_from[0] - LEFT + copy_size[0]) * scale), (UINT)((copy_from[1] + copy_size[1]) * scale), 1};
    D3D11_BOX b = {0, 0, 0, a.right - a.left, a.bottom - a.top, 1};
    /* by way of another texture: it may go over itself */
    ID3D11DeviceContext_CopySubresourceRegion(ctx, (ID3D11Resource *)spare, 0, 0, 0, 0, (ID3D11Resource *)screen, 0, &a);
    ID3D11DeviceContext_CopySubresourceRegion(ctx, (ID3D11Resource *)screen, 0, (UINT)((copy_to[0] - LEFT) * scale),
                                              (UINT)(copy_to[1] * scale), 0, (ID3D11Resource *)spare, 0, &b);
}

/* A piece of a picture keeps its resolution when it is copied into another picture */
void video_copied(int sx, int sy, int x, int y, int w, int h)
{
    if (!video_renders || x >= shown_w)
        return;
    not_wide(y, y + h - 1);
    if (sx + w > shown_w || x + w > shown_w || sy + h > HIGH || y + h > HIGH) {
        video_loaded(x, y, w, h);
        return;
    }
    flush();
    copy_from[0] = sx, copy_from[1] = sy, copy_to[0] = x, copy_to[1] = y, copy_size[0] = w, copy_size[1] = h;
    run_job(copy_job);
}

static Sheet *new_sheet;
static const u8 *new_pixels;

static void clothes_job(void)
{
    Sheet *s = new_sheet;
    D3D11_TEXTURE2D_DESC d = {.Width = SHEET_W * SHARP, .Height = SHEET_H * SHARP, .MipLevels = 4, .ArraySize = 1, .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
                              .SampleDesc = {1, 0}, .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,
                              .MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS};
    if (!s->view && (FAILED(ID3D11Device_CreateTexture2D(dev, &d, NULL, &s->texture)) ||
                     FAILED(ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource *)s->texture, NULL, &s->view)))) {
        DROP(s->texture);
        return;
    }
    ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)s->texture, 0, NULL, new_pixels, SHEET_W * SHARP * 4, 0);
    ID3D11DeviceContext_GenerateMips(ctx, s->view);
}

int video_has_clothes(void) { return started; }

void video_clothes(int x, int y, int deep, const u8 *rgba)
{
    static u32 age;
    Sheet *s = sheets;
    for (int i = 1; i < SHEETS; i++) /* the same place, or the oldest */
        if (!(s->view && s->x == x && s->y == y) && ((sheets[i].view && sheets[i].x == x && sheets[i].y == y) || sheets[i].age < s->age))
            s = &sheets[i];
    if (!started)
        return;
    flush(); /* what is waiting may wear the old ones */
    if (!s->points) {
        s->points = big_buffer(SHEET_W / 2 * SHEET_H * sizeof(u16));
        s->own = big_buffer(SHEET_W / 2 * SHEET_H);
    }
    s->x = x, s->y = y, s->w = deep ? SHEET_W / 2 : SHEET_W / 4, s->deep = deep, s->age = ++age;
    for (int i = 0; i < s->w * SHEET_H; i++) {
        s->points[i] = gpu_vram[y + i / s->w][x + i % s->w];
        s->own[i] = rgba[((size_t)(i / s->w) * SHEET_W * SHARP * SHARP + (size_t)(i % s->w * (SHEET_W / s->w) * SHARP)) * 4 + 3];
    }
    s->known = s->there = 1;
    new_sheet = s;
    new_pixels = rgba;
    run_job(clothes_job);
}

/* ---- size and options ------------------------------------------------------- */
static void screen_job(void)
{
    DROP(screen_rt);
    DROP(screen_view);
    DROP(screen);
    DROP(spare);
    DROP(depth_view);
    DROP(depth);
    scale = want_scale;
    if (!texture(WIDE * scale, HIGH * scale, DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,
                 &screen, &screen_view) ||
        !texture(WIDE * scale, HIGH * scale, DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_BIND_SHADER_RESOURCE, &spare, NULL) ||
        FAILED(ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource *)screen, NULL, &screen_rt))) {
        DROP(screen_rt);
        return;
    }
    static const float black[4] = {0, 0, 0, 1};
    ID3D11DeviceContext_ClearRenderTargetView(ctx, screen_rt, black);
    /* without it, everything is drawn as without the depth test */
    if (texture(WIDE * scale, HIGH * scale, DXGI_FORMAT_D32_FLOAT, D3D11_BIND_DEPTH_STENCIL, &depth, NULL) &&
        FAILED(ID3D11Device_CreateDepthStencilView(dev, (ID3D11Resource *)depth, NULL, &depth_view)))
        depth_view = NULL;
    clear_depth_job();
}

/* Start again from what is in VRAM, for pictures that are drawn only once */
static void start_over(void)
{
    vtx_count = run_count = 0;
    memset(stale, 0xFF, sizeof stale);
    for (int i = 0; i < SHEETS; i++)
        sheets[i].known = 0;
    if (memos)
        memset(memos, 0, MEMOS * sizeof *memos);
    video_loaded(0, 0, shown_w, HIGH);
}

void video_options(void)
{
    if (!started)
        return;
    flush();
    int lines = win_h > 0 ? win_h : 240, on = opt_graphics == GRAPHICS_MODERN;
    want_scale = opt_resolution ? opt_resolution : (lines + 239) / 240; /* at least as fine as the window */
    if (want_scale > MAX_SCALE)
        want_scale = MAX_SCALE;
    while (on && (want_scale != scale || !screen_rt)) {
        run_job(screen_job);
        video_renders = 0; /* so that it starts over */
        if (!screen_rt && --want_scale < 1) /* less memory? */
            on = 0;
    }
    if (on && !video_renders) {
        video_renders = 1;
        start_over();
    }
    video_renders = on;
}

/* For state.c: what a saved state must have of the picture. loaded: it goes on with what VRAM has now */
void video_state(int *v, int loaded)
{
    if (!loaded) {
        v[0] = shown_w, v[1] = wide_now, v[2] = view_shift;
        return;
    }
    shown_w = v[0];
    wide_now = 0;
    wide_pic[0] = wide_pic[1] = 0;
    if (video_renders)
        start_over();
    wide_now = v[1] && video_renders;
    view_shift = wide_now ? v[2] : 0;
}

static void resize_job(void)
{
    ID3D11Texture2D *t;
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 0, NULL, NULL);
    DROP(back);
    IDXGISwapChain_ResizeBuffers(chain, 0, (UINT)win_w, (UINT)win_h, DXGI_FORMAT_UNKNOWN, 0);
    if (SUCCEEDED(IDXGISwapChain_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&t))) {
        ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource *)t, NULL, &back);
        DROP(t);
    }
}

void video_resize(int w, int h)
{
    if (!started || w <= 0 || h <= 0 || (back && w == win_w && h == win_h))
        return;
    win_w = w;
    win_h = h;
    run_job(resize_job);
    video_options();
}

int video_start(void *window, int warp)
{
    job_there = CreateEventA(NULL, FALSE, FALSE, NULL);
    job_done = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (!job_there || !job_done || !CreateThread(NULL, 0, worker, NULL, 0, NULL))
        return 0;
    start_window = window;
    start_warp = warp;
    run_job(start_job);
    if (!started)
        fprintf(stderr, "video: no Direct3D 11, showing the PS1 picture\n");
    return started;
}

/* ---- showing it -------------------------------------------------------------- */
static int show_x, show_y, show_w, show_h, show_room;
static const u32 *show_pixels;

/* Words over the picture, at the lower left: a message for a second and a half, above it the sign of fast forward */
static struct {
    u32 *pixels;
    int w, h, left; /* left: pictures, or -1 = until it is taken away */
} words[2];

void video_words(int place, const u32 *pixels, int w, int h)
{
    if (!pixels) {
        words[place].left = 0;
        return;
    }
    if (!words[place].pixels)
        words[place].pixels = big_buffer(PLAIN_W * PLAIN_H * sizeof(u32));
    int to_w = words[place].w = w < PLAIN_W ? w : PLAIN_W;
    words[place].h = h < PLAIN_H ? h : PLAIN_H;
    for (int y = 0; y < words[place].h; y++)
        memcpy(words[place].pixels + y * to_w, pixels + y * w, (size_t)to_w * 4);
    words[place].left = place == WORDS_FAST ? -1 : 90;
}

static void show_words(void)
{
    float low = (float)win_h;
    for (int i = 0; i < 2; i++) {
        if (!words[i].left)
            continue;
        if (words[i].left > 0)
            words[i].left--;
        float w = (float)words[i].w, h = (float)words[i].h, edge = (float)(int)(h / 2);
        D3D11_BOX b = {0, 0, 0, (UINT)words[i].w, (UINT)words[i].h, 1};
        D3D11_VIEWPORT vp = {edge, low -= h + edge, w, h, 0, 1};
        Consts c = {.from = {0, 0, w / PLAIN_W, h / PLAIN_H}, .look = {0, 0, 240}, .texels = {PLAIN_W, PLAIN_H, w, h}};
        ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)plain, 0, &b, words[i].pixels, (UINT)words[i].w * 4, 0);
        set_consts(&c);
        ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
        ID3D11DeviceContext_PSSetShaderResources(ctx, 1, 1, &plain_view);
        ID3D11DeviceContext_Draw(ctx, 4, 0);
    }
}

static void show_job(void)
{
    if (!back)
        return;
    float unit = show_pixels ? 1 : (float)scale;
    float tex_w = show_pixels ? PLAIN_W : WIDE * unit, tex_h = show_pixels ? PLAIN_H : HIGH * unit;
    float x = show_pixels ? 0 : (float)(show_x - LEFT) * unit, y = show_pixels ? 0 : (float)show_y * unit;
    if (show_pixels) {
        D3D11_BOX b = {0, 0, 0, (UINT)show_w, (UINT)show_h, 1};
        ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)plain, 0, &b, show_pixels, (UINT)show_w * 4, 0);
    }
    /* as large as fits: 4 to 3, or wider */
    float w = (float)win_w, h = (float)win_h, shape = 4.0f / 3 * (float)show_w / (float)(show_w - 2 * show_room);
    if (w > h * shape * 0.99f && w < h * shape * 1.01f)
        ; /* no thin black lines */
    else if (w > h * shape)
        w = h * shape;
    else
        h = w / shape;
    D3D11_VIEWPORT vp = {(float)(int)(((float)win_w - w) / 2), (float)(int)(((float)win_h - h) / 2), w, h, 0, 1};
    RECT all = {0, 0, win_w, win_h};
    Consts c = {
        .from = {x / tex_w, y / tex_h, (x + (float)show_w * unit) / tex_w, (y + (float)show_h * unit) / tex_h},
        .look = {0, (float)opt_effect, 240, (float)(opt_smooth_edges && !show_pixels)},
        .texels = {tex_w, tex_h, w, h},
    };
    set_consts(&c);
    static const float black[4] = {0, 0, 0, 1};
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &back, NULL);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, back, black);
    ID3D11DeviceContext_OMSetBlendState(ctx, NULL, NULL, ~0u);
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    ID3D11DeviceContext_RSSetState(ctx, raster);
    ID3D11DeviceContext_RSSetScissorRects(ctx, 1, &all);
    ID3D11DeviceContext_IASetInputLayout(ctx, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(ctx, show_vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, show_ps, NULL, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 1, 1, show_pixels ? &plain_view : &screen_view);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sampler);
    ID3D11DeviceContext_Draw(ctx, 4, 0);
    show_words();
    IDXGISwapChain_Present(chain, 0, 0);
}

void video_show(int x, int y, int w, int h, const u32 *pixels)
{
    if (!started)
        return;
    if (w != shown_w) { /* the textures begin somewhere else now */
        flush();
        shown_w = w;
        if (video_renders)
            start_over();
    }
    flush();
    show_room = !pixels && w == 320 && wide_pic[y >= HIGH / 2 - 16] ? port_side_room() : 0;
    show_x = x - show_room;
    show_y = y;
    show_w = w + 2 * show_room;
    show_h = h;
    show_pixels = pixels;
    run_job(show_job);
}

/* ---- for tests ---------------------------------------------------------------- */
static u32 *read_to;
static ID3D11Texture2D *read_from;
static int read_x, read_y, read_w, read_h;

static void read_job(void)
{
    D3D11_TEXTURE2D_DESC d;
    ID3D11Texture2D *t, *from = read_from;
    D3D11_MAPPED_SUBRESOURCE m;
    if (!from && FAILED(IDXGISwapChain_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&from)))
        return;
    ID3D11Texture2D_GetDesc(from, &d);
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (SUCCEEDED(ID3D11Device_CreateTexture2D(dev, &d, NULL, &t))) {
        ID3D11DeviceContext_CopyResource(ctx, (ID3D11Resource *)t, (ID3D11Resource *)from);
        if (SUCCEEDED(ID3D11DeviceContext_Map(ctx, (ID3D11Resource *)t, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < read_h; y++)
                memcpy(read_to + y * read_w, (u8 *)m.pData + (size_t)(read_y + y) * m.RowPitch + (size_t)read_x * 4,
                       (size_t)read_w * 4);
            ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource *)t, 0);
        }
        DROP(t);
    }
    if (!read_from)
        DROP(from);
}

void video_read(int x, int y, int w, int h, u32 *out, int *scaled)
{
    flush();
    *scaled = scale;
    read_from = screen;
    read_to = out;
    read_x = (x - LEFT) * scale, read_y = y * scale, read_w = w * scale, read_h = h * scale;
    if (out)
        run_job(read_job);
}

void video_read_window(u32 *out)
{
    read_from = NULL;
    read_to = out;
    read_x = read_y = 0, read_w = win_w, read_h = win_h;
    run_job(read_job);
}
