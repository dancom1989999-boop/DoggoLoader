// A flat board in the world that the mod draws itself: boxes, pictures and letters, all in one shape with one picture (board.bin, made by
// tools/boardart.py). The menu and the update window are made with it. Board.cs of the PC mod is the same in C#.
// Everything is in millimetres from the top left corner of the board.
#pragma once
#include "il2.h"
#include "board_pics.h"
enum { F_TEXT, F_BOLD, F_HEAD, F_TINY, B_FONTS };            // letters to read, thick ones, titles, and small ones for small text
typedef struct { uint32_t go, mesh, places, spots, tints; int room; float w, h; } Board;

int   board_ready(void);                                     // its picture is there. The first call loads it
void *board_show(Board *b, const char *name, float w, float h, int order, int over);      // what was drawn since board_start goes on this board; it is made if it is not there. over: nothing hides it. The object, or 0
void  board_gone(Board *b);
int   board_there(Board *b);

void  board_start(void);                                     // an empty sheet
void  board_plain(int on);                                   // text in one colour: its <color=..> count for nothing
int   board_named(const char *kind, const char *id);         // the picture with this name, or -1
void  board_clip(float top, float bottom);                   // from now on only what is between these two is drawn
void  board_box(float x, float y, float w, float h, float round, uint32_t rgba);
void  board_shade(float x, float y, float w, float h, float far, uint32_t rgba);      // soft all around, for a shadow or a glow
void  board_glow(float x, float y, float w, float h, uint32_t rgba);                    // brightest in its middle
void  board_pic(int pic, float x, float y, float w, float h, uint32_t rgba);          // whole, as large as fits, in the middle
void  board_fill(int pic, float x, float y, float w, float h, uint32_t rgba);         // fills the place; what is too much is cut off
void  board_turned(int pic, float mx, float my, float wide, float degrees, uint32_t rgba);      // turned around its middle
/// One line of text. y: the line that the letters stand on. <b>, <color=#..> and <size=..%> work. Returns where it ends.
float board_text(float x, float y, float size, int font, uint32_t rgba, const char *s);
float board_right(float right, float y, float size, int font, uint32_t rgba, const char *s);    // ends there; returns where it starts
float board_mid(float middle, float y, float size, int font, uint32_t rgba, const char *s);
float board_wide(const char *s, float size, int font);
float board_fit(const char *s, float size, int font, float w);                       // this size, or a smaller one with which it fits
/// Text over several lines, cut where it has to be. y: the top. A line break is a space, two are a new paragraph, and "- " starts a point. Returns how high it is; draw 0 = only that.
float board_words(float x, float y, float w, float size, float line, int font, uint32_t rgba, const char *s, int draw);
