// 3Dash for Nintendo DS - ARM9 (game, 3D renderer, menus)
#include "hw.h"
#include "phys.h"
#include "levelconv.h"
#include "audio.h"
#include "tex.h"
#include "../build/assets.h"

void *memcpy(void *d, const void *s, unsigned n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned n) { u8 *a = d; while (n--) *a++ = (u8)c; return d; }

#define F12(x) ((int)((x) * 4096))

// 16-bit (RGBA5551) framebuffers: top = sky layer behind the 3D scene, bottom = menu / HUD
static u16 fb_top[256 * 192] __attribute__((aligned(4)));
static u16 fb_bot[256 * 192] __attribute__((aligned(4)));
static u16 bot_bg[256 * 192] __attribute__((aligned(4)));      // SkyBox tinted blue = menu background

static void blit(volatile u32 *vram, const u16 *fb) {
    const u32 *s = (const u32*)fb;
    for (int i = 0; i < 256 * 192 / 2; i++) vram[i] = s[i];
}
static void wait_vblank(void) { while (REG_VCOUNT == 192) ; while (REG_VCOUNT != 192) ; }

// ---------------------------------------------------------------- 2D drawing into the bottom framebuffer
#define RGB(r, g, b) ((u16)((((r) >> 3) | (((g) >> 3) << 5) | (((b) >> 3) << 10)) | 0x8000))
#define C_PANEL  RGB(25, 30, 60)
#define C_SEL    RGB(30, 60, 140)
#define C_SELHI  RGB(130, 180, 255)
#define C_BAR    RGB(10, 12, 30)
#define C_FILL   RGB(60, 200, 90)
static void fill_rect(u16 *fb, int x, int y, int w, int h, u16 c) {
    for (int j = y; j < y + h; j++) { if (j < 0 || j > 191) continue; for (int i = x; i < x + w; i++) if (i >= 0 && i < 256) fb[j * 256 + i] = c; }
}
static void blit_icon(u16 *fb, int icon, int x, int y) {
    int w = icon_w[icon], h = icon_h[icon];
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        u16 c = icon_px[icon][j * w + i]; if ((c & 0x8000) && x + i >= 0 && x + i < 256 && y + j >= 0 && y + j < 192) fb[(y + j) * 256 + x + i] = c;
    }
}
static int text_width(const char *s) { int w = 0; for (; *s; s++) { int c = *s - 32; if (c < 0 || c > 94) c = 0; w += font_w[c][1]; } return w; }
enum { COL_WHITE = 0, COL_YELLOW = 1, COL_GREEN = 2, COL_RED = 3, COL_DARK = 4 };
static const u8 text_rgb[5][3] = { {255,255,255}, {255,236,90}, {120,255,140}, {255,120,120}, {10,12,30} };
static void text1(u16 *fb, int x, int y, const char *s, int col) {
    int cr = text_rgb[col][0] >> 3, cg = text_rgb[col][1] >> 3, cb = text_rgb[col][2] >> 3;
    for (; *s; s++) {
        int c = *s - 32; if (c < 0 || c > 94) c = 0;
        const u8 *g = &font_px[c * 272]; int lx = x + font_w[c][0];
        for (int j = 0; j < 17; j++) for (int i = 0; i < 16; i++) {
            int v = g[j * 16 + i]; if (!v) continue;                 // v = 1..3 glyph coverage
            int px = lx + i, py = y + j; if (px < 0 || px > 255 || py < 0 || py > 191) continue;
            u16 o = fb[py * 256 + px]; int r = o & 31, gg = (o >> 5) & 31, b = (o >> 10) & 31;
            r += (cr - r) * v / 3; gg += (cg - gg) * v / 3; b += (cb - b) * v / 3;
            fb[py * 256 + px] = r | (gg << 5) | (b << 10) | 0x8000;
        }
        x += font_w[c][1];
    }
}
static void text(u16 *fb, int x, int y, const char *s, int col) {
    text1(fb, x + 1, y + 1, s, COL_DARK); text1(fb, x, y, s, col);
}
static void text_c(u16 *fb, int cx, int y, const char *s, int col) { text(fb, cx - text_width(s) / 2, y, s, col); }
static char *itoa(int v, char *b) {
    char t[12]; int n = 0; if (v == 0) t[n++] = '0'; while (v > 0) { t[n++] = '0' + v % 10; v /= 10; }
    int k = 0; while (n) b[k++] = t[--n]; b[k] = 0; return b;
}
static void scat(char *d, const char *s) { while (*d) d++; while ((*d++ = *s++)) ; }

