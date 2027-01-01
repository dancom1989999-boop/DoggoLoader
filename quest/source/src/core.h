// What does not need the game: the mod list, the files on the headset, the settings of mods. Tested on a PC too (tests/).
#pragma once
#include <stddef.h>
#include <stdint.h>
#define VERSION "1.1.0"
#define SELF "libdoggo_loader.so"                            // sorts before the other Doggo mods, so it starts before them and can take back one that does not start
#define LEVELING "libdoggoleveling.so"
#ifndef BASE
#define BASE "/sdcard/DCIM/AoQMods/"
#endif
#define MODS BASE "mods/"
#define CONFIGS BASE "modconfigs/"
#define OWN BASE "DoggoLoader/"

typedef struct { char file[64], name[48], author[40], about[240], news[240], version[16], url[300], sha[65], needs[64]; unsigned size; int kept, comes; } Item;      // file: its name in the folder mods
typedef struct { char file[64], name[48], author[40], about[240], version[16]; int on, set; } Mod;      // set: it has settings
enum { V_BOOL, V_INT, V_FLOAT, V_TEXT };
typedef struct { char key[64], about[200], text[200]; int kind; double num; } Setting;

int  same(const char *a, const char *b);
int  newer(const char *a, const char *b);                    // 1.10 is newer than 1.9
int  good_name(const char *file);                            // plain letters, and .so or .pak at the end
void sha_file(const char *path, char *hex);                  // "" if it can't be read

int  list_read(const char *text, Item *out, int most, char *trouble, size_t n);      // how many are right
int  mods_scan(Mod *out, int most);                          // DoggoLeveling first, then by name
const char *off_folder(void);                                // where Treyo's loader keeps mods that are off
int  mod_switch(const char *file, int on);                   // for the next start. 1 = done
int  mod_remove(const char *file);                           // into DoggoLoader/backup

void store_load(void);                                       // at the start, before the other mods: a new version that did not start twice goes back. What it did: store_said
const char *store_said(void);
void store_fine(void);                                       // the game runs: the new ones are good
int  store_put(const char *part, const Item *i);             // this file, checked before, takes the place of the old one. 1 = done
int  store_bad(const char *file, const char *version);       // it did not start here
int  store_known(const char *file);                          // it was here once
void store_know(const char *file);
void version_of(const char *file, char *out, size_t n);      // of a file in the folder mods, "" if it is not there

int  settings_read(const char *file, Setting *out, int most);
int  setting_get(const char *file, const char *key, Setting *out);
int  setting_put(const char *file, const char *key, const char *value);      // value as it stands in the file: true, 1.5, or a text (then text = 1 adds the quotes)
int  setting_presses(const Setting *s);                      // it does something: the mod does it when it is switched on, and switches it off again itself
int  setting_text(const char *file, const char *key, const char *text);

// The tabs on the side of the menu, in DoggoLoader/tabs.txt. 0: none. "": one of its own. Else the name of the tab that it shares with other mods
#define DOGGOS "Doggo mods"
int  tab_can(const Mod *m);                                  // only the mods of others: the Doggo mods keep their places
const char *tab_of(const Mod *m);
void tab_put(const char *file, const char *where);
void tab_clean(char *name);                                  // takes out what can't be in a name. "" if nothing is left
void tabs_again(void);                                       // reads the file again
