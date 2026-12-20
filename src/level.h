#ifndef LEVEL_H
#define LEVEL_H

#include "types.h"

void load_level(); // TODO pass a parameter determining level data, like a filepath or smth
void unload_level();
void process_level(ubyte_t up, ubyte_t down, ubyte_t left, ubyte_t right, ubyte_t action_1, ubyte_t action_2, int turn_x, int turn_y, ubyte_t paused);

#endif