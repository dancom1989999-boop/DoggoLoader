#include "game.h"
#include "inlineHook.h"
#include "models.h"
#include "vec.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

static void *k_go, *k_obj, *k_tex, *k_mat, *m_new, *m_add, *m_destroy, *m_tr, *m_gotr, *m_pos, *m_set_pos, *m_forward, *m_rot, *m_set_rot, *m_set_both, *m_scale, *m_get_scale, *m_lpos, *m_get, *m_find_name, *m_parent, *m_set_parent, *m_cam, *m_keep, *m_all, *m_ray;
static void *m_raw, *m_apply2, *m_apply, *m_settex, *m_setmesh, *m_setmat, *t_filter, *t_rend, *t_pc, *t_cam;
static void *f_pm, *f_hand[2], *f_eye, *f_linear, *f_menu, *f_toggle, *m_toggle, *m_on;
static void *kept_type(const char *ns, const char *n) { void *t = il2_type(il2_class(ns, n)); return t ? il2_held(il2_hold(t)) : 0; }

int game_init(void)
{
    void *tr = il2_class("UnityEngine", "Transform"), *comp = il2_class("UnityEngine", "Component"), *pm = il2_class("", "PlayerManager"), *pc = il2_class("", "OVRPlayerController");
    k_go = il2_class("UnityEngine", "GameObject"); k_obj = il2_class("UnityEngine", "Object"); k_tex = il2_class("UnityEngine", "Texture2D"); k_mat = il2_class("UnityEngine", "Material");
    m_new = il2_method(k_go, ".ctor", 1, "String"); m_add = il2_method(k_go, "AddComponent", 1, "Type"); m_gotr = il2_method(k_go, "get_transform", 0, 0); m_find_name = il2_method(k_go, "Find", 1, "String"); m_on = il2_method(k_go, "get_activeSelf", 0, 0);
    m_destroy = il2_method(k_obj, "Destroy", 1, "Object"); m_keep = il2_method(k_obj, "set_hideFlags", 1, 0); m_all = il2_method(k_obj, "FindObjectsOfType", 1, "Type");
    m_tr = il2_method(comp, "get_transform", 0, 0);
    m_pos = il2_method(tr, "get_position", 0, 0); m_set_pos = il2_method(tr, "set_position", 1, 0); m_forward = il2_method(tr, "get_forward", 0, 0); m_rot = il2_method(tr, "get_rotation", 0, 0); m_set_rot = il2_method(tr, "set_rotation", 1, 0);
    m_set_both = il2_method(tr, "SetPositionAndRotation", 2, 0); m_scale = il2_method(tr, "set_localScale", 1, 0); m_get_scale = il2_method(tr, "get_localScale", 0, 0); m_lpos = il2_method(tr, "set_localPosition", 1, 0);
    m_parent = il2_method(tr, "get_parent", 0, 0); m_set_parent = il2_method(tr, "SetParent", 2, "Transform");
    m_cam = il2_method(il2_class("UnityEngine", "Camera"), "get_main", 0, 0);
    m_get = il2_method(il2_class("", "OVRInput"), "Get", 2, "Button");
    m_ray = il2_method(il2_class("UnityEngine", "Physics"), "Raycast", 6, "Vector3,Vector3,,Single,Int32");
    m_raw = il2_method(k_tex, "LoadRawTextureData", 2, "IntPtr,Int32"); m_apply2 = il2_method(k_tex, "Apply", 2, 0); m_apply = m_apply2 ? 0 : il2_method(k_tex, "Apply", 0, 0);
    m_settex = il2_method(k_mat, "SetTexture", 2, "String,Texture");
    m_setmesh = il2_method(il2_class("UnityEngine", "MeshFilter"), "set_sharedMesh", 1, 0); m_setmat = il2_method(il2_class("UnityEngine", "Renderer"), "set_sharedMaterial", 1, 0);
    t_filter = kept_type("UnityEngine", "MeshFilter"); t_rend = kept_type("UnityEngine", "MeshRenderer"); t_pc = kept_type("", "OVRPlayerController"); t_cam = kept_type("UnityEngine", "Camera");
    f_pm = il2_field(pm, "instance"); f_hand[0] = il2_field(pm, "leftHandAnchor"); f_hand[1] = il2_field(pm, "rightHandAnchor"); f_eye = il2_field(pm, "centerEyeAnchor");
    f_linear = il2_field(pc, "EnableLinearMovement"); f_menu = il2_field(pc, "nonInteractMenu"); f_toggle = il2_field(pc, "menuToggle"); m_toggle = il2_method(pc, "MenuToggle", 0, 0);
    return m_new && m_add && m_gotr && m_pos && m_forward && m_rot && (m_set_both || (m_set_pos && m_set_rot)) && m_scale && m_parent && m_set_parent && m_get && m_raw && (m_apply2 || m_apply) && m_settex && m_setmesh && m_setmat && f_pm;
}

