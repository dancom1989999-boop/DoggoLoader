#include "board.h"
#include "game.h"
#include "models.h"
#include "vec.h"
#include <stdio.h>
#include <string.h>

#ifndef SRC
#define SRC "."
#endif
__asm__(".section .rodata\n.balign 4\n.global board_bin\n.hidden board_bin\nboard_bin:\n.incbin \"" SRC "/board.bin\"\n.balign 4\n.previous\n"); extern const unsigned char board_bin[];

typedef struct { uint16_t code, x, y, w, h, none; float ox, oy, go; } Glyph;      // where it is on the picture, where it starts from the pen, and how far the pen goes
typedef struct { char name[24]; uint16_t x, y, w, h; } Pic;
#define PAIRS 95                                             // letters 32 to 126: how much closer two of them stand
static struct { float em, up, down; int n; const Glyph *g; const signed char *pairs; short at[256]; } fonts[B_FONTS];
static const Pic *pics;
static float wide, high;
static const unsigned char *data;
static int sizes, bytes, read_;
static uint32_t h_picture, h_paint[2];

static void read_all(void)
{
    int head[5];
    float f[3];
    const unsigned char *p = board_bin;
    memcpy(head, p, sizeof head);
    p += sizeof head;
    wide = head[1]; high = head[2];
    for (int i = 0; i < B_FONTS; i++) {
        memcpy(f, p, 12); memcpy(&fonts[i].n, p + 12, 4);
        fonts[i].em = f[0]; fonts[i].up = f[1]; fonts[i].down = f[2];
        fonts[i].g = (const Glyph *)(p + 16);
        p += 16 + fonts[i].n * sizeof(Glyph);
        fonts[i].pairs = (const signed char *)p;
        p += PAIRS * PAIRS + 3;
        memset(fonts[i].at, -1, sizeof fonts[i].at);
        for (int k = 0; k < fonts[i].n; k++) if (fonts[i].g[k].code < 256) fonts[i].at[fonts[i].g[k].code] = (short)k;
    }
    pics = (const Pic *)p;
    p += head[4] * sizeof(Pic);
    memcpy(&sizes, p, 4); memcpy(&bytes, p + 4, 4);
    data = p + 8;
    read_ = head[0] == 0x44524231 && head[3] == B_FONTS && head[4] == BOARD_PICS;
    if (!read_) say("the menu's picture does not fit this version");
}

/// The picture and what it is painted with. They stay for as long as the game runs. over: drawn after everything else, so no wall hides it.
static void *paint(int over)
{
    void *m = il2_held(h_paint[over]), *t = il2_held(h_picture);
    if (il2_alive(m) && il2_alive(t)) return m;
    if (!read_) read_all();
    if (!read_) return 0;
    if (!il2_alive(t)) {
        il2_drop(h_picture);
        t = texture_levels(data, bytes, (int)wide, (int)high, 48, sizes);      // ASTC 4x4
        h_picture = t ? il2_hold(t) : 0;
        if (!t) return 0;
        texture_slant(t, 4);
    }
    il2_drop(h_paint[over]);
    h_paint[over] = 0;
    int ui = over && (m = shader_material("UI/Default")) != 0;
    if (!ui && !(m = shader_material("Sprites/Default"))) return 0;
    h_paint[over] = il2_hold(m);
    material_picture_only(m, il2_held(h_picture));
    if (over) {
        material_queue(m, 4000);
        void *set = ui ? il2_method(il2_class("UnityEngine", "Material"), "SetFloat", 2, "String,Single") : 0;
        float always = 8;
        void *a[] = { il2_str("unity_GUIZTestMode"), &always };
        if (set) il2_call(set, il2_held(h_paint[over]), a);
    }
    return il2_held(h_paint[over]);
}
int board_ready(void) { return paint(0) != 0; }
int board_named(const char *kind, const char *id)
{
    char s[24];
    if (!read_) read_all();
    snprintf(s, sizeof s, "%s%s", kind, id);
    for (int i = 0; i < BOARD_PICS && read_; i++) if (!strncmp(pics[i].name, s, 24)) return i;
    return -1;
}

// ---- the sheet ----

typedef struct { float x, y; } Spot;
#define MOST 7000                                            // boxes with a picture on them
static V3 *places;
static Spot *spots;
static uint32_t *tints;
static int count, had_room = 1;
static float clip_top = -1e9f, clip_low = 1e9f;