// ---------------------------------------------------------------- 3D
static int cur_tex = -1;
static inline void settex(int t) {
    if (t == cur_tex) return; cur_tex = t;
    GFX_TEX_FORMAT = tex[t].param; GFX_PAL_FORMAT = tex[t].pal;
}
#define POLY_SOLID (0x1F0000u | (3u << 6))
#define POLY_WIRE  (0x000000u | (3u << 6))
static inline void vtx(int x, int y, int z) { GFX_VERTEX16 = ((u32)(y & 0xFFFF) << 16) | (x & 0xFFFF); GFX_VERTEX16 = z & 0xFFFF; }
static inline void tc(int u, int v) { GFX_TEX_COORD = ((u32)(v & 0xFFFF) << 16) | (u & 0xFFFF); }
static inline void quad(u32 col, int um, int vm, int x0,int y0,int z0, int x1,int y1,int z1, int x2,int y2,int z2, int x3,int y3,int z3) {
    GFX_COLOR = col; GFX_BEGIN = 1;
    tc(0, vm); vtx(x0,y0,z0); tc(um, vm); vtx(x1,y1,z1); tc(um, 0); vtx(x2,y2,z2); tc(0, 0); vtx(x3,y3,z3);
}
static inline u32 shade(int r, int g, int b, int k) { return ((r * k >> 8) > 31 ? 31 : (r * k >> 8)) | (((g * k >> 8) > 31 ? 31 : (g * k >> 8)) << 5) | (((b * k >> 8) > 31 ? 31 : (b * k >> 8)) << 10); }
#define H 2048
static inline void trans(int x, int y, int z) { MTX_TRANSLATE = x; MTX_TRANSLATE = y; MTX_TRANSLATE = z; }
static inline void rotz(int deg) {
    deg %= 360; if (deg < 0) deg += 360;
    int s = sin_tab[deg], c = sin_tab[(deg + 90) % 360];
    MTX_MULT3x3 = c; MTX_MULT3x3 = s; MTX_MULT3x3 = 0; MTX_MULT3x3 = -s; MTX_MULT3x3 = c; MTX_MULT3x3 = 0;
    MTX_MULT3x3 = 0; MTX_MULT3x3 = 0; MTX_MULT3x3 = 4096;
}
static inline void roty(int deg) {
    deg %= 360; if (deg < 0) deg += 360;
    int s = sin_tab[deg], c = sin_tab[(deg + 90) % 360];
    MTX_MULT3x3 = c; MTX_MULT3x3 = 0; MTX_MULT3x3 = -s; MTX_MULT3x3 = 0; MTX_MULT3x3 = 4096; MTX_MULT3x3 = 0;
    MTX_MULT3x3 = s; MTX_MULT3x3 = 0; MTX_MULT3x3 = c;
}
static inline void rotx(int deg) {
    deg %= 360; if (deg < 0) deg += 360;
    int s = sin_tab[deg], c = sin_tab[(deg + 90) % 360];
    MTX_MULT3x3 = 4096; MTX_MULT3x3 = 0; MTX_MULT3x3 = 0; MTX_MULT3x3 = 0; MTX_MULT3x3 = c; MTX_MULT3x3 = s;
    MTX_MULT3x3 = 0; MTX_MULT3x3 = -s; MTX_MULT3x3 = c;
}

static void gfx_init(void) {
    GFX_STATUS = GFX_STATUS;
    REG_DISP3DCNT = 1 | 4 | 8;                 // texturing, alpha test, alpha blend
    GFX_ALPHA_TEST = 0;
    GFX_CLEAR_COLOR = 0x3F000000;              // alpha 0 -> BG layers show through
    GFX_CLEAR_DEPTH = 0x7FFF;
    GFX_VIEWPORT = 0xBFFF0000;
    MTX_CONTROL = 0; MTX_IDENTITY = 0;
    // perspective: fov 40 deg, aspect 4:3, near 1, far 60
    static const int pm[16] = { 8439 /*f/a*/, 0, 0, 0,  0, 11252 /*f*/, 0, 0,  0, 0, -4235, -4096,  0, 0, -8331, 0 };
    for (int i = 0; i < 16; i++) MTX_MULT4x4 = pm[i];
    MTX_CONTROL = 1; MTX_IDENTITY = 0;
}
static int cam_x, cam_y;      // 20.12 world units
static int pitch = 7;
static void cam_apply(void) {
    MTX_CONTROL = 1; MTX_IDENTITY = 0;
    rotx(pitch);
    trans(-cam_x, -cam_y, -F12(13.5));
}
static int cur_ground = 0;                              // which Ground texture (Ground / Ground2 / Ground3)
static int tint_r = 10, tint_g = 20, tint_b = 31;      // blocks / spikes
static int gnd_r = 10, gnd_g = 20, gnd_b = 31;         // ground + ceiling
static int frame_no;

