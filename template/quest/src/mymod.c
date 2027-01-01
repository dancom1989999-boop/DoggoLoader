// Your mod. This example makes the mist in the game thicker, and shows every kind of setting Doggo Loader can show.
// Change the lines under "Your mod" first, then write your own things.
#include "lib/mod.h"

// ---- Your mod ----
#define FILE_NAME "libmymod.so"             // has to be the same as in jni/Android.mk: there it is mymod, without lib and .so
#define NAME      "My Mod"
#define VERSION   "1.0.0"                   // make this higher for every new version
#define AUTHOR    "Your name"
#define ABOUT     "More mist."

// ---- Settings: Doggo Loader shows them by itself ----
static Setting settings[] = {
    { "Enabled",     A_SWITCH, 1, "",       "More mist." },
    { "Amount",      A_NUMBER, 3, "",       "How many times as much mist as the game has." },
    { "Colour",      A_WHOLE,  0, "",       "The colour of the mist. 0: the game's own, 1: blue, 2: red." },
    { "Words",       A_TEXT,   0, "Hello!", "What the button below writes in the log." },
    { "SayHelloNow", A_BUTTON, 0, "",       "Says hello. (button)" },      // the name ends in Now: Doggo Loader shows a button
};

// ---- What it does ----
// The game on Quest is made with IL2CPP: you ask for things by their name. Two ways:
//   engine("UnityEngine.RenderSettings::set_fogDensity")     a function of Unity itself. You call it like a C function.
//   il2_method(il2_class("", "OVRManager"), "Update", 0, 0)  a method of the game. You call it with il2_call, or put your own code before it with hook().

typedef struct { float r, g, b, a; } Color;
static float (*get_mist)(void);
static void (*set_mist)(float), (*get_colour)(Color *), (*set_colour)(Color *);
static float was;
static Color was_colour;
static int changed;

static void new_level(void) { changed = 0; }                 // another level has its own mist

static void every_second(void)
{
    if (!get_mist || !set_mist || !get_colour || !set_colour) return;
    if (!number("Enabled")) {                                // everything back as it was
        if (changed) { set_mist(was); set_colour(&was_colour); changed = 0; }
        return;
    }
    if (!changed) { was = get_mist(); get_colour(&was_colour); changed = 1; }
    Color blue = { .30f, .45f, .70f, 1 }, red = { .60f, .25f, .20f, 1 };
    set_mist(was * (float)number("Amount"));
    set_colour(number("Colour") == 1 ? &blue : number("Colour") == 2 ? &red : &was_colour);
}

// Once in every frame: keep it short.
static void every_frame(void)
{
    static double next;
    if (level_is_new()) new_level();
    if (pressed("SayHelloNow")) say("%s", text("Words"));
    if (seconds() >= next) { next = seconds() + 1; every_second(); }
}

// ---- Changing what the game does: your code before or after something of the game ----
// old_update(self, m) is what the game does there. Leave it out and the game does not do it any more. m: always the last argument, pass it on.
//
// static void (*old_update)(void *, void *);
// static void my_update(void *self, void *m)
// {
//     // before it
//     old_update(self, m);
//     // after it
// }
// and in start():  hook(il2_class("", "NameOfTheClass"), "Update", 0, my_update, &old_update);

// When the game starts. There is no level yet: only get ready here.
static void start(void)
{
    get_mist   = engine("UnityEngine.RenderSettings::get_fogDensity");
    set_mist   = engine("UnityEngine.RenderSettings::set_fogDensity");
    get_colour = engine("UnityEngine.RenderSettings::get_fogColor_Injected");
    set_colour = engine("UnityEngine.RenderSettings::set_fogColor_Injected");
}

MOD(FILE_NAME, NAME, VERSION, AUTHOR, ABOUT, settings, start, every_frame)
