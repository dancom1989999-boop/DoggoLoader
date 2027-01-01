// The small library under your mod. You don't have to change it, but you can.
// Works with Doggo Loader and with Treyo's AoQ-Modloader: both read the same two files for each mod, modconfigs/<name>.meta.json and modconfigs/<name>.json.
#pragma once
#include "il2.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// A_BUTTON: the player presses it, and pressed() says so once. Its name has to end in Now, or its text has to say (button)
enum { A_SWITCH, A_WHOLE, A_NUMBER, A_TEXT, A_BUTTON };
typedef struct { const char *key; int kind; double number; const char *text, *about; char now[200]; } Setting;      // number and text: what it is the first time

double      number(const char *key);                         // a switch is 1 or 0
const char *text(const char *key);
int         pressed(const char *key);

double      seconds(void);                                   // since the headset was switched on
int         level_is_new(void);                              // 1, once, when another level has started

void *engine(const char *name);                              // a function of Unity itself, "UnityEngine.Class::name". 0 if it is not there: look before you call it
int   hook(void *klass, const char *name, int args, void *mine, void *old);      // your code in the place of a method of the game. 1 = done

// say("text %d", 5) writes a line into DCIM/AoQMods/logs/<name>.txt on the headset

void mod_main(const char *file, const char *name, const char *version, const char *author, const char *about, Setting *s, int n, void (*start)(void), void (*frame)(void));
#define MOD(file, name, version, author, about, s, start, frame) \
    __attribute__((constructor, visibility("default"))) void lib_main(void) { mod_main(file, name, version, author, about, s, (int)(sizeof s / sizeof *s), start, frame); }