static void draw_block(int x, int y, int top, int bottom, int left, int right, int fill) {
    settex(fill ? TEX_BLOCKFILL : TEX_BLOCK);
    MTX_PUSH = 0; trans(x * 4096 + H, y * 4096 + H, 0);
    quad(shade(tint_r, tint_g, tint_b, 230), 512, 512, -H,-H,H, H,-H,H, H,H,H, -H,H,H);
    if (top)    quad(shade(tint_r, tint_g, tint_b, 300), 512, 512, -H,H,H, H,H,H, H,H,-H, -H,H,-H);
    if (bottom) quad(shade(tint_r, tint_g, tint_b, 140), 512, 512, -H,-H,-H, H,-H,-H, H,-H,H, -H,-H,H);
    if (left)   quad(shade(tint_r, tint_g, tint_b, 150), 512, 512, -H,-H,-H, -H,-H,H, -H,H,H, -H,H,-H);
    if (right)  quad(shade(tint_r, tint_g, tint_b, 150), 512, 512, H,-H,H, H,-H,-H, H,H,-H, H,H,H);
    MTX_POP = 1;
}
static inline void notex(void) { GFX_TEX_FORMAT = 0; cur_tex = -1; }
static void draw_spike(int x, int y, int rotc) {
    MTX_PUSH = 0; trans(x * 4096 + H, y * 4096 + H, 0);
    if (rotc) rotz(-90 * rotc);                    // editor rotation is clockwise
    notex();
    GFX_POLY_FORMAT = POLY_SOLID;
    quad(shade(tint_r, tint_g, tint_b, 330), 512, 512, -H,-H,H, 0,H,H, 0,H,-H, -H,-H,-H);
    quad(shade(tint_r, tint_g, tint_b, 200), 512, 512, H,-H,H, H,-H,-H, 0,H,-H, 0,H,H);
    settex(TEX_SPIKE); GFX_COLOR = 0x7FFF; GFX_BEGIN = 0;       // SpikeTexture.ntft on the spike face
    tc(0, 512); vtx(-H,-H,H + 4); tc(512, 512); vtx(H,-H,H + 4); tc(256, 0); vtx(0,H,H + 4);
    notex();
    GFX_POLY_FORMAT = POLY_WIRE; GFX_COLOR = 0x7FFF; GFX_BEGIN = 0;
    vtx(-H,-H,H + 16); vtx(H,-H,H + 16); vtx(0,H,H + 16);
    GFX_POLY_FORMAT = POLY_SOLID;
    MTX_POP = 1;
}
static void draw_pad(int x, int y, int rotc, u32 col) {
    MTX_PUSH = 0; trans(x * 4096 + H, y * 4096 + (rotc == 2 ? F12(0.88) : F12(0.12)), 0);
    notex();
    quad(col, 512, 512, -1700,-500,1400, 1700,-500,1400, 1700,500,1400, -1700,500,1400);
    quad(shade(31,31,31,256), 512, 512, -1700,500,1400, 1700,500,1400, 1700,500,-1400, -1700,500,-1400);
    GFX_POLY_FORMAT = POLY_WIRE; GFX_COLOR = 0x7FFF; GFX_BEGIN = 1;
    vtx(-1700,-500,1420); vtx(1700,-500,1420); vtx(1700,500,1420); vtx(-1700,500,1420);
    GFX_POLY_FORMAT = POLY_SOLID;
    MTX_POP = 1;
}
static void draw_modeportal(int x, int y, u32 col) {          // cube / ship portal: tinted panel + outline
    MTX_PUSH = 0; trans(x * 4096 + H, y * 4096 + H, 0);
    notex();
    quad(col, 512, 512, 0,-H,F12(1.1), 0,-H,F12(-1.1), 0,H,F12(-1.1), 0,H,F12(1.1));
    GFX_POLY_FORMAT = POLY_WIRE; GFX_COLOR = 0x7FFF; GFX_BEGIN = 1;
    vtx(0,-H,F12(1.1)); vtx(0,-H,F12(-1.1)); vtx(0,H,F12(-1.1)); vtx(0,H,F12(1.1));
    GFX_POLY_FORMAT = POLY_SOLID;
    MTX_POP = 1;
}
static void draw_endline(int endx) {
    MTX_PUSH = 0; trans(endx * 4096 + H, F12(6.5), 0);
    notex();
    quad(shade(4, 31, 12, 256), 512, 512, 0,-26624,F12(1.3), 0,-26624,F12(-1.3), 0,26624,F12(-1.3), 0,26624,F12(1.3));
    GFX_POLY_FORMAT = POLY_WIRE; GFX_COLOR = 0x7FFF; GFX_BEGIN = 1;
    vtx(0,-26624,F12(1.3)); vtx(0,-26624,F12(-1.3)); vtx(0,26624,F12(-1.3)); vtx(0,26624,F12(1.3));
    GFX_POLY_FORMAT = POLY_SOLID;
    MTX_POP = 1;
}
static void draw_billboard(int tid, int cxp, int cyp, int hs, u32 col) {
    settex(tid);
    MTX_PUSH = 0; trans(cxp, cyp, F12(0.3));
    quad(col, tex[tid].w * 16, tex[tid].h * 16, -hs,-hs,0, hs,-hs,0, hs,hs,0, -hs,hs,0);
    MTX_POP = 1;
}
static void draw_portal(int x, int y, int flip) {
    settex(flip ? TEX_GRAVY : TEX_GRAVB);
    MTX_PUSH = 0; trans(x * 4096 + H, y * 4096 + H, 0);
    quad(0x7FFF, 512, 512, 0,-H,F12(1.1), 0,-H,F12(-1.1), 0,H,F12(-1.1), 0,H,F12(1.1));
    MTX_POP = 1;
}
static void draw_cube(int cxp, int cyp, int rot, int sc) {
    settex(TEX_PLAYER);
    MTX_PUSH = 0; trans(cxp, cyp, 0); rotz(rot);
    if (sc != 4096) { MTX_SCALE = sc; MTX_SCALE = sc; MTX_SCALE = sc; }
    quad(0x7FFF, 512, 512, -H,-H,H, H,-H,H, H,H,H, -H,H,H);
    quad(shade(31, 31, 31, 200), 512, 512, -H,H,H, H,H,H, H,H,-H, -H,H,-H);
    quad(shade(31, 31, 31, 140), 512, 512, -H,-H,-H, H,-H,-H, H,-H,H, -H,-H,H);
    quad(shade(31, 31, 31, 170), 512, 512, -H,-H,-H, -H,-H,H, -H,H,H, -H,H,-H);
    quad(shade(31, 31, 31, 170), 512, 512, H,-H,H, H,-H,-H, H,H,-H, H,H,H);
    MTX_POP = 1;
}
// A textured slab, centred at (x,y,z) with half sizes (hx,hy) in the XY plane or (hx,hz) in XZ. All
// vertex coordinates stay within the DS +-8 unit vertex range by moving the origin with the matrix.
static void slab_front(int xc, int yc, int hy, int u, int v, u32 col) {      // vertical face at z=+0.5, 8 blocks wide
    MTX_PUSH = 0; trans(xc, yc, F12(0.5));
    quad(col, u, v, -16384,-hy,0, 16384,-hy,0, 16384,hy,0, -16384,hy,0);
    MTX_POP = 1;
}
static void slab_flat(int xc, int yc, u32 col, int ytop) {                   // horizontal Ground.ntft plane, 8 blocks wide, 24 deep (4 strips of the 256x192 tile)
    (void)ytop;
    for (int k = 0; k < 4; k++) {
        MTX_PUSH = 0; trans(xc, yc, F12(1) - 3 * 4096 - k * 6 * 4096);
        quad(col, 4096, 3072, -16384,0,12288, 16384,0,12288, 16384,0,-12288, -16384,0,-12288);
        MTX_POP = 1;
    }
}
static void draw_floor_and_ceiling(void) {
    int x0 = (cam_x >> 12) - 12;
    GFX_POLY_FORMAT = POLY_SOLID;
    for (int i = 0; i < 5; i++) {
        int xc = (x0 + i * 8 + 4) * 4096;
        settex(TEX_GROUND + cur_ground);                                 // tintable ground (vertex colour = level ground colour)
        slab_flat(xc, 0, shade(gnd_r, gnd_g, gnd_b, 290), 0);
        slab_flat(xc, F12(13), shade(gnd_r, gnd_g, gnd_b, 230), 0);
        notex();
        slab_front(xc, -F12(5), F12(4), 8 * 512, 8 * 512, shade(tint_r, tint_g, tint_b, 70));
        slab_front(xc, F12(18), F12(4), 8 * 512, 8 * 512, shade(tint_r, tint_g, tint_b, 70));
        settex(TEX_BLOCK);
        slab_front(xc, -F12(0.5), F12(0.5), 8 * 512, 512, shade(tint_r, tint_g, tint_b, 256));
        slab_front(xc, F12(13.5), F12(0.5), 8 * 512, 512, shade(tint_r, tint_g, tint_b, 256));
    }
}

