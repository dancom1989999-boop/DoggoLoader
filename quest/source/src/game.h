// The game itself: finding things in it, making objects, buttons, hooks.
#pragma once
#include "il2.h"
#include "board.h"
double now_s(void);
int   game_init(void);
int   game_button(int b);                                    // OVRInput.Button, held. Also when it is hidden from the rest of the game
void *game_make(const char *name);
void *game_add(void *go, void *type);
void  game_destroy(void *o);
void *game_transform(void *component);
V3    game_pos(void *tr);
V3    game_forward(void *tr);
Q4    game_turn(void *tr);
V3    game_size(void *tr);
void  game_place(void *tr, V3 at, Q4 turn);
void  game_scale(void *tr, V3 s);
void *go_transform(void *go);
void *thing(const char *name, void *parent, V3 at, void *mesh, void *material);
void *game_find(const char *name);                           // an object by its name, 0 if it is not there or not active
void  game_with(void *tr, void *like);                       // it moves along with what the other one moves along with
void *game_eyes(void);                                       // the transform of your eyes
int   game_hand(int right, V3 *at, Q4 *turn);
int   game_headset(void);                                    // your hands are there
float game_room(V3 from, Q4 turn, float w, float h, float away);      // how far a wall is, at most away
void  game_still(int yes);                                   // you don't walk
int   game_menu(void);                                       // the game's own menu is open
void  game_menu_shut(void);
void  game_quit(void);
int   hook(void *klass, const char *name, int args, void *mine, void *old);

// what the rest of the game does not get to see of the buttons
extern int hide_right, hide_left, hide_stick;                // the right trigger, the left one, the right stick up and down
int   hands_hook(void);
