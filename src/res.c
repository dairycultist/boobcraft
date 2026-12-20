#include "res.h"

Mesh *sky;
Mesh *test_sprite;
Mesh *miku;

void load_resources() {

    SDL_Surface *miku_surface = load_surface("res/miku.ppm");

    sky = make_sky_mesh(load_surface("res/sky.ppm"));
	test_sprite = make_sprite_mesh(miku_surface, 0.3);
	miku = import_mesh("res/miku.obj", miku_surface, 1);
}

void unload_resources() {

    free_mesh(sky);
	free_mesh(test_sprite);
}