// ---------------------------------------------------------------- levels (compiled from Levels/*.c)
extern const LevelData *const g_levels[];
extern const signed char g_level_tag[];
extern const int g_level_count;
#define MAXLV 64
static int lv_order[MAXLV], lv_diff[MAXLV], nlev;

static void levels_init(void) {
    int d[MAXLV];
    nlev = g_level_count < MAXLV ? g_level_count : MAXLV;
    for (int i = 0; i < nlev; i++) {
        d[i] = g_level_tag[i] >= 0 ? g_level_tag[i] : level_difficulty(g_levels[i]);
        lv_order[i] = i;
    }
    for (int i = 1; i < nlev; i++) {                       // stable insertion sort: easiest first
        int k = lv_order[i], j = i - 1;
        while (j >= 0 && d[lv_order[j]] > d[k]) { lv_order[j + 1] = lv_order[j]; j--; }
        lv_order[j + 1] = k;
    }
    for (int i = 0; i < nlev; i++) lv_diff[i] = d[lv_order[i]];
}

// ---------------------------------------------------------------- game state
enum { ST_TITLE, ST_SELECT, ST_PLAY, ST_PAUSE, ST_WIN };
static int state = ST_TITLE;
static int sel = 0, scroll = 0, practice = 0;
static int cur;                       // index in the sorted level list
static const LevelData *LD;
static Player P; static Level LV;
static int attempts, frame_ctr, death_t, rot, best[MAXLV], win_t;
static Player chk[16]; static int nchk;
static int keys, keys_prev, keys_new;
typedef struct { int x, y, vx, vy; } Part; static Part parts[14];
static const char *diff_name[6] = { "Easy", "Normal", "Hard", "Harder", "Insane", "Demon" };