void board_start(void)
{
    if (!places) { places = malloc(MOST * 4 * sizeof *places); spots = malloc(MOST * 4 * sizeof *spots); tints = malloc(MOST * 4 * sizeof *tints); }
    if (!read_) read_all();
    count = 0;
    clip_top = -1e9f; clip_low = 1e9f;
}
void board_clip(float top, float bottom) { clip_top = top; clip_low = bottom; }
static inline uint32_t tint(uint32_t c) { return __builtin_bswap32(c); }      // 0xRRGGBBAA as the bytes r, g, b, a

/// From x0, y0 to x1, y1, with this part of the picture: u and v in its dots.
static void piece(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, uint32_t c)
{
    if (y1 <= clip_top || y0 >= clip_low || x1 <= x0 || y1 <= y0 || !(c & 255)) return;
    if (y0 < clip_top) { v0 += (v1 - v0) * (clip_top - y0) / (y1 - y0); y0 = clip_top; }
    if (y1 > clip_low) { v1 -= (v1 - v0) * (y1 - clip_low) / (y1 - y0); y1 = clip_low; }
    if (count >= MOST || !places) { if (had_room) { had_room = 0; say("the menu has more on it than fits"); } return; }
    int k = count++ * 4;
    places[k] = (V3){ x0, y0, 0 }; places[k + 1] = (V3){ x1, y0, 0 }; places[k + 2] = (V3){ x1, y1, 0 }; places[k + 3] = (V3){ x0, y1, 0 };
    u0 /= wide; u1 /= wide; v0 = 1 - v0 / high; v1 = 1 - v1 / high;
    spots[k] = (Spot){ u0, v0 }; spots[k + 1] = (Spot){ u1, v0 }; spots[k + 2] = (Spot){ u1, v1 }; spots[k + 3] = (Spot){ u0, v1 };
    tints[k] = tints[k + 1] = tints[k + 2] = tints[k + 3] = tint(c);
}

/// Nine pieces of a round picture: its corners stay round, and what is between them is made longer.
static void nine(int pic, float x, float y, float w, float h, float r, float over, uint32_t c)
{
    const Pic *p = &pics[pic];
    float xs[4] = { x - over, x + r, x + w - r, x + w + over }, ys[4] = { y - over, y + r, y + h - r, y + h + over }, half = p->w / 2.f;
    float us[4] = { p->x, p->x + half, p->x + half, p->x + p->w }, vs[4] = { p->y, p->y + half, p->y + half, p->y + p->h };
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) piece(xs[k], ys[i], xs[k + 1], ys[i + 1], us[k], vs[i], us[k + 1], vs[i + 1], c);
}
void board_box(float x, float y, float w, float h, float round, uint32_t c)
{
    if (round > w / 2) round = w / 2;
    if (round > h / 2) round = h / 2;
    if (round > .5f) { nine(P_DISC, x, y, w, h, round, round * 2 / 48, c); return; }
    const Pic *p = &pics[P_FULL];
    piece(x, y, x + w, y + h, p->x + 5, p->y + 5, p->x + 7, p->y + 7, c);
}
void board_shade(float x, float y, float w, float h, float far, uint32_t c) { float r = fminf(far, fminf(w + far, h + far) / 2); nine(P_SOFT, x - far / 2, y - far / 2, w + far, h + far, r, 0, c); }
void board_glow(float x, float y, float w, float h, uint32_t c) { const Pic *p = &pics[P_SOFT]; piece(x, y, x + w, y + h, p->x, p->y, p->x + p->w, p->y + p->h, c); }

