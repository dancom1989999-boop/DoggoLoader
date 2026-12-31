// Doggo Loader for the standalone Quest version of Attack on Quest 0.5.0: gets mods, keeps them up to date, switches them on and off and changes their settings, in the game.
// It is started by Doggo's own patched game (boot.c), or by Treyo's AoQ-Modloader 1.4.0 like any other mod. New code; the idea is Treyo's (github.com/TreyoDev/AoQ-Modloader).
#include "button.h"
#include "core.h"
#include "game.h"
#include "get.h"
#include "menu.h"
#include "modapi.h"
#include <android/log.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

void say(const char *fmt, ...)
{
    static int lines;
    char s[400];
    va_list a;
    va_start(a, fmt);
    vsnprintf(s, sizeof s, fmt, a);
    va_end(a);
    __android_log_print(ANDROID_LOG_INFO, "DoggoLoader", "%s", s);
    if (lines >= 500) return;
    FILE *f = fopen(OWN "log.txt", lines++ ? "a" : "w");
    if (!f) return;
    fprintf(f, "%s\n", s);
    fclose(f);
}

static const char defaults[] =
    "{\n  \"entries\": [\n"
    "    {\"key\":\"OpenMenu\",\"type\":\"bool\",\"value\":false,\"description\":\"Switch this ON: Doggo Loader opens in front of you. It switches itself off again.\"},\n"
    "    {\"key\":\"WithDoggoLeveling\",\"type\":\"bool\",\"value\":true,\"description\":\"Hold X: DoggoLeveling opens, and Doggo Loader next to it. They close together too.\"},\n"
    "    {\"key\":\"Docked\",\"type\":\"bool\",\"value\":false,\"description\":\"The menu is on your left hand. The button at the top of the menu does the same.\"},\n"
    "    {\"key\":\"Size\",\"type\":\"float\",\"value\":1.0,\"description\":\"How big the menu is in front of you, from 0.5 to 1.5.\"},\n"
    "    {\"key\":\"SizeOnYourHand\",\"type\":\"float\",\"value\":0.32,\"description\":\"How big the menu is on your hand, from 0.16 to 0.6.\"},\n"
    "    {\"key\":\"UpdatesItself\",\"type\":\"bool\",\"value\":true,\"description\":\"Doggo Loader loads its own new versions. They are there the next time you start the game.\"},\n"
    "    {\"key\":\"KeepDoggoLeveling\",\"type\":\"bool\",\"value\":true,\"description\":\"Gets DoggoLeveling and its maps the first time. After that DoggoLeveling asks you itself when there is a new version.\"}\n"
    "  ]\n}\n";

/// Is this library in the game? By the names of what is in its memory, because every loader puts mods somewhere else.
static int in_memory(const char *name)
{
    char s[512];
    int yes = 0;
    FILE *f = fopen("/proc/self/maps", "r");
    while (f && !yes && fgets(s, sizeof s, f)) yes = strstr(s, name) != 0;
    if (f) fclose(f);
    return yes;
}

static void (*old_frame)(void *, void *);
static void on_frame(void *self, void *m)
{
    old_frame(self, m);
    static int frames, fine;
    static double first, last, next;
    double now = now_s();
    float dt = last > 0 && now - last < .1 ? (float)(now - last) : .0139f;
    last = now;
    if (!frames++) {
        first = now;
        say("running");
        menu_leveling_here(in_memory(LEVELING));
        button_init(in_memory("libmodloader.so"));
        if (*store_said()) menu_say("%s", store_said());
    }
    if (!fine && now - first > 8) { fine = 1; store_fine(); }
    if (now >= next) {                                       // from the menu of Treyo's loader
        Setting o;
        next = now + 1;
        if (setting_get(SELF, "OpenMenu", &o) && o.num) { setting_put(SELF, "OpenMenu", "false"); if (frames > 5) menu_ask(); }
    }
    button_tick(now);
    if (now - first > 3) get_tick();
    menu_tick(dt);
}

__attribute__((constructor, visibility("default"))) void lib_main(void)
{
    mkdir(BASE, 0755); mkdir(MODS, 0755); mkdir(CONFIGS, 0755); mkdir(OWN, 0755);
    say("Doggo Loader " VERSION " for Quest");
    store_load();                                            // first of all: a mod that did not start goes back before it is started again
    aoqmm_register(SELF, "Doggo Loader", VERSION, "Doggo", "Gets mods, keeps them up to date and changes their settings. Hold X, or switch on OpenMenu.");
    aoqmm_ensure_config(SELF, defaults);
    if (!il2_init()) { say("this game version can't be used"); return; }
    if (!game_init()) { say("something of the game is missing, see above: the menu can't be shown"); return; }
    int n = hook(il2_class("", "OVRManager"), "Update", 0, on_frame, &old_frame);
    if (!n) return;
    say("%d of 3 hooks for your hands are in", hands_hook());
}