static void read_keys(void) {
    keys_prev = keys;
    keys = (~REG_KEYINPUT) & 0x3FF;
    u32 e = MBOX[MB_XY]; if (!(e & 1)) keys |= KEY_X; if (!(e & 2)) keys |= KEY_Y;
    keys_new = keys & ~keys_prev;
}
static int name_num(const char *p, const char *key, int klen) {   // "...<key>2.png" -> 1, "<key>3" -> 2, plain "<key>" -> 0
    if (!p) return 0;
    for (; *p; p++) { int i = 0; while (i < klen && p[i] == key[i]) i++; if (i == klen) return (p[klen] == '2') ? 1 : (p[klen] == '3') ? 2 : 0; }
    return 0;
}
static int sky_of(const LevelData *ld) { return name_num(ld->bgTexture, "SkyBox", 6); }          // SkyBox / SkyBox2 / SkyBox3
static int ground_of(const LevelData *ld) { return name_num(ld->groundTexture, "Ground", 6); }    // Ground / Ground2 / Ground3
static void set_theme(const LevelData *ld) {                 // ground colour of the level (tintable Ground)
    int c = ld->groundColor16;
    tint_r = c & 31; tint_g = (c >> 5) & 31; tint_b = (c >> 10) & 31;
    if (tint_r + tint_g + tint_b < 24) { tint_r += 8; tint_g += 8; tint_b += 8; }
    gnd_r = tint_r; gnd_g = tint_g; gnd_b = tint_b;
    cur_ground = ground_of(ld);
}
static void set_theme_menu(void) { cur_ground = 0; tint_r = gnd_r = 10; tint_g = gnd_g = 20; tint_b = gnd_b = 31; }   // menu: everything blue
#define MENU_R 9
#define MENU_G 20
#define MENU_B 31
static void top_sky(const LevelData *ld) {                    // tintable SkyBox on the top screen's background layer (scrolls with the level)
    int c = ld->bgColor16;
    tex_tint(fb_top, img_sky[sky_of(ld)], 256 * 192, c & 31, (c >> 5) & 31, (c >> 10) & 31);
    blit(VRAM_MAIN_BG, fb_top);
}
static void top_title(void) {                                 // menu: SkyBox tinted blue + the logo
    tex_tint(fb_top, img_sky[0], 256 * 192, MENU_R, MENU_G, MENU_B);
    for (int i = 0; i < 256 * 192; i++) {
        int a = img_logo_a[i]; if (!a) continue;
        u16 l = img_logo[i], o = fb_top[i]; int w = (a * 255) / 7;
        int r = (o & 31) + (((l & 31) - (o & 31)) * w >> 8), g = ((o >> 5) & 31) + ((((l >> 5) & 31) - ((o >> 5) & 31)) * w >> 8), b = ((o >> 10) & 31) + ((((l >> 10) & 31) - ((o >> 10) & 31)) * w >> 8);
        fb_top[i] = r | (g << 5) | (b << 10) | 0x8000;
    }
    blit(VRAM_MAIN_BG, fb_top); REG_BG3X = 0;
}
static void bot_clear(void) { memcpy(fb_bot, bot_bg, sizeof fb_bot); }
static void bot_present(void) { blit(VRAM_SUB_BG, fb_bot); }
static void begin_3d_frame(void) { GFX_POLY_FORMAT = POLY_SOLID; cur_tex = -1; }

// ---------------------------------------------------------------- screens
static void draw_title(void) {
    bot_clear();
    text_c(fb_bot, 128, 56, "Level pack for Nintendo DS", COL_WHITE);
    if ((frame_no >> 5) & 1) text_c(fb_bot, 128, 92, "Press START", COL_YELLOW);
    text_c(fb_bot, 128, 150, "Original game by delugedrop", COL_WHITE);
    bot_present();
}
static void draw_select(void) {
    bot_clear();
    text_c(fb_bot, 128, 3, "SELECT LEVEL", COL_YELLOW);
    for (int i = 0; i < 4; i++) {
        int l = scroll + i; if (l >= nlev) break;
        const LevelData *ld = g_levels[lv_order[l]];
        int y0 = 22 + i * 36;
        fill_rect(fb_bot, 8, y0, 240, 34, l == sel ? C_SEL : C_PANEL);
        if (l == sel) fill_rect(fb_bot, 8, y0, 240, 2, C_SELHI);
        blit_icon(fb_bot, lv_diff[l], 12, y0 + 1);
        char b[40]; itoa(l + 1, b); scat(b, ". "); scat(b, ld->name);
        text(fb_bot, 54, y0 + 1, b, l == sel ? COL_YELLOW : COL_WHITE);
        text(fb_bot, 54, y0 + 17, diff_name[lv_diff[l]], COL_WHITE);
        char c[16]; itoa(best[l], c); scat(c, "%");
        text(fb_bot, 244 - text_width(c), y0 + 17, c, best[l] >= 100 ? COL_GREEN : COL_WHITE);
    }
    if (scroll > 0) text(fb_bot, 240, 4, "^", COL_WHITE);
    if (scroll + 4 < nlev) text(fb_bot, 240, 168, "v", COL_WHITE);
    char b[40] = "Y: Practice "; scat(b, practice ? "ON" : "OFF");
    text(fb_bot, 10, 170, "A: Play", COL_WHITE);
    text(fb_bot, 70, 170, b, practice ? COL_GREEN : COL_WHITE);
    bot_present();
}
static int progress_pct(void) {
    long long span = (long long)LV.endx * BLK - START_X;
    int pct = span > 0 ? (int)(((long long)(P.x - START_X) * 100) / span) : 0;
    return pct < 0 ? 0 : pct > 100 ? 100 : pct;
}
static void draw_hud(void) {
    bot_clear();
    blit_icon(fb_bot, lv_diff[cur], 10, 8);
    text(fb_bot, 52, 6, LD->name, COL_YELLOW);
    text(fb_bot, 52, 22, diff_name[lv_diff[cur]], COL_WHITE);
    int pct = progress_pct();
    fill_rect(fb_bot, 18, 58, 220, 14, C_BAR);
    fill_rect(fb_bot, 20, 60, 216 * pct / 100, 10, C_FILL);
    char b[32]; itoa(pct, b); scat(b, "%"); text_c(fb_bot, 128, 74, b, COL_WHITE);
    char a[32] = "Attempt "; char t[12]; scat(a, itoa(attempts, t));
    text(fb_bot, 18, 100, a, COL_WHITE);
    char bb[32] = "Best "; scat(bb, itoa(best[cur], t)); scat(bb, "%");
    text(fb_bot, 150, 100, bb, COL_WHITE);
    if (practice) {
        blit_icon(fb_bot, ICON_CHECK, 18, 124);
        char c[32] = "Practice: "; scat(c, itoa(nchk, t)); scat(c, " checkpoints");
        text(fb_bot, 38, 122, c, COL_GREEN);
        text(fb_bot, 18, 142, "X: place   Y: remove", COL_WHITE);
    } else text(fb_bot, 18, 124, "A / B / UP / L / R: jump", COL_WHITE);
    text(fb_bot, 18, 168, "START: pause", COL_WHITE);
    bot_present();
}
static void draw_overlay(const char *l1, const char *l2, int col) {
    fill_rect(fb_bot, 20, 40, 216, 100, C_PANEL); fill_rect(fb_bot, 20, 40, 216, 2, C_SELHI);
    text_c(fb_bot, 128, 56, l1, col); text_c(fb_bot, 128, 96, l2, COL_WHITE); bot_present();
}