// ---- objects ----

void *game_make(const char *name) { void *go = il2_new(k_go), *a[] = { il2_str(name) }; if (go) il2_call(m_new, go, a); return il2_alive(go) ? go : 0; }
void *game_add(void *go, void *type) { void *a[] = { type }; return type ? il2_call(m_add, go, a) : 0; }
void game_destroy(void *o) { void *a[] = { o }; if (il2_alive(o)) il2_call(m_destroy, 0, a); }
void *game_transform(void *c) { return il2_alive(c) ? il2_call(m_tr, c, 0) : 0; }
void *go_transform(void *go) { return !il2_alive(go) ? 0 : il2_is(go, "GameObject") ? il2_call(m_gotr, go, 0) : il2_call(m_tr, go, 0); }
static V3 v3(void *m, void *tr) { void *r = il2_alive(tr) ? il2_call(m, tr, 0) : 0; return r ? UNBOX(r, V3) : (V3){ 0, 0, 0 }; }
V3 game_pos(void *tr) { return v3(m_pos, tr); }
V3 game_forward(void *tr) { return v3(m_forward, tr); }
V3 game_size(void *tr) { return v3(m_get_scale, tr); }
Q4 game_turn(void *tr) { void *r = il2_alive(tr) ? il2_call(m_rot, tr, 0) : 0; return r ? UNBOX(r, Q4) : (Q4){ 0, 0, 0, 1 }; }
void game_place(void *tr, V3 at, Q4 turn) { void *a[] = { &at, &turn }; if (!il2_alive(tr)) return; if (m_set_both) { il2_call(m_set_both, tr, a); return; } il2_call(m_set_pos, tr, a); il2_call(m_set_rot, tr, a + 1); }
void game_scale(void *tr, V3 s) { void *a[] = { &s }; if (il2_alive(tr)) il2_call(m_scale, tr, a); }
void *game_find(const char *name) { void *a[] = { il2_str(name) }, *o = m_find_name ? il2_call(m_find_name, 0, a) : 0; return il2_alive(o) ? o : 0; }
void *thing(const char *name, void *parent, V3 at, void *mesh, void *material)
{
    void *go = game_make(name), *tr = go_transform(go);
    (void)parent;
    if (!tr) return 0;
    void *p[] = { &at };
    if (m_lpos) il2_call(m_lpos, tr, p);
    void *f = game_add(go, t_filter), *r = game_add(go, t_rend), *a[] = { mesh }, *b[] = { material };
    if (il2_alive(f)) il2_call(m_setmesh, f, a);
    if (il2_alive(r)) il2_call(m_setmat, r, b);
    return go;
}
void game_with(void *tr, void *like)
{
    void *space = il2_alive(like) ? il2_call(m_parent, like, 0) : 0;
    unsigned char yes = 1;
    void *a[] = { space, &yes };
    if (il2_alive(space) && il2_alive(tr)) il2_call(m_set_parent, tr, a);
}

// ---- pictures ----

