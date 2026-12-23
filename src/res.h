#ifndef RES_H
#define RES_H

#include "render.h"

extern Mesh *sky;
extern Mesh *test_sprite;
extern Mesh *mesh_miku;
extern Mesh *mesh_level;

void load_resources();
void unload_resources();

#endif