// ---------------------------------------------------------------- gameplay
static void spawn_particles(void) {
    for (int i = 0; i < 14; i++) {
        parts[i].x = P.x >> 2; parts[i].y = P.y >> 2;
        int a = i * 25 + frame_no * 7; int s = sin_tab[a % 360], c = sin_tab[(a + 90) % 360];
        int sp = 60 + (i * 37 % 90);
        parts[i].vx = c * sp >> 12; parts[i].vy = (s * sp >> 12) + 50;
    }
}
static void start_attempt(int from_checkpoint) {
    if (from_checkpoint && nchk > 0) { P = chk[nchk - 1]; }
    else { phys_init(&P); nchk = 0;
#ifdef DEBUG_X
        P.x += DEBUG_X * BLK;
#endif
    }
    frame_ctr = 0; death_t = 0; rot = 0;
    attempts++;
    if (!practice) music_play(LD->audioId, 0);             // practice mode keeps its own looping track
}
static void enter_level(int k) {
    cur = k; LD = g_levels[lv_order[k]]; level_build(LD, &LV);
    attempts = 0; nchk = 0; win_t = 0;
    set_theme(LD);
    bot_clear(); text_c(fb_bot, 128, 80, "Loading...", COL_YELLOW); bot_present();
    top_sky(LD); REG_BG3X = 0;
    music_stop(); sfx_play(SFX_LEVEL_PLAY);
    if (practice) music_play(AUDIO_PRACTICE, 1);
    state = ST_PLAY;
    start_attempt(0);
    draw_hud();
}
static void back_to_menu(void) {
    state = ST_SELECT; top_title(); music_play(AUDIO_MENU_LOOP, 1); draw_select();
}
static void render_level(void) {
    int cx = cam_x >> 12;
    for (int x = cx - 10; x <= cx + 17; x++) {
        if (x < 0 || x >= LV.w) continue;
        for (int y = 0; y < LVL_H; y++) {
            int t = LV.d[x * LVL_H + y]; if (!t) continue;
            int rc = LV.r[x * LVL_H + y];
            switch (t) {
            case T_BLOCK: case T_BLOCKFILL: {
                int up = is_solid(lv_tile(&LV, x, y + 1)), dn = is_solid(lv_tile(&LV, x, y - 1));
                int lf = is_solid(lv_tile(&LV, x - 1, y)), rt = is_solid(lv_tile(&LV, x + 1, y));
                draw_block(x, y, !up && (y + 1) * 4096 < cam_y, !dn && y * 4096 > cam_y, !lf && x * 4096 > cam_x, !rt && (x + 1) * 4096 < cam_x, t == T_BLOCKFILL);
                break; }
            case T_SPIKE: draw_spike(x, y, rc); break;
            case T_GRAV_N: case T_GRAV_F: draw_portal(x, y, t == T_GRAV_F); break;
            case T_PORTAL_CUBE: draw_modeportal(x, y, shade(4, 31, 10, 200)); break;
            case T_PORTAL_SHIP: draw_modeportal(x, y, shade(31, 8, 22, 200)); break;
            case T_ORB_Y: case T_ORB_B: case T_ORB_G: case T_ORB_P: {
                int tex = t == T_ORB_Y ? TEX_ORBY : t == T_ORB_P ? TEX_ORBP : t == T_ORB_B ? TEX_ORBB : TEX_ORBG;
                int pulse = 1700 + (sin_tab[(frame_no * 9) % 360] >> 5);
                draw_billboard(tex, x * 4096 + H, y * 4096 + H, 1500, 0x7FFF);
                draw_billboard(TEX_RING, x * 4096 + H, y * 4096 + H, pulse, 0x7FFF);
                break; }
            case T_PAD_Y: draw_pad(x, y, rc, shade(31, 28, 2, 256)); break;
            case T_PAD_B: draw_pad(x, y, rc, shade(4, 24, 31, 256)); break;
            case T_PAD_G: draw_pad(x, y, rc, shade(6, 31, 8, 256)); break;
            case T_PAD_P: draw_pad(x, y, rc, shade(31, 10, 20, 256)); break;
            default: break;
            }
        }
    }
    if (LV.endx >= cx - 10 && LV.endx <= cx + 17) draw_endline(LV.endx);
    for (int i = 0; i < nchk && practice; i++) draw_billboard(TEX_CHECK, chk[i].x >> 2, (chk[i].y >> 2) + 3000, 1200, 0x7FFF);
}
static void draw_ship(int cxp, int cyp, int tilt, int flip) {
    MTX_PUSH = 0; trans(cxp, cyp, 0); rotz(tilt);
    if (flip) { MTX_SCALE = 4096; MTX_SCALE = -4096; MTX_SCALE = 4096; }
    notex();
    int hx = 2300, hy = 850, hz = 1700, o = -500;
    quad(shade(31, 9, 22, 256), 512, 512, -hx,-hy+o,hz, hx,-hy+o,hz, hx,hy+o,hz, -hx,hy+o,hz);
    quad(shade(31, 20, 28, 256), 512, 512, -hx,hy+o,hz, hx,hy+o,hz, hx,hy+o,-hz, -hx,hy+o,-hz);
    quad(shade(31, 6, 14, 256), 512, 512, -hx,-hy+o,-hz, hx,-hy+o,-hz, hx,-hy+o,hz, -hx,-hy+o,hz);
    quad(shade(31, 6, 14, 256), 512, 512, hx,-hy+o,hz, hx,-hy+o,-hz, hx,hy+o,-hz, hx,hy+o,hz);
    settex(TEX_PLAYER);
    MTX_PUSH = 0; trans(F12(0.1), F12(0.42), 0); MTX_SCALE = 2300; MTX_SCALE = 2300; MTX_SCALE = 2300;
    quad(0x7FFF, 512, 512, -H,-H,H, H,-H,H, H,H,H, -H,H,H);
    MTX_POP = 1;
    MTX_POP = 1;
}
static void play_frame(void) {
#ifdef DEBUG_FREEZE
    return;                                   // debug: stand still at DEBUG_X to inspect the scene
#endif
    int held = keys & (KEY_A | KEY_B | KEY_UP | KEY_L | KEY_R);
    if (keys_new & KEY_START) { state = ST_PAUSE; music_pause(); draw_overlay("PAUSED", "A: resume   B: menu", COL_YELLOW); return; }
    if (death_t == 0) {
        if (practice) {
            if ((keys_new & KEY_X) && nchk < 16) { chk[nchk++] = P; sfx_play(SFX_BUTTON_CLICK); }
            if ((keys_new & KEY_Y) && nchk > 0) nchk--;
        }
        int crashed = phys_step(&P, &LV, held);
#ifdef DEBUG_GOD
        if (crashed) { P.dead = 0; P.y = HB; P.vy = 0; P.ground = 1; crashed = 0; }
#endif
        if (crashed) { death_t = 1; spawn_particles(); sfx_play(SFX_DEATH); if (!practice) music_stop(); }
        else {
            frame_ctr++;
            if (P.ship) rot = (P.vy * 35) / SHIP_MAX;
            else if (P.ground) { int target = rot >= 0 ? ((rot + 45) / 90) * 90 : -(((-rot) + 45) / 90) * 90; int dd = target - rot; if (dd > -3 && dd < 3) rot = target; else rot += dd / 2; }
            else rot += P.flip ? 4 : -4;
            if (P.x >= LV.endx * BLK) { state = ST_WIN; win_t = 0; music_stop(); sfx_play(SFX_END); best[cur] = 100; }
            int pct = progress_pct();
            if (pct > best[cur] && !practice) best[cur] = pct;
        }
    } else {
        death_t++;
        for (int i = 0; i < 14; i++) { parts[i].x += parts[i].vx; parts[i].y += parts[i].vy; parts[i].vy -= 6; }
        if (death_t > 40) start_attempt(practice);
    }
    if ((frame_no & 3) == 0) draw_hud();
}
static void render_play(void) {
    int tx = (P.x >> 2) + F12(3.2);
    int ty = P.y >> 2; if (ty < F12(3.4)) ty = F12(3.4); if (ty > F12(9.6)) ty = F12(9.6);
    cam_x = tx; cam_y += (ty - cam_y) >> 3;
    cam_apply();
    begin_3d_frame();
    draw_floor_and_ceiling();
    render_level();
    GFX_POLY_FORMAT = POLY_SOLID; cur_tex = -1;
    if (death_t == 0) { if (P.ship) draw_ship(P.x >> 2, P.y >> 2, rot, P.flip); else draw_cube(P.x >> 2, P.y >> 2, rot, 4096); }
    else for (int i = 0; i < 14; i++) if (death_t < 40) draw_cube(parts[i].x, parts[i].y, death_t * 12 + i * 30, 900);
    REG_BG3X = ((P.x >> 11) & 0xFF) << 8;                 // parallax SkyBox
}
static void render_title3d(int spin) {
    MTX_CONTROL = 1; MTX_IDENTITY = 0;
    trans(0, F12(1.0), -F12(10));
    begin_3d_frame(); cur_tex = -1;
    set_theme_menu();
    settex(TEX_GROUND);                                            // menu ground = Ground.ntft tinted blue
    for (int k = 0; k < 2; k++) for (int i = -1; i <= 1; i++) {   // two 24-deep sheets: from the camera to the horizon
        MTX_PUSH = 0; trans(0, 0, F12(8) - k * F12(24)); slab_flat(i * 8 * 4096, -F12(2.5), shade(gnd_r, gnd_g, gnd_b, 290), 0); MTX_POP = 1;
    }
    cur_tex = -1;
    MTX_PUSH = 0; trans(F12(-3.3), -F12(1.3), 0); rotx(spin / 2); roty(spin); settex(TEX_PLAYER);
    quad(0x7FFF, 512, 512, -H,-H,H, H,-H,H, H,H,H, -H,H,H);
    quad(shade(31,31,31,210), 512, 512, -H,H,H, H,H,H, H,H,-H, -H,H,-H);
    quad(shade(31,31,31,150), 512, 512, -H,-H,-H, H,-H,-H, H,-H,H, -H,-H,H);
    quad(shade(31,31,31,180), 512, 512, -H,-H,-H, -H,-H,H, -H,H,H, -H,H,-H);
    quad(shade(31,31,31,180), 512, 512, H,-H,H, H,-H,-H, H,H,-H, H,H,H);
    quad(shade(31,31,31,120), 512, 512, H,-H,-H, -H,-H,-H, -H,H,-H, H,H,-H);
    MTX_POP = 1;
    set_theme_menu();
    for (int i = 0; i < 2; i++) { MTX_PUSH = 0; trans(F12(2.4) + i * F12(1.0), -F12(2.0), 0); roty(spin * 2);
        settex(TEX_SPIKE); GFX_COLOR = 0x7FFF; GFX_BEGIN = 0; tc(0,512); vtx(-H,-H,0); tc(512,512); vtx(H,-H,0); tc(256,0); vtx(0,H,0);
        notex(); GFX_POLY_FORMAT = POLY_WIRE; GFX_BEGIN = 0; vtx(-H,-H,8); vtx(H,-H,8); vtx(0,H,8); GFX_POLY_FORMAT = POLY_SOLID; MTX_POP = 1; }
}