static void keep(void *o) { int f = 61; void *a[] = { &f }; if (m_keep && o) il2_call(m_keep, o, a); }      // HideAndDontSave
void *texture_levels(const unsigned char *data, int bytes, int w, int h, int format, int levels)
{
    static void *make;
    if (!make) make = il2_method(k_tex, ".ctor", 6, "Int32,Int32,TextureFormat,Int32,Boolean,IntPtr");
    void *t = make ? il2_new(k_tex) : 0, *none = 0;
    unsigned char no = 0, yes = 1;
    void *a[] = { &w, &h, &format, &levels, &no, &none }, *b[] = { &data, &bytes }, *c[] = { &no, &yes };
    if (!t) return 0;
    il2_call(make, t, a);
    if (!il2_alive(t)) return 0;
    il2_call(m_raw, t, b);
    if (m_apply2) il2_call(m_apply2, t, c); else il2_call(m_apply, t, 0);
    keep(t);
    return t;
}
void *shader_material(const char *shader)
{
    static void *find, *with;
    if (!find) { find = il2_method(il2_class("UnityEngine", "Shader"), "Find", 1, "String"); with = il2_method(k_mat, ".ctor", 1, "Shader"); }
    void *a[] = { il2_str(shader) }, *s = find && with ? il2_call(find, 0, a) : 0, *m = il2_alive(s) ? il2_new(k_mat) : 0, *b[] = { s };
    if (!m) return 0;
    il2_call(with, m, b);
    keep(m);
    return il2_alive(m) ? m : 0;
}
void texture_slant(void *t, int n) { static void *m; if (!m) m = il2_method(il2_class("UnityEngine", "Texture"), "set_anisoLevel", 1, 0); void *a[] = { &n }; if (m && il2_alive(t)) il2_call(m, t, a); }
void material_queue(void *mat, int q) { static void *m; if (!m) m = il2_method(k_mat, "set_renderQueue", 1, 0); void *a[] = { &q }; if (m && il2_alive(mat)) il2_call(m, mat, a); }
void material_picture_only(void *mat, void *tex) { void *a[] = { il2_str("_MainTex"), tex }; if (il2_alive(mat) && il2_alive(tex)) il2_call(m_settex, mat, a); }

// ---- you ----

static void *player(void) { void *p = il2_sref(f_pm); return il2_alive(p) ? p : 0; }
void *game_eyes(void)
{
    void *cam = il2_call(m_cam, 0, 0);
    if (il2_alive(cam)) return game_transform(cam);
    void *p = player(), *e = p ? il2_ref(p, f_eye) : 0;
    if (il2_alive(e)) return go_transform(e);
    void *a[] = { t_cam }, *all = t_cam && m_all ? il2_call(m_all, 0, a) : 0;
    for (int i = 0; i < il2_count(all); i++) if (il2_alive(il2_items(all)[i])) return game_transform(il2_items(all)[i]);
    return 0;
}
int game_hand(int right, V3 *at, Q4 *turn)
{
    void *p = player(), *o = p ? il2_ref(p, f_hand[right]) : 0, *tr = go_transform(o);
    if (!tr) return 0;
    *at = game_pos(tr);
    *turn = game_turn(tr);
    return 1;
}
int game_headset(void) { void *p = player(); return p && il2_alive(il2_ref(p, f_hand[0])); }
float game_room(V3 from, Q4 turn, float w, float h, float away)
{
    float near = away;
    for (int i = 0; i < 9 && m_ray; i++) {
        V3 to = qrot(turn, (V3){ (i % 3 - 1) * w / 2200, (i / 3 - 1) * h / 2200, away });
        float far = vlen(to), hit[16] = { 0 };
        int layers = -1 & ~(1 << 2) & ~(1 << 8), no_triggers = 1;
        V3 way = vunit(to);
        void *a[] = { &from, &way, hit, &far, &layers, &no_triggers }, *r = il2_call(m_ray, 0, a);
        if (r && UNBOX(r, unsigned char) && hit[7] > .25f) near = fminf(near, away * hit[7] / far);
    }
    return fmaxf(near, away * .7f);                          // never small and right in your face: rather a bit into the wall
}
static uint32_t h_pc;
static double next_pc;
static void *walker(void)
{
    void *pc = il2_held(h_pc);
    if (il2_alive(pc)) return pc;
    if (now_s() < next_pc || !t_pc || !m_all) return 0;
    next_pc = now_s() + 1;
    il2_drop(h_pc); h_pc = 0;
    void *a[] = { t_pc }, *all = il2_call(m_all, 0, a);
    pc = il2_count(all) > 0 ? il2_items(all)[0] : 0;
    if (il2_alive(pc)) h_pc = il2_hold(pc);
    return h_pc ? pc : 0;
}
/// Every frame, because the game switches walking on again, for example after a roll. If it was off already it is left as it was.
void game_still(int yes)
{
    static uint32_t of;                                      // the walker that was stopped
    static int stopped;
    if (!yes && !stopped) return;
    void *pc = walker();
    if (stopped && of != h_pc) stopped = 0;                  // another level: a new one, who walks
    if (!pc || !f_linear) return;
    if (yes) { if (il2_bool(pc, f_linear)) { il2_set_bool(pc, f_linear, 0); stopped = 1; of = h_pc; } }
    else if (stopped) { il2_set_bool(pc, f_linear, 1); stopped = 0; }      // also when the menu of the game is what closed ours: that one stops you with another switch (HaltUpdateMovement)
}
void *game_menu_go(void) { void *pc = walker(); return pc && f_menu ? il2_ref(pc, f_menu) : 0; }
int game_menu(void) { void *go = game_menu_go(), *r = il2_alive(go) && m_on ? il2_call(m_on, go, 0) : 0; return r && UNBOX(r, unsigned char); }
void game_menu_shut(void) { void *pc = walker(); if (!pc || !f_toggle || !m_toggle || !game_menu()) return; il2_set_bool(pc, f_toggle, 1); il2_call(m_toggle, pc, 0); }