void board_pic(int pic, float x, float y, float w, float h, uint32_t c)
{
    if (pic < 0 || pic >= BOARD_PICS) return;
    const Pic *p = &pics[pic];
    float k = fminf(w / p->w, h / p->h), pw = p->w * k, ph = p->h * k;
    x += (w - pw) / 2; y += (h - ph) / 2;
    piece(x, y, x + pw, y + ph, p->x, p->y, p->x + p->w, p->y + p->h, c);
}
void board_fill(int pic, float x, float y, float w, float h, uint32_t c)
{
    if (pic < 0 || pic >= BOARD_PICS) return;
    const Pic *p = &pics[pic];
    float k = fmaxf(w / p->w, h / p->h), uw = w / k, vh = h / k, u = p->x + (p->w - uw) / 2, v = p->y + (p->h - vh) / 2;
    piece(x, y, x + w, y + h, u, v, u + uw, v + vh, c);
}
void board_turned(int pic, float mx, float my, float w, float degrees, uint32_t c)
{
    if (pic < 0 || pic >= BOARD_PICS) return;
    const Pic *p = &pics[pic];
    float a = degrees * PI / 180, cs = cosf(a), sn = sinf(a), hw = w / 2, hh = w * p->h / p->w / 2, tall = fabsf(hw * sn) + fabsf(hh * cs);
    if (my - tall < clip_top || my + tall > clip_low) return;      // it can't be cut: it is there when all of it is
    int k = count * 4;
    piece(mx - hw, my - hh, mx + hw, my + hh, p->x, p->y, p->x + p->w, p->y + p->h, c);
    if (count * 4 == k) return;
    for (int i = 0; i < 4; i++) { float x = places[k + i].x - mx, y = places[k + i].y - my; places[k + i].x = mx + x * cs + y * sn; places[k + i].y = my - x * sn + y * cs; }
}

// ---- letters ----

static int plain_;
void board_plain(int on) { plain_ = on; }
typedef struct { int base, font, was; float size, times; uint32_t base_c, c; } Pen;
static Pen pen_of(float size, int font, uint32_t c) { return (Pen){ font, font, 0, size, 1, c, c }; }
static const Glyph *glyph(int font, int code)
{
    if (code < 256) { int i = fonts[font].at[code]; return i < 0 ? 0 : &fonts[font].g[i]; }
    for (int i = fonts[font].n; i-- > 0;) if (fonts[font].g[i].code == code) return &fonts[font].g[i];
    return 0;
}
/// The next letter of a UTF-8 text.
static int letter(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p++, more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
    if (more) c &= 0x3F >> more;
    while (more-- && (*p & 0xC0) == 0x80) c = c << 6 | (*p++ & 0x3F);
    *s = (const char *)p;
    return c;
}
/// A tag at this place: the pen changes, and the text goes on behind it.
static int tag(const char **s, Pen *p)
{
    const char *t = *s;
    if (*t != '<' || !(t[1] == '/' || (t[1] >= 'a' && t[1] <= 'z'))) return 0;
    const char *end = memchr(t, '>', strnlen(t, 40));
    if (!end) return 0;
    if (!strncmp(t, "<b>", 3)) { if (p->base != F_HEAD) p->font = F_BOLD; }
    else if (!strncmp(t, "</b>", 4)) p->font = p->base;
    else if (!strncmp(t, "<color=#", 8)) { if (!plain_) { unsigned v = 0; int n = 0; for (const char *q = t + 8; q < end; q++, n++) v = v << 4 | (*q <= '9' ? *q - '0' : (*q & 7) + 9); p->c = n > 6 ? v : v << 8 | (p->base_c & 255); } }
    else if (!strncmp(t, "</color>", 8)) p->c = p->base_c;
    else if (!strncmp(t, "<size=", 6)) p->times = (float)atof(t + 6) / 100;
    else if (!strncmp(t, "</size>", 7)) p->times = 1;
    *s = end + 1;
    return 1;
}
/// One letter at x: drawn if y is a number. Returns how far the pen goes.
static float put_letter(Pen *p, int code, float x, float y, int draw)
{
    float size = p->size * p->times;
    int f = p->font == F_TEXT && size < 31 && glyph(F_TINY, code) ? F_TINY : p->font;
    const Glyph *g = glyph(f, code);
    if (!g && f != F_BOLD) g = glyph(f = F_BOLD, code);
    if (!g) g = glyph(f, '?');
    if (!g) return 0;
    float k = size / fonts[f].em, close = p->was >= 32 && p->was < 127 && code >= 32 && code < 127 ? fonts[f].pairs[(p->was - 32) * PAIRS + code - 32] * size / 256 : 0;
    p->was = code;
    if (draw && g->w) piece(x + close + g->ox * k, y + g->oy * k, x + close + (g->ox + g->w) * k, y + (g->oy + g->h) * k, g->x, g->y, g->x + g->w, g->y + g->h, p->c);
    return g->go * k + close;
}