// ---------------------------------------------------------------- main
static void video_init(void) {
    REG_IME = 0;
    REG_POWCNT1 = 0x820F;
    REG_VRAMCNT_A = 0x81;                                   // main BG: 16-bit sky bitmap
    REG_VRAMCNT_B = 0x80; REG_VRAMCNT_D = 0x80; REG_VRAMCNT_E = 0x80;     // LCD view while the native textures are copied in
    REG_VRAMCNT_C = 0x84;                                   // sub BG: 16-bit menu bitmap
    tex_init();
    REG_VRAMCNT_B = 0x83;                                   // texture slot 0: texel data
    REG_VRAMCNT_D = 0x8B;                                   // texture slot 1: 4x4-compressed index data
    REG_VRAMCNT_E = 0x83;                                   // texture palettes
    REG_DISPCNT = 0x10005 | (1 << 8) | (1 << 3) | (1 << 11);
    REG_BG0CNT = 0; REG_BG3CNT = 0x6087;                    // 256x256 16-bit bitmap, wrap, priority 3 (behind the 3D layer)
    REG_BG3PA = 256; REG_BG3PB = 0; REG_BG3PC = 0; REG_BG3PD = 256; REG_BG3X = 0; REG_BG3Y = 0;
    REG_DISPCNT_SUB = 0x10005 | (1 << 11);
    REG_BG3CNT_SUB = 0x4084;
    REG_BG3PA_SUB = 256; REG_BG3PB_SUB = 0; REG_BG3PC_SUB = 0; REG_BG3PD_SUB = 256; REG_BG3X_SUB = 0; REG_BG3Y_SUB = 0;
    tex_tint(bot_bg, img_sky[0], 256 * 192, MENU_R, MENU_G, MENU_B);
    gfx_init();
}

