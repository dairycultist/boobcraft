#include "res.h" // maybe change to resloader but it doesn't really matter

Mesh *sky;
Mesh *test_sprite;
Mesh *mesh_miku;
Mesh *mesh_level;

static unsigned char level_data_file[] = {
	// header (two unsigned shorts representing the width and height of the tile data)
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
	// TODO room tiles also have a payload:
	//   2 bytes for floor (texture index + height)
	//   2 bytes for ceiling (if it has one; texture index + height)
	//   n bytes for additional texture indices (depending on room shape)
	0b00000000, 0b00000011,
	0b00000010, 0b00000011,

	// other than tile data we'll probably have the level file include raw png data for a custom tile texture atlas
};

void load_resources() {

    SDL_Surface *miku_surface = load_surface("res/miku.png");

    sky = make_sky_mesh(load_surface("res/sky.png"));
	test_sprite = make_sprite_mesh(miku_surface, 0.3);
	mesh_miku = import_mesh("res/miku.obj", miku_surface, 1);

    // TODO create level mesh
    // Mesh *mesh_builder(const float data[], const int byte_count, const int vertex_count, const SDL_Surface *surface, MeshType type);
}

void unload_resources() {

    free_mesh(sky);
	free_mesh(test_sprite);
}