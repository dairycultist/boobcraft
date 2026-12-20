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

void load_level() {

	transform_test_sprite.x = 0.0;
	transform_test_sprite.y = 0.0;

	transform_miku.z = -0.5;

	camera.y = 0.5;
}

void unload_level() {}

void process_level(ubyte_t up, ubyte_t down, ubyte_t left, ubyte_t right, ubyte_t action_1, ubyte_t action_2, ubyte_t paused) {

	// movement
	if (left)
		camera.yaw -= 0.15;
	if (right)
		camera.yaw += 0.15;

	if (up) {

		camera.x += PLAYER_MOVE_SPEED * sin(camera.yaw);
		camera.z -= PLAYER_MOVE_SPEED * cos(camera.yaw);
	}
	if (down) {
		
		camera.x -= PLAYER_MOVE_SPEED * sin(camera.yaw);
		camera.z += PLAYER_MOVE_SPEED * cos(camera.yaw);
	}

	// draw
	draw_mesh(&camera, NULL, sky);
	draw_mesh(&camera, &transform_miku, miku);
	draw_mesh(&camera, &transform_test_sprite, test_sprite);
}