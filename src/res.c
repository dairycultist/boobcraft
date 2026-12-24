#include "ezarray.h"
#include "res.h" // maybe change to resloader but it doesn't really matter

Mesh *sky;
Mesh *test_sprite;
Mesh *mesh_miku;
Mesh *mesh_level;

static unsigned char level_data_file[] = {
	// header (two big endian unsigned shorts representing the width and height of the tile data)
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

    // create level mesh
    unsigned char *file = level_data_file;

    unsigned short width  = (file[0] << 8) | file[1];
    unsigned short height = (file[2] << 8) | file[3];

    file += 4;

    unsigned int total_tiles = width * height;
    unsigned char *tiles = calloc(total_tiles, sizeof(unsigned char));

    for (int i = 0; i < total_tiles; i++) {

        // TODO handle the actual format instead of just pretending metadata = id
        tiles[i] = *file++;
    }

    // TODO it might be smart to entirely forgo normals (given what we're making) and instead add one float for vertex brightness
    EZArray mesh_data = {0}; // vertex position + uv data
	int vertex_count = 0;

    for (int i = 0; i < total_tiles; i++) {

        if (!tiles[i])
            continue;

        unsigned short x = i % width;
        unsigned short z = i / width;

        if (x == 0 || !tiles[(x - 1) + (z) * width]) {
            float d[] = {
                // +x facing
                x + 0, 0, z + 0, 1, 0,
                x + 0, 1, z + 0, 1, 1,
                x + 0, 0, z + 1, 0, 0,
                x + 0, 1, z + 1, 0, 1,
                x + 0, 0, z + 1, 0, 0,
                x + 0, 1, z + 0, 1, 1,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        if (z == 0 || !tiles[(x) + (z - 1) * width]) {
            float d[] = {
                // +z facing
                x + 0, 0, z + 0, 1, 0,
                x + 1, 0, z + 0, 0, 0,
                x + 0, 1, z + 0, 1, 1,
                x + 1, 1, z + 0, 0, 1,
                x + 0, 1, z + 0, 1, 1,
                x + 1, 0, z + 0, 0, 0,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        if (x == width - 1 || !tiles[(x + 1) + (z) * width]) {
            float d[] = {
                // -x facing
                x + 1, 0, z + 0, 0, 0,
                x + 1, 0, z + 1, 1, 0,
                x + 1, 1, z + 0, 0, 1,
                x + 1, 1, z + 1, 1, 1,
                x + 1, 1, z + 0, 0, 1,
                x + 1, 0, z + 1, 1, 0,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        if (z == height - 1 || !tiles[(x) + (z + 1) * width]) {
            float d[] = {
                // -z facing
                x + 0, 0, z + 1, 0, 0,
                x + 0, 1, z + 1, 0, 1,
                x + 1, 0, z + 1, 1, 0,
                x + 1, 1, z + 1, 1, 1,
                x + 1, 0, z + 1, 1, 0,
                x + 0, 1, z + 1, 0, 1,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        float d[] = {
            // floor
            x + 1, 0, z + 0, 1, 0,
            x + 0, 0, z + 0, 0, 0,
            x + 1, 0, z + 1, 1, 1,
            x + 0, 0, z + 1, 0, 1,
            x + 1, 0, z + 1, 1, 1,
            x + 0, 0, z + 0, 0, 0,
            // ceiling
            x + 1, 1, z + 0, 1, 0,
            x + 1, 1, z + 1, 1, 1,
            x + 0, 1, z + 0, 0, 0,
            x + 0, 1, z + 1, 0, 1,
            x + 0, 1, z + 0, 0, 0,
            x + 1, 1, z + 1, 1, 1,
        };

        append_ezarray(&mesh_data, d, sizeof(d));
        vertex_count += 12;
    }

    mesh_level = mesh_builder((const float *) mesh_data.data, mesh_data.byte_count, vertex_count, miku_surface, MESH_UNSHADED);
}

void unload_resources() {

    free_mesh(sky);
	free_mesh(test_sprite);
}