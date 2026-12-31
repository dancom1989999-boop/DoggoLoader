#pragma once
void menu_say(const char *fmt, ...) __attribute__((format(printf, 1, 2)));      // in the menu, or on a small board when it is shut
void menu_tick(float dt);
void menu_ask(void);                                         // open it a moment later
int  menu_open(void);
void menu_leveling_here(int yes);                            // DoggoLeveling was started too