static float line_of(float x, float y, float size, int font, uint32_t c, const char *s, int draw)
{
    Pen p = pen_of(size, font, c);
    while (*s && *s != '\n') if (!tag(&s, &p)) x += put_letter(&p, letter(&s), x, y, draw);
    return x;
}
float board_text(float x, float y, float size, int font, uint32_t c, const char *s) { return line_of(x, y, size, font, c, s, 1); }
float board_wide(const char *s, float size, int font) { return line_of(0, 0, size, font, 0, s, 0); }
float board_right(float right, float y, float size, int font, uint32_t c, const char *s) { float x = right - board_wide(s, size, font); board_text(x, y, size, font, c, s); return x; }
float board_mid(float middle, float y, float size, int font, uint32_t c, const char *s) { float x = middle - board_wide(s, size, font) / 2; board_text(x, y, size, font, c, s); return x; }
float board_fit(const char *s, float size, int font, float w) { float n = board_wide(s, size, font); return n <= w || n <= 0 ? size : size * w / n; }

float board_words(float x, float y, float w, float size, float line, int font, uint32_t c, const char *s, int draw)
{
    Pen p = pen_of(size, font, c);
    float at = 0, down = y + size * .82f, in = 0;            // in: how far a point's other lines stand to the right
    int first = 1, any = 0;
    while (*s) {
        if (*s == '\n' || *s == ' ') {                       // a break: one is a space, two are a new paragraph
            int n = 0;
            while (*s == '\n' || *s == ' ') n += *s++ == '\n';
            if (n > 1 && any) { down += line * 1.45f; at = in = 0; first = 1; }
            else if (n && any && s[0] == '-' && s[1] == ' ') { down += line * 1.1f; at = in = 0; first = 1; }
        }
        if (!*s) break;
        if (first && s[0] == '-' && s[1] == ' ') { if (draw) board_box(x + size * .12f, down - size * .38f, size * .2f, size * .2f, size * .1f, c); at = in = size * .62f; s += 2; }
        Pen q = p;                                           // how long the next word is, with the tags in it
        const char *t = s;
        float n = 0;
        while (*t && *t != ' ' && *t != '\n') if (!tag(&t, &q)) n += put_letter(&q, letter(&t), 0, 0, 0);
        Pen z = p;
        z.was = 0;
        float space = first || at <= in ? 0 : put_letter(&z, ' ', 0, 0, 0);
        if (n > 0 && at + space + n > w && at > in) { down += line; at = in; space = 0; }
        at += space;
        p.was = 0;
        while (s < t) if (!tag(&s, &p)) at += put_letter(&p, letter(&s), x + at, down, draw);
        if (n > 0) { first = 0; any = 1; }
    }
    return any ? down - y + line - size * .82f : 0;
}

// ---- in the world ----

static void *k_v3, *k_v2, *k_c32, *k_int, *k_mesh, *m_new, *m_places, *m_spots, *m_tints, *m_tris, *m_size, *m_often, *m_order, *m_dark, *m_shade, *m_find, *t_rend;
static int look_up(void)
{
    static int done;
    if (done) return done > 0;
    void *rend = il2_class("UnityEngine", "MeshRenderer"), *base = il2_class("UnityEngine", "Renderer");
    k_mesh = il2_class("UnityEngine", "Mesh");
    k_v3 = il2_class("UnityEngine", "Vector3"); k_v2 = il2_class("UnityEngine", "Vector2"); k_c32 = il2_class("UnityEngine", "Color32"); k_int = il2_class("System", "Int32");
    m_new = il2_method(k_mesh, ".ctor", 0, 0);
    m_places = il2_method(k_mesh, "set_vertices", 1, 0); m_spots = il2_method(k_mesh, "set_uv", 1, 0); m_tints = il2_method(k_mesh, "set_colors32", 1, 0); m_tris = il2_method(k_mesh, "set_triangles", 1, 0);
    m_size = il2_method(k_mesh, "RecalculateBounds", 0, 0); m_often = il2_method(k_mesh, "MarkDynamic", 0, 0);
    m_order = il2_method(base, "set_sortingOrder", 1, 0); m_dark = il2_method(base, "set_shadowCastingMode", 1, 0); m_shade = il2_method(base, "set_receiveShadows", 1, 0);
    m_find = il2_method(il2_class("UnityEngine", "GameObject"), "GetComponent", 1, "Type");
    t_rend = il2_held(il2_hold(il2_type(rend)));
    done = m_new && m_places && m_spots && m_tints && m_tris ? 1 : -1;
    return done > 0;
}