// ---------------------------------------------------------------- main
int main(void) {
    audio_init();                                           // mounts the NitroFS (textures + sounds are read from it)
    video_init();
    levels_init();
    top_title(); draw_title();
    music_play(AUDIO_MENU_LOOP, 1);
#ifdef DEBUG_LEVEL
    practice = DEBUG_PRACTICE; sel = DEBUG_LEVEL; pitch = 7; cam_y = F12(5); enter_level(sel);
#endif
    int spin = 0;
    for (;;) {
        wait_vblank();
        frame_no++; read_keys();
        music_update();
        GFX_CLEAR_COLOR = 0x3F000000;
        switch (state) {
        case ST_TITLE:
            spin += 2; render_title3d(spin);
            if ((frame_no & 7) == 0) draw_title();
            if (keys_new & (KEY_START | KEY_A)) { state = ST_SELECT; sfx_play(SFX_BUTTON_CLICK); draw_select(); }
            break;
        case ST_SELECT: {
            int ch = 0;
            if (keys_new & KEY_DOWN) { if (sel < nlev - 1) sel++; ch = 1; }
            if (keys_new & KEY_UP)   { if (sel > 0) sel--; ch = 1; }
            if (keys_new & KEY_Y)    { practice ^= 1; ch = 1; }
            if (sel < scroll) scroll = sel; if (sel > scroll + 3) scroll = sel - 3;
            if (ch) { sfx_play(SFX_BUTTON_CLICK); draw_select(); }
            spin += 2; render_title3d(spin);
            if (keys_new & (KEY_A | KEY_START)) { pitch = 7; cam_y = F12(5); enter_level(sel); }
            if (keys_new & KEY_B) { state = ST_TITLE; draw_title(); }
            break; }
        case ST_PLAY:
            play_frame(); if (state == ST_PLAY || state == ST_WIN) render_play();
            break;
        case ST_PAUSE:
            render_play();
            if (keys_new & KEY_A) { state = ST_PLAY; music_resume(); draw_hud(); }
            if (keys_new & KEY_B) { music_stop(); back_to_menu(); }
            break;
        case ST_WIN:
            win_t++; render_play();
            if (win_t == 2) { char a[40] = "Attempts: "; char t[12]; scat(a, itoa(attempts, t)); draw_overlay("LEVEL COMPLETE!", a, COL_GREEN); }
            if (win_t > 60 && (keys_new & (KEY_A | KEY_START))) back_to_menu();
            break;
        }
        GFX_FLUSH = 0;
    }
}
