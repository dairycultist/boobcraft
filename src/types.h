#ifndef TYPES_H
#define TYPES_H

#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

// might move these to a "consts.h" but for now I don't care
// debug error reporting is for reporting errors that happen because of my own
// incompetence as a programmer rather than something due to user configuration
#define DEBUG_ERROR_REPORTING
#define M_PI_DIV_2 (M_PI / 2)

typedef unsigned char ubyte_t;

typedef struct {

	char *data;
	int alloc_size;
	int byte_count;

} EZArray;

typedef struct {

	float x;
	float y;
	float z;
	float pitch;
	float yaw;

} Transform;

typedef enum {

  MESH_SHADED,
  MESH_UNSHADED,
  MESH_SKY, // does not take a transform matrix
  MESH_UI // 2D

} MeshType;

// generic struct for all types of mesh (2D, 3D, sky, etc)
typedef struct {

	MeshType type;

	GLuint vertex_array; // "VAO"
	uint vertex_count;
	GLuint texture;

} Mesh;

#endif