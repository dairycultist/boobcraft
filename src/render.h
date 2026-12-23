#ifndef RENDERING_H
#define RENDERING_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include "types.h"

// free aspect ratio is outside of scope (involves updating UI meshes and their positions plus the projection matrix, no thanks)
// 4:3 is nice and retro
#define ASPECT 1.333
#define FOV 100
#define NEAR_PLANE 0.01
#define FAR_PLANE 100.0

SDL_Surface *load_surface(const char *path);
Mesh *mesh_builder(const float data[], const int byte_count, const int vertex_count, const SDL_Surface *surface, MeshType type);
Mesh *import_mesh(const char *obj_path, const SDL_Surface *surface, int is_shaded);
Mesh *make_sky_mesh(const SDL_Surface *surface);
Mesh *make_sprite_mesh(const SDL_Surface *surface, float u_amt);
void draw_mesh(const Transform *camera, const Transform *mesh_transform, const Mesh *mesh);
void free_mesh(Mesh *mesh);
void initialize_shaders();

#endif