// ---- buttons ----

int hide_right, hide_left, hide_stick;
static int asking;                                           // it is this mod that asks
int game_button(int b)
{
    int any = (int)0x80000000;
    void *a[] = { &b, &any };
    asking++;
    void *r = il2_call(m_get, 0, a);
    asking--;
    return r && UNBOX(r, unsigned char);
}
static int hidden(int b, int raw)                            // OVRInput.Button and RawButton
{
    if (asking) return 0;
    if (hide_right && ((b & 0x200000) || (raw & 0x04000000))) return 1;
    if (hide_left && ((b & 0x2000) || (raw & 0x10000000))) return 1;
    return hide_stick && (b & 0x3000000) != 0;
}
static int (*old_held)(int, int, int, void *), (*old_down)(int, int, int, void *);
static float (*old_axis)(int, int, int, void *);
static int on_held(int b, int raw, int who, void *m) { return hidden(b, raw) ? 0 : old_held(b, raw, who, m); }
static int on_down(int b, int raw, int who, void *m) { return hidden(b, raw) ? 0 : old_down(b, raw, who, m); }
static float on_axis(int a, int raw, int who, void *m) { return !asking && ((hide_right && ((a & 2) || (raw & 4))) || (hide_left && ((a & 1) || (raw & 1)))) ? 0 : old_axis(a, raw, who, m); }

/// A method that is only a jump or two is too short to put something in front of it: what comes after it would be broken.
static int long_enough(void *code)
{
#ifdef __arm__
    uint32_t a = (uint32_t)code;
    if (a & 1) return 0;                                     // the game's code is ARM, not Thumb: this is something else
    const uint32_t *w = (const uint32_t *)a;
    if (w[0] == 0xE51FF004) return 1;                        // another mod was here first: its jump can be gone around like any other start
    for (int i = 0; i < 3; i++) {
        uint32_t c = w[i];
        if ((c >> 24) == 0xEA || (c & 0x0FFFFFF0) == 0x012FFF10 || (c & 0x0E108000) == 0x08108000 || (c & 0x0F7FF000) == 0x051FF000 || (c & 0x0FFFF000) == 0x01A0F000) return i > 2;
    }
#else
    (void)code;
#endif
    return 1;
}
int hook(void *klass, const char *name, int args, void *mine, void *old)
{
    void *m = il2_method(klass, name, args, 0), *code = m ? *(void **)m : 0;
    if (!code) { say("NOT hooked: %s", name); return 0; }
    if (!long_enough(code)) { say("NOT hooked: %s is too short", name); return 0; }
    int e = registerInlineHook((uint32_t)(uintptr_t)code, (uint32_t)(uintptr_t)mine, (uint32_t **)old);
    if (!e) e = inlineHook((uint32_t)(uintptr_t)code);
    if (e) say("NOT hooked: %s (error %d)", name, e);
    return !e;
}
int hands_hook(void)
{
    void *in = il2_class("", "OVRInput");
    return hook(in, "GetResolvedButton", 3, on_held, &old_held) + hook(in, "GetResolvedButtonDown", 3, on_down, &old_down) + hook(in, "GetResolvedAxis1D", 3, on_axis, &old_axis);
}
void game_quit(void)
{
    void *m = il2_method(il2_class("UnityEngine", "Application"), "Quit", 0, 0);
    say("closing the game");
    if (m) il2_call(m, 0, 0); else exit(0);
}
