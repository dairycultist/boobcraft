#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "level.h"
#include "res.h"

#define PLAYER_MOVE_SPEED 0.1

Transform transform_zero;
Transform camera;

Transform transform_test_sprite;

Transform transform_miku;

Mesh *mesh_level;

unsigned char level_data_file[] = {
	// header (two shorts representing the width and height of the tile data)
	0, 2, 0, 2,
	
	// tile data
	// the first byte of a tile is its metadata. bits 1 and 2 determine if it's:
	//   00: a full tile
	//   01: unused
	//   10: a room tile without a ceiling
	//   11: a room tile with a ceiling
	// the remaining bits' meaning depend on the tile type:
	//   if it's a full tile, they represent the number of full tiles following this full tile (e.g. if it's 2, there are 3 full tiles in a row)
	//   if it's a room tile, it determines the tile's shape (corner rounding, wall indents, etc)
	// room tiles also have a payload:
	//   2 bytes for floor (texture index + height)
	//   2 bytes for ceiling (if it has one; texture index + height)
	//   n bytes for additional texture indices (depending on room shape)
	0b00000000,

	// other than tile data we'll probably have the level file include raw png data for a custom tile texture atlas
};

void load_level() {

	transform_test_sprite.x = 0.0;
	transform_test_sprite.y = 0.0;

	transform_miku.z = -0.5;

	camera.y = 0.5;

	// TODO create level mesh
}

void unload_level() {}

void process_level(ubyte_t up, ubyte_t down, ubyte_t left, ubyte_t right, ubyte_t action_1, ubyte_t action_2, int turn_x, int turn_y, ubyte_t paused) {

	// movement
	camera.yaw   += turn_x * 0.02;
	camera.pitch += turn_y * 0.02;

	if (camera.pitch > M_PI_DIV_2)
		camera.pitch = M_PI_DIV_2;
	else if (camera.pitch < -M_PI_DIV_2)
		camera.pitch = -M_PI_DIV_2;

	if (up) {

		camera.x += PLAYER_MOVE_SPEED * sin(camera.yaw);
		camera.z -= PLAYER_MOVE_SPEED * cos(camera.yaw);
	}
	if (down) {
		
		camera.x -= PLAYER_MOVE_SPEED * sin(camera.yaw);
		camera.z += PLAYER_MOVE_SPEED * cos(camera.yaw);
	}
	if (left) {

		camera.x -= PLAYER_MOVE_SPEED * cos(camera.yaw);
		camera.z -= PLAYER_MOVE_SPEED * sin(camera.yaw);
	}
	if (right) {
		
		camera.x += PLAYER_MOVE_SPEED * cos(camera.yaw);
		camera.z += PLAYER_MOVE_SPEED * sin(camera.yaw);
	}

	// draw
	draw_mesh(&camera, NULL, sky);
	draw_mesh(&camera, &transform_miku, miku);
	draw_mesh(&camera, &transform_test_sprite, test_sprite);
}