int board_there(Board *b) { return il2_alive(il2_held(b->go)) && il2_alive(il2_held(b->mesh)); }
void board_gone(Board *b)
{
    void *go = il2_held(b->go), *mesh = il2_held(b->mesh);
    if (il2_alive(go)) game_destroy(go);
    if (il2_alive(mesh)) game_destroy(mesh);
    il2_drop(b->go); il2_drop(b->mesh); il2_drop(b->places); il2_drop(b->spots); il2_drop(b->tints);
    memset(b, 0, sizeof *b);
}

void *board_show(Board *b, const char *name, float w, float h, int order, int over)
{
    void *mat = paint(over != 0);
    if (!mat || !look_up() || !places) return 0;
    if (!board_there(b)) {
        board_gone(b);
        void *mesh = il2_new(k_mesh);
        if (!mesh) return 0;
        il2_call(m_new, mesh, 0);
        if (!il2_alive(mesh)) return 0;
        b->mesh = il2_hold(mesh);
        if (m_often) il2_call(m_often, mesh, 0);
        void *go = thing(name, 0, (V3){ 0, 0, 0 }, mesh, mat);
        if (!go) { board_gone(b); return 0; }
        b->go = il2_hold(go);
        void *a[] = { t_rend }, *r = m_find ? il2_call(m_find, go, a) : 0;
        int off = 0;
        unsigned char no = 0;
        void *a1[] = { &order }, *a2[] = { &off }, *a3[] = { &no };
        if (il2_alive(r)) { if (m_order) il2_call(m_order, r, a1); if (m_dark) il2_call(m_dark, r, a2); if (m_shade) il2_call(m_shade, r, a3); }
    }
    void *mesh = il2_held(b->mesh);
    int need = count < 64 ? 64 : count, first = 0;
    if (need > b->room) {                                    // larger lists, and some room so that this does not happen again soon
        need = need < 512 && need > 64 ? 512 : (need + 511) / 512 * 512;
        if (count < 64) need = 64;
        il2_drop(b->places); il2_drop(b->spots); il2_drop(b->tints);
        void *v = il2_array(k_v3, need * 4); b->places = v ? il2_hold(v) : 0;
        void *u = il2_array(k_v2, need * 4); b->spots = u ? il2_hold(u) : 0;
        void *c = il2_array(k_c32, need * 4); b->tints = c ? il2_hold(c) : 0;
        b->room = v && u && c ? need : 0;
        if (!b->room) return 0;
        first = 1;
    }
    void *v = il2_held(b->places), *u = il2_held(b->spots), *c = il2_held(b->tints);
    V3 *to = (V3 *)il2_items(v);
    for (int i = 0; i < count * 4; i++) to[i] = (V3){ (places[i].x - w / 2) / 1000, (h / 2 - places[i].y) / 1000, 0 };
    memset(to + count * 4, 0, (b->room - count) * 4 * sizeof *to);
    memcpy(il2_items(u), spots, count * 4 * sizeof *spots);
    memcpy(il2_items(c), tints, count * 4 * sizeof *tints);
    void *a1[] = { v }, *a2[] = { u }, *a3[] = { c };
    il2_call(m_places, mesh, a1);
    il2_call(m_spots, mesh, a2);
    il2_call(m_tints, mesh, a3);
    if (first) {
        void *t = il2_array(k_int, b->room * 6), *a4[] = { t };
        if (!t) return 0;
        int *n = (int *)il2_items(t);
        for (int i = 0; i < b->room; i++) { int k = i * 4; n[i * 6] = k; n[i * 6 + 1] = k + 1; n[i * 6 + 2] = k + 2; n[i * 6 + 3] = k; n[i * 6 + 4] = k + 2; n[i * 6 + 5] = k + 3; }
        il2_call(m_tris, mesh, a4);
    }
    if (m_size && (first || b->w != w || b->h != h)) il2_call(m_size, mesh, 0);
    b->w = w; b->h = h;
    return il2_held(b->go);
}
