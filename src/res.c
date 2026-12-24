#include "ezarray.h"
#include "res.h" // maybe change to resloader but it doesn't really matter

Mesh *sky;
Mesh *test_sprite;
Mesh *mesh_miku;
Mesh *mesh_level;

typedef struct {
    ubyte_t metadata;
    ubyte_t floor_h;
    ubyte_t ceil_h;
    ubyte_t floor_tex;
    ubyte_t ceil_tex;
} Tile;

static ubyte_t level_data_file[] = {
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
	//   1 byte for floor height (heights are quantized into 16 per unit)
    //   1 byte for ceiling height
    //   1 byte for floor texture index
    //   1 byte for ceiling texture index (ONLY if has ceiling)
	//   n bytes for additional texture indices (count depends on room shape)
	0b00000000,
    0b00000011, 0, 24,
	0b00000011, 4, 12,
    0b00000011, 0, 32,

	// other than tile data we'll probably have the level file include raw png data for a custom tile texture atlas
};

void load_resources() {

    SDL_Surface *miku_surface = load_surface("res/miku.png");

    sky = make_sky_mesh(load_surface("res/sky.png"));
	test_sprite = make_sprite_mesh(miku_surface, 0.3);
	mesh_miku = import_mesh("res/miku.obj", miku_surface, 1);

    // create level mesh
    ubyte_t *file = level_data_file;

    unsigned short width  = (file[0] << 8) | file[1];
    unsigned short height = (file[2] << 8) | file[3];

    file += 4;

    unsigned int total_tiles = width * height;
    Tile *tiles = calloc(total_tiles, sizeof(Tile));

    for (int i = 0; i < total_tiles; i++) {

        // TODO expand full tiles into a series of 0s instead of keeping the metadata how it is
        tiles[i].metadata = *file++;

        if (tiles[i].metadata) {

            tiles[i].floor_h = *file++;
            tiles[i].ceil_h = *file++;
        }
    }

    // TODO it might be smart to entirely forgo normals (given what we're making) and instead add one float for vertex brightness
    EZArray mesh_data = {0}; // vertex position + uv data
	int vertex_count = 0;

    for (int i = 0; i < total_tiles; i++) {

        if (!tiles[i].metadata)
            continue;

        unsigned short x = i % width;
        unsigned short z = i / width;

        float floor_y = tiles[i].floor_h / 16.0;
        float ceil_y = tiles[i].ceil_h / 16.0;

        Tile *nx_tile = NULL;

        if (x != 0 &&  tiles[(x - 1) + z * width].metadata)
            nx_tile = &tiles[(x - 1) + z * width];

        float nx_floor_y = nx_tile ? nx_tile->floor_h / 16.0 : -6967.0;
        float nx_ceil_y  = nx_tile ? nx_tile->ceil_h  / 16.0 : -6967.0;

        // +x facing
        for (int tier = 0; tier < ceil_y; tier++) {

            if (tier + 1 < floor_y)
                continue;

            float y1[2], y2[2];
            ubyte_t floor_within = nx_floor_y > tier && nx_floor_y < tier + 1;
            ubyte_t  ceil_within = nx_ceil_y  > tier && nx_ceil_y  < tier + 1;

            ubyte_t wall_count = 0;

            if (!floor_within && !ceil_within) {
                y1[0] = fmax(tier, floor_y);
                y2[0] = fmin(tier + 1, ceil_y);
                wall_count++;
            } else {
                if (floor_within) {
                    y1[0] = fmax(tier, floor_y);
                    y2[0] = fmin(tier + 1, nx_floor_y);
                    wall_count++;
                }
                if (ceil_within) {
                    y1[wall_count] = fmax(tier, nx_ceil_y);
                    y2[wall_count] = fmin(tier + 1, ceil_y);
                    wall_count++;
                }
            }

            while (wall_count-- > 0) {

                float v1 = fmod(y1[wall_count], 1);
                float v2 = fmod(y2[wall_count] - 0.5, 1) + 0.5;
                float d[] = {
                    x, y1[wall_count], z,     1, v1,
                    x, y2[wall_count], z,     1, v2,
                    x, y1[wall_count], z + 1, 0, v1,
                    x, y2[wall_count], z + 1, 0, v2,
                    x, y1[wall_count], z + 1, 0, v1,
                    x, y2[wall_count], z,     1, v2,
                };
                append_ezarray(&mesh_data, d, sizeof(d));
                vertex_count += 6;
            }
        }

        if (z == 0 || !tiles[(x) + (z - 1) * width].metadata) {
            float d[] = {
                // +z facing
                x + 0, 0, z + 0, 0, 0,
                x + 1, 0, z + 0, 1, 0,
                x + 0, 1, z + 0, 0, 1,
                x + 1, 1, z + 0, 1, 1,
                x + 0, 1, z + 0, 0, 1,
                x + 1, 0, z + 0, 1, 0,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        if (x == width - 1 || !tiles[(x + 1) + (z) * width].metadata) {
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

        if (z == height - 1 || !tiles[(x) + (z + 1) * width].metadata) {
            float d[] = {
                // -z facing
                x + 0, 0, z + 1, 1, 0,
                x + 0, 1, z + 1, 1, 1,
                x + 1, 0, z + 1, 0, 0,
                x + 1, 1, z + 1, 0, 1,
                x + 1, 0, z + 1, 0, 0,
                x + 0, 1, z + 1, 1, 1,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        if (tiles[i].metadata & 1) {
            float d[] = {
                // ceiling
                x + 1, ceil_y, z + 0, 1, 0,
                x + 1, ceil_y, z + 1, 1, 1,
                x + 0, ceil_y, z + 0, 0, 0,
                x + 0, ceil_y, z + 1, 0, 1,
                x + 0, ceil_y, z + 0, 0, 0,
                x + 1, ceil_y, z + 1, 1, 1,
            };
            append_ezarray(&mesh_data, d, sizeof(d));
            vertex_count += 6;
        }

        float d[] = {
            // floor
            x + 1, floor_y, z + 0, 1, 0,
            x + 0, floor_y, z + 0, 0, 0,
            x + 1, floor_y, z + 1, 1, 1,
            x + 0, floor_y, z + 1, 0, 1,
            x + 1, floor_y, z + 1, 1, 1,
            x + 0, floor_y, z + 0, 0, 0,
        };

        append_ezarray(&mesh_data, d, sizeof(d));
        vertex_count += 6;
    }

    mesh_level = mesh_builder((const float *) mesh_data.data, mesh_data.byte_count, vertex_count, miku_surface, MESH_UNSHADED);
}

void unload_resources() {

    free_mesh(sky);
	free_mesh(test_sprite);
}