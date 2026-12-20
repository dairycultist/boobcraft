#ifndef LEVEL_H
#define LEVEL_H

typedef unsigned char ubyte_t;

void on_start();
void on_terminate();
void process(ubyte_t up, ubyte_t down, ubyte_t left, ubyte_t right, ubyte_t action_1, ubyte_t action_2, ubyte_t paused);

#endif