#ifndef TYPES_H
#define TYPES_H

#include <GL/glew.h>

#define PI 3.141592
#define PI_DIV_2 (PI / 2)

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