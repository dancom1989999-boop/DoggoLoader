// Talks to the game by name, not by address, through the functions IL2CPP itself offers.
// So nothing here depends on addresses of one build of the game, and a game error can't crash the mod.
#pragma once
#include <stdint.h>
typedef struct { float x, y, z; } V3;
typedef struct { float x, y, z, w; } Q4;

int   il2_init(void);                       // 1 if IL2CPP could be reached
void *il2_class(const char *ns, const char *name);
void *il2_method(void *klass, const char *name, int args, const char *first);   // first: types of the arguments without namespace, "Vector3,,Single", or 0
/// The game leaves out what it does not use itself, and that differs from version to version. The engine still has it: then it is asked directly.
/// kind: IC_SETBOOL, IC_GETV3 or IC_SETV3. What comes back is used like any other method.
enum { IC_SETBOOL, IC_GETV3, IC_SETV3, IC_FILL, IC_GETO, IC_SETO, IC_GETBOOL };           // IC_GETO and IC_SETO: an object of the game. IC_FILL: int f(array), and the number comes back
void *il2_engine(const char *name);
void *il2_method_or(void *klass, const char *name, int args, const char *engine, int kind);
void *il2_field(void *klass, const char *name);
void *il2_call(void *method, void *self, void **args);        // 0 on a game error too
void *il2_type(void *klass);
void *il2_new(void *klass);
void *il2_str(const char *s);
uint32_t il2_hold(void *o);                 // keeps a game object known to its memory cleaner
void *il2_held(uint32_t h);
void  il2_drop(uint32_t h);
int   il2_int(void *o, void *f);
int   il2_bool(void *o, void *f);
void *il2_ref(void *o, void *f);
void  il2_set_bool(void *o, void *f, int v);
void  il2_wake(void *klass);                // before its static fields are read
int   il2_sint(void *f);
float il2_sfloat(void *f);
int   il2_sbool(void *f);
void *il2_sref(void *f);
int   il2_alive(void *o);                   // a Unity object that still exists
void  il2_sset(void *f, void *v);
void  il2_ssetf(void *f, float v);
void  il2_sget(void *f, void *v);
void  il2_get(void *o, void *f, void *v);
void  il2_set(void *o, void *f, void *v);
void *il2_box(void *klass, void *v);
void *il2_array(void *klass, int n);
void *il2_class_of(void *o);
void *il2_inner(void *klass, const char *start);
int   il2_is(void *o, const char *class_name);
int   il2_count(void *array);
void **il2_items(void *array);
int   il2_text_is(void *str, const char *want);
#define UNBOX(o, type) (*(type *)((char *)(o) + 2 * sizeof(void *)))

void say(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
