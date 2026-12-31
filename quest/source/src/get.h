// The list of mods on GitHub, and loading them: in small pieces right to the disk, so it needs no memory and goes on where it stopped.
#pragma once
#include "core.h"
enum { I_GET, I_NEW, I_HERE, I_READY, I_OFF };               // not here, a newer one is out, you have it, it comes at the next start, it is switched off
extern Item items[24];
extern int item_n;
void get_look(void);                                         // reads the list again
void get_tick(void);
void get_item(const char *file);                             // load it, and what it needs
int  get_state(const Item *i);
const char *get_version(const Item *i);                      // the one you have
int  get_percent(const char *file);                          // -1: it is not being loaded. 0..100
int  get_busy(void);
int  get_ready(void);                                        // so many wait for the next start
int  get_updates(void);
const char *get_status(void);
