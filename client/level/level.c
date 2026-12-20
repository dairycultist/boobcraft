#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "level.h"
#include "../rendering/rendering.h"

#define PLAYER_MOVE_SPEED 0.1

Transform transform_zero;
Transform camera;

Mesh *sky;

Transform transform_test_sprite;
Mesh *test_sprite;

Transform transform_miku;
Mesh *miku;

void on_start() {

	SDL_Surface *miku_surface = load_surface("client/miku.ppm");

	sky = make_sky_mesh(load_surface("client/sky.ppm"));

	transform_test_sprite.x = 0.0;
	transform_test_sprite.y = 0.0;
	test_sprite = make_sprite_mesh(miku_surface, 0.3);

	transform_miku.z = -0.5;
	miku = import_mesh("client/miku.obj", miku_surface, 1);

	camera.y = 0.5;
}

void on_terminate() {

	free_mesh(sky);
	free_mesh(test_sprite);
}

void process(ubyte_t up, ubyte_t down, ubyte_t left, ubyte_t right, ubyte_t action_1, ubyte_t action_2, ubyte_t paused) {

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