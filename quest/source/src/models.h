// Pictures and paint, for board.c.
#pragma once
#include "il2.h"
void *texture_levels(const unsigned char *data, int bytes, int w, int h, int format, int levels);
void  texture_slant(void *t, int n);
void *shader_material(const char *shader);
void  material_queue(void *mat, int q);
void  material_picture_only(void *mat, void *tex);
void *thing(const char *name, void *parent, V3 at, void *mesh, void *material);
void *go_transform(void *go);
