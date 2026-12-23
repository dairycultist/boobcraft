// this file handles both 2D and 3D mesh data creation, rendering, manipulation, and destruction

// TODO add better error reporting for functions like import_mesh

#include <math.h>

#include "render.h"
#include "ezarray.h"

#define UV_EPSILON (1.0 / 512 / 2)

// shader programs
static GLuint sp_shaded;
static GLuint sp_unshaded;

// perspective projection matrix (converts from view space to clip space)
// https://www.songho.ca/opengl/gl_projectionmatrix.html#fov
static GLfloat proj_matrix[4][4] = {
	{1.0 / tan((FOV / 2) * (M_PI / 180)) / ASPECT, 0,                                         0,                                                         0},
	{0,                                            1.0 / tan((FOV / 2) * (M_PI / 180)),       0,                                                         0},
	{0,                                            0,                                         -    (FAR_PLANE + NEAR_PLANE) / (FAR_PLANE - NEAR_PLANE), -1},
	{0,                                            0,                                         -(2 * FAR_PLANE * NEAR_PLANE) / (FAR_PLANE - NEAR_PLANE),  0},
};

static GLuint load_shader(const char *shadercode, GLenum shader_type) {

	GLuint shader = glCreateShader(shader_type);
	glShaderSource(shader, 1, &shadercode, NULL);
	glCompileShader(shader);

	return shader;
}

static GLuint load_shader_program(const char *vertex_shadercode, const char *fragment_shadercode) {
	
	GLuint shader_program = glCreateProgram();
	glAttachShader(shader_program, load_shader(vertex_shadercode, GL_VERTEX_SHADER)); // does not catch errors load_shader makes lol
	glAttachShader(shader_program, load_shader(fragment_shadercode, GL_FRAGMENT_SHADER));
	glLinkProgram(shader_program); // apply changes to shader program, not gonna call "glUseProgram" yet bc not drawing

	// IF you want to have arbitrary shaders allowed, you should stop using glGetAttribLocation/glGetUniformLocation, but I don't so I won't
	// https://stackoverflow.com/questions/15639957/glgetattriblocation-returns-1-when-retrieving-existing-shader-attribute

	return shader_program;
}

SDL_Surface *load_surface(const char *path) {

	SDL_Surface *surface = IMG_Load(path);

	// flip texture vertically to match OpenGL spec
	unsigned char *pixels = (unsigned char *) surface->pixels;
	int pixelBytes = surface->format->BytesPerPixel;

	for (int y = 0; y < surface->h / 2; y++) {

		for (int x = 0; x < surface->w; x++) {

			int top = x + y * surface->h;
			int bottom = x + (surface->w * surface->h - (y + 1) * surface->h);

			for (int i=0; i<pixelBytes; i++) {

				unsigned char hold = pixels[top * pixelBytes + i];
				pixels[top * pixelBytes + i] = pixels[bottom * pixelBytes + i];
				pixels[bottom * pixelBytes + i] = hold;
			}
		}
	}

	return surface;
}

Mesh *mesh_builder(const float data[], const int byte_count, const int vertex_count, const SDL_Surface *surface, MeshType type) {

	// make vertex array
	GLuint vertex_array;
	glGenVertexArrays(1, &vertex_array);
	glBindVertexArray(vertex_array);

	// make vertex buffer (stored by vertex_array)
	GLuint vertexBuffer;
	glGenBuffers(1, &vertexBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);					// make it the active buffer
	glBufferData(GL_ARRAY_BUFFER, byte_count, data, GL_STATIC_DRAW);// copy vertex data into the active buffer

	// link active vertex data and shader attributes
	if (type == MESH_SHADED) {

		GLint pos_attrib = glGetAttribLocation(sp_shaded, "position");
		glVertexAttribPointer(pos_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, 0);
		glEnableVertexAttribArray(pos_attrib); // requires a VAO to be bound

		GLint normal_attrib = glGetAttribLocation(sp_shaded, "normal");
		glVertexAttribPointer(normal_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, (GLvoid *) (sizeof(float) * 3));
		glEnableVertexAttribArray(normal_attrib);

		GLint uv_attrib = glGetAttribLocation(sp_shaded, "UV");
		glVertexAttribPointer(uv_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 8, (GLvoid *) (sizeof(float) * 6));
		glEnableVertexAttribArray(uv_attrib);

	} else { // MESH_UNSHADED, MESH_SKY, MESH_UI

		GLint pos_attrib = glGetAttribLocation(sp_unshaded, "position");
		glVertexAttribPointer(pos_attrib, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 5, 0);
		glEnableVertexAttribArray(pos_attrib);

		GLint uv_attrib = glGetAttribLocation(sp_unshaded, "UV");
		glVertexAttribPointer(uv_attrib, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 5, (GLvoid *) (sizeof(float) * 3));
		glEnableVertexAttribArray(uv_attrib);
	}

	// debind vertex array
	glBindVertexArray(0);

	// create texture object
	GLuint texture;
	glGenTextures(1, &texture);

	// bind texture (to active texture 2D)
	glBindTexture(GL_TEXTURE_2D, texture);

	// wrap repeat
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

	// texture filtering
	if (type == MESH_SKY) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	} else {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}

	// write texture data to GL_TEXTURE_2D buffer (since we're loading from a PNG we need to tell the buffer the surface has alpha)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, surface->w, surface->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);

	// create final mesh object to return
	Mesh *mesh = malloc(sizeof(Mesh));
	mesh->vertex_array = vertex_array;
	mesh->vertex_count = vertex_count;
	mesh->type = type;
	mesh->texture = texture;

	return mesh;
}

// returns NULL on error
Mesh *import_mesh(const char *obj_path, const SDL_Surface *surface, int is_shaded) {

	// read obj file
	FILE *file = fopen(obj_path, "r");

	if (file == NULL) {
		return NULL;
	}

	char line[1024];

	EZArray position_data  = {0};
	EZArray normal_data    = {0};
	EZArray texture_data   = {0};
	EZArray composite_data = {0}; // stores combined vertex position, normal, and texture data

	int vertex_count = 0;

	while (fgets(line, 1024, file)) {

		char prefix[8];

		sscanf(line, "%s", prefix);

		if (!strcmp(prefix, "v")) {

			float v[3];
			
			sscanf(line, "v %f %f %f", &v[0], &v[1], &v[2]);

			// obj vertices have reverse xz
			v[0] = -v[0];
			v[2] = -v[2];

			append_ezarray(&position_data, v, sizeof(float) * 3);
		}

		else if (!strcmp(prefix, "vn")) {

			float n[3];
			
			sscanf(line, "vn %f %f %f", &n[0], &n[1], &n[2]);

			// idk why I have to do this but it fixes lighting so
			n[0] = -n[0];

			append_ezarray(&normal_data, n, sizeof(float) * 3);
		}

		else if (!strcmp(prefix, "vt")) {

			float n[2];
			
			sscanf(line, "vt %f %f", &n[0], &n[1]);

			append_ezarray(&texture_data, n, sizeof(float) * 2);
		}

		else if (!strcmp(prefix, "f")) {

			// only works with tris right now (no quads or ngons)

			GLuint p[3]; // vertex position indices
			GLuint t[3]; // vertex texture coordinate indices
			GLuint n[3]; // vertex normal indices
			
			sscanf(line, "f %u/%u/%u %u/%u/%u %u/%u/%u",
				&p[0], &t[0], &n[0],
				&p[1], &t[1], &n[1],
				&p[2], &t[2], &n[2]);

			// convert vertex indices to vertex positions (indices start at 1 for some reason)
			               append_ezarray(&composite_data, position_data.data + ((p[0] - 1) * sizeof(float) * 3), sizeof(float) * 3);
			if (is_shaded) append_ezarray(&composite_data, normal_data.data +   ((n[0] - 1) * sizeof(float) * 3), sizeof(float) * 3);
			               append_ezarray(&composite_data, texture_data.data +  ((t[0] - 1) * sizeof(float) * 2), sizeof(float) * 2);

			               append_ezarray(&composite_data, position_data.data + ((p[1] - 1) * sizeof(float) * 3), sizeof(float) * 3);
			if (is_shaded) append_ezarray(&composite_data, normal_data.data +   ((n[1] - 1) * sizeof(float) * 3), sizeof(float) * 3);
			               append_ezarray(&composite_data, texture_data.data +  ((t[1] - 1) * sizeof(float) * 2), sizeof(float) * 2);

			               append_ezarray(&composite_data, position_data.data + ((p[2] - 1) * sizeof(float) * 3), sizeof(float) * 3);
			if (is_shaded) append_ezarray(&composite_data, normal_data.data +   ((n[2] - 1) * sizeof(float) * 3), sizeof(float) * 3);
			               append_ezarray(&composite_data, texture_data.data +  ((t[2] - 1) * sizeof(float) * 2), sizeof(float) * 2);
			
			vertex_count += 3;
		}
	}

	fclose(file);

	return mesh_builder((const float *) composite_data.data, composite_data.byte_count, vertex_count, surface, is_shaded ? MESH_SHADED : MESH_UNSHADED);
}

Mesh *make_sky_mesh(const SDL_Surface *surface) {

	// hardcoded inverted cube with sidelength 100 units (aka a cheap skybox)
	const float data[] = {
		// +z
		50, 50, 50, 	0.5  - UV_EPSILON, 0.75 - UV_EPSILON,
		-50, -50, 50, 	0.25 + UV_EPSILON, 0.5  + UV_EPSILON,
		-50, 50, 50, 	0.25 + UV_EPSILON, 0.75 - UV_EPSILON,
		50, 50, 50, 	0.5  - UV_EPSILON, 0.75 - UV_EPSILON,
		50, -50, 50, 	0.5  - UV_EPSILON, 0.5  + UV_EPSILON,
		-50, -50, 50, 	0.25 + UV_EPSILON, 0.5  + UV_EPSILON,
		// -z
		50, 50, -50, 	0.75 + UV_EPSILON, 0.75 - UV_EPSILON,
		-50, 50, -50, 	1    - UV_EPSILON, 0.75 - UV_EPSILON,
		-50, -50, -50, 	1    - UV_EPSILON, 0.5  + UV_EPSILON,
		50, 50, -50, 	0.75 + UV_EPSILON, 0.75 - UV_EPSILON,
		-50, -50, -50, 	1    - UV_EPSILON, 0.5  + UV_EPSILON,
		50, -50, -50, 	0.75 + UV_EPSILON, 0.5  + UV_EPSILON,
		// +x
		50, 50, 50, 	0.5  + UV_EPSILON, 0.75 - UV_EPSILON,
		50, 50, -50, 	0.75 - UV_EPSILON, 0.75 - UV_EPSILON,
		50, -50, -50, 	0.75 - UV_EPSILON, 0.5  + UV_EPSILON,
		50, 50, 50, 	0.5  + UV_EPSILON, 0.75 - UV_EPSILON,
		50, -50, -50, 	0.75 - UV_EPSILON, 0.5  + UV_EPSILON,
		50, -50, 50, 	0.5  + UV_EPSILON, 0.5  + UV_EPSILON,
		// -x
		-50, 50, 50, 	0.25 - UV_EPSILON, 0.75 - UV_EPSILON,
		-50, -50, -50, 	0    + UV_EPSILON, 0.5  + UV_EPSILON,
		-50, 50, -50, 	0    + UV_EPSILON, 0.75 - UV_EPSILON,
		-50, 50, 50, 	0.25 - UV_EPSILON, 0.75 - UV_EPSILON,
		-50, -50, 50, 	0.25 - UV_EPSILON, 0.5  + UV_EPSILON,
		-50, -50, -50, 	0    + UV_EPSILON, 0.5  + UV_EPSILON,
		// +y
		50, 50, 50, 	0.5  - UV_EPSILON, 0.75 + UV_EPSILON,
		-50, 50, 50, 	0.25 + UV_EPSILON, 0.75 + UV_EPSILON,
		-50, 50, -50, 	0.25 + UV_EPSILON, 1    - UV_EPSILON,
		50, 50, 50, 	0.5  - UV_EPSILON, 0.75 + UV_EPSILON,
		-50, 50, -50, 	0.25 + UV_EPSILON, 1    - UV_EPSILON,
		50, 50, -50, 	0.5  - UV_EPSILON, 1    - UV_EPSILON,
		// -y
		50, -50, 50, 	0.5  - UV_EPSILON, 0.5  - UV_EPSILON,
		-50, -50, -50, 	0.25 + UV_EPSILON, 0.25 + UV_EPSILON,
		-50, -50, 50, 	0.25 + UV_EPSILON, 0.5  - UV_EPSILON,
		50, -50, 50, 	0.5  - UV_EPSILON, 0.5  - UV_EPSILON,
		50, -50, -50, 	0.5  - UV_EPSILON, 0.25 + UV_EPSILON,
		-50, -50, -50, 	0.25 + UV_EPSILON, 0.25 + UV_EPSILON
	};

	return mesh_builder((const float *) data, sizeof(float) * 5 * 36, 36, surface, MESH_SKY);
}

Mesh *make_sprite_mesh(const SDL_Surface *surface, float u_amt) {

	float w = u_amt;
	float h = u_amt * surface->h / surface->w * ASPECT;

	// sprite mesh is initialized with bottom left corner in center, and moved to screen bottom left corner by transformations
	const float data[] = {
		0, 0, 1,	0, 0,
		0, h, 1,	0, 1,
		w, h, 1,	1, 1,

		0, 0, 1,	0, 0,
		w, h, 1,	1, 1,
		w, 0, 1,	1, 0,
	};
	
	return mesh_builder((const float *) data, sizeof(float) * 5 * 6, 6, surface, MESH_UI);
}

static void mat4_mult(const GLfloat b[4][4], const GLfloat a[4][4], GLfloat out[4][4]) {

	// a (rightmost) is applied first, then b

	GLfloat matrix[4][4] = {
		{
			a[0][0] * b[0][0] + a[0][1] * b[1][0] + a[0][2] * b[2][0] + a[0][3] * b[3][0],
			a[0][0] * b[0][1] + a[0][1] * b[1][1] + a[0][2] * b[2][1] + a[0][3] * b[3][1],
			a[0][0] * b[0][2] + a[0][1] * b[1][2] + a[0][2] * b[2][2] + a[0][3] * b[3][2],
			a[0][0] * b[0][3] + a[0][1] * b[1][3] + a[0][2] * b[2][3] + a[0][3] * b[3][3],
		},
		{
			a[1][0] * b[0][0] + a[1][1] * b[1][0] + a[1][2] * b[2][0] + a[1][3] * b[3][0],
			a[1][0] * b[0][1] + a[1][1] * b[1][1] + a[1][2] * b[2][1] + a[1][3] * b[3][1],
			a[1][0] * b[0][2] + a[1][1] * b[1][2] + a[1][2] * b[2][2] + a[1][3] * b[3][2],
			a[1][0] * b[0][3] + a[1][1] * b[1][3] + a[1][2] * b[2][3] + a[1][3] * b[3][3],
		},
		{
			a[2][0] * b[0][0] + a[2][1] * b[1][0] + a[2][2] * b[2][0] + a[2][3] * b[3][0],
			a[2][0] * b[0][1] + a[2][1] * b[1][1] + a[2][2] * b[2][1] + a[2][3] * b[3][1],
			a[2][0] * b[0][2] + a[2][1] * b[1][2] + a[2][2] * b[2][2] + a[2][3] * b[3][2],
			a[2][0] * b[0][3] + a[2][1] * b[1][3] + a[2][2] * b[2][3] + a[2][3] * b[3][3],
		},
		{
			a[3][0] * b[0][0] + a[3][1] * b[1][0] + a[3][2] * b[2][0] + a[3][3] * b[3][0],
			a[3][0] * b[0][1] + a[3][1] * b[1][1] + a[3][2] * b[2][1] + a[3][3] * b[3][1],
			a[3][0] * b[0][2] + a[3][1] * b[1][2] + a[3][2] * b[2][2] + a[3][3] * b[3][2],
			a[3][0] * b[0][3] + a[3][1] * b[1][3] + a[3][2] * b[2][3] + a[3][3] * b[3][3],
		},
	};

	int x, y;

	for (x = 0; x < 4; x++) {
		for (y = 0; y < 4; y++) {
			out[x][y] = matrix[x][y];
		}
	}
}

static void generate_rotation_matrices(GLfloat pitch_matrix[4][4], float pitch, GLfloat yaw_matrix[4][4], float yaw) {

	pitch_matrix[0][0] = 1;
	pitch_matrix[0][1] = 0;
	pitch_matrix[0][2] = 0;
	pitch_matrix[0][3] = 0;

	pitch_matrix[1][0] = 0;
	pitch_matrix[1][1] = cos(pitch);
	pitch_matrix[1][2] = -sin(pitch);
	pitch_matrix[1][3] = 0;

	pitch_matrix[2][0] = 0;
	pitch_matrix[2][1] = sin(pitch);
	pitch_matrix[2][2] = cos(pitch);
	pitch_matrix[2][3] = 0;

	pitch_matrix[3][0] = 0;
	pitch_matrix[3][1] = 0;
	pitch_matrix[3][2] = 0;
	pitch_matrix[3][3] = 1;

	yaw_matrix[0][0] = cos(yaw);
	yaw_matrix[0][1] = 0;
	yaw_matrix[0][2] = sin(yaw);
	yaw_matrix[0][3] = 0;

	yaw_matrix[1][0] = 0;
	yaw_matrix[1][1] = 1;
	yaw_matrix[1][2] = 0;
	yaw_matrix[1][3] = 0;

	yaw_matrix[2][0] = -sin(yaw);
	yaw_matrix[2][1] = 0;
	yaw_matrix[2][2] = cos(yaw);
	yaw_matrix[2][3] = 0;

	yaw_matrix[3][0] = 0;
	yaw_matrix[3][1] = 0;
	yaw_matrix[3][2] = 0;
	yaw_matrix[3][3] = 1;
}

void draw_mesh(const Transform *camera, const Transform *mesh_transform, const Mesh *mesh) {

	#ifdef DEBUG_ERROR_REPORTING

	if (!mesh) {
		printf("Tried to draw a null mesh!\n");
		return;
	}
	
	#endif

	// shared buffers
	GLfloat pitch_matrix[4][4];
	GLfloat yaw_matrix[4][4];

	GLfloat position_matrix[4][4];

	// bind the mesh and its texture
	glBindVertexArray(mesh->vertex_array);
	glBindTexture(GL_TEXTURE_2D, mesh->texture);

	// do different stuff depending on mesh type (informing what shaders, matrices, etc to use)
	if (mesh->type == MESH_SHADED || mesh->type == MESH_UNSHADED) {

		// model matrix (converts from model space to world space)
		generate_rotation_matrices(
			pitch_matrix, mesh_transform->pitch,
			yaw_matrix, mesh_transform->yaw
		);

		GLfloat model_matrix[4][4];

		mat4_mult(yaw_matrix, pitch_matrix, model_matrix); // rotation

		model_matrix[3][0] = mesh_transform->x; // translation
		model_matrix[3][1] = mesh_transform->y;
		model_matrix[3][2] = mesh_transform->z;

		// view matrix (converts from world space to view space, aka accounts for camera transformations)
		// must apply translations before rotations this time, unlike model matrix!
		generate_rotation_matrices(
			pitch_matrix, -camera->pitch,
			yaw_matrix, -camera->yaw
		);

		GLfloat view_matrix[4][4] = {
			{1, 0, 0, 0},
			{0, 1, 0, 0},
			{0, 0, 1, 0},
			{-camera->x, -camera->y, -camera->z, 1}
		};

		mat4_mult(yaw_matrix, view_matrix, view_matrix);
		mat4_mult(pitch_matrix, view_matrix, view_matrix);

		// final position matrix (proj_matrix * view_matrix * model_matrix)
		mat4_mult(proj_matrix, view_matrix, position_matrix);
		mat4_mult(position_matrix, model_matrix, position_matrix);

		if (mesh->type == MESH_SHADED) {

			// normal matrix (applied to normals to account for model rotation)
			GLfloat normal_matrix[4][4];

			generate_rotation_matrices(
				pitch_matrix, -mesh_transform->pitch,
				yaw_matrix, -mesh_transform->yaw
			);

			mat4_mult(yaw_matrix, pitch_matrix, normal_matrix);

			// load the shader program and the uniforms we just calculated
			glUseProgram(sp_shaded);
			glUniformMatrix4fv(glGetUniformLocation(sp_shaded, "position_matrix"), 1, GL_FALSE, &position_matrix[0][0]);
			glUniformMatrix4fv(glGetUniformLocation(sp_shaded, "normal_matrix"), 1, GL_FALSE, &normal_matrix[0][0]);

		} else {

			// load the shader program and the uniforms we just calculated
			glUseProgram(sp_unshaded);
			glUniformMatrix4fv(glGetUniformLocation(sp_unshaded, "position_matrix"), 1, GL_FALSE, &position_matrix[0][0]);
		}

	} else if (mesh->type == MESH_SKY) {

		// view matrix (converts from world space to view space, aka accounts for camera transformations)
		// must apply translations before rotations this time, unlike model matrix!
		generate_rotation_matrices(
			pitch_matrix, -camera->pitch,
			yaw_matrix, -camera->yaw
		);

		mat4_mult(pitch_matrix, yaw_matrix, position_matrix);
		mat4_mult(proj_matrix, position_matrix, position_matrix);

		// load the shader program and the uniforms we just calculated
		glUseProgram(sp_unshaded);
		glUniformMatrix4fv(glGetUniformLocation(sp_unshaded, "position_matrix"), 1, GL_FALSE, &position_matrix[0][0]);

	} else if (mesh->type == MESH_UI) {

		memset(position_matrix, 0, sizeof(GLfloat) * 16);
		position_matrix[0][0] = 1;
		position_matrix[1][1] = 1;
		position_matrix[2][2] = 1;
		position_matrix[3][3] = 1;

		position_matrix[3][0] = mesh_transform->x; // translation (expects UV [-1,1]x[-1,1])
		position_matrix[3][1] = mesh_transform->y;

		// load the shader program and the uniforms we just calculated
		glUseProgram(sp_unshaded);
		glUniformMatrix4fv(glGetUniformLocation(sp_unshaded, "position_matrix"), 1, GL_FALSE, &position_matrix[0][0]);
	}

	// for sprites ONLY - disable depth buffer testing/writing and backface culling
	if (mesh->type == MESH_UI) {

		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);

	} else {

		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
	}

	// draw
	glDrawArrays(GL_TRIANGLES, 0, mesh->vertex_count);
}

void free_mesh(Mesh *mesh) {

	// OpenGL-compliant free
	glDeleteVertexArrays(1, &mesh->vertex_array);
	glDeleteTextures(1, &mesh->texture);

	free(mesh);
}

void initialize_shaders() {

	// shader programs
	sp_shaded = load_shader_program(
		"#version 150 core\n"
		"uniform mat4 position_matrix;"
		"uniform mat4 normal_matrix;"
		"in vec3 position;"
		"in vec3 normal;"
		"in vec2 UV;"
		"out vec3 normal_camera;"
		"out vec2 frag_UV;"
		"void main() {"
			"gl_Position = position_matrix * vec4(position.xyz, 1.0);" // get final position
			"normal_camera = (normal_matrix * vec4(normal, 1.0)).xyz;" // get final normal
			"frag_UV = UV;" // pass along UV
		"}",
		"#version 150 core\n"
		"uniform sampler2D tex;"
		"in vec3 normal_camera;"
		"in vec2 frag_UV;"
		"out vec4 outColor;"
		"void main() {"
			"float c = dot(normal_camera, vec3(0.7, 0.65, 0.3)) * 0.3 + 0.7;" // TODO use gl_Position.z to make further fragments darker
			"outColor = texture(tex, frag_UV) * vec4(c, c, c, 1.0);"
		"}"
	);

	sp_unshaded = load_shader_program(
		"#version 150 core\n"
		"uniform mat4 position_matrix;"
		"in vec3 position;"
		"in vec2 UV;"
		"out vec2 frag_UV;"
		"void main() {"
			"gl_Position = position_matrix * vec4(position.xyz, 1.0);" // get final position
			"frag_UV = UV;" // pass along UV
		"}",
		"#version 150 core\n"
		"uniform sampler2D tex;"
		"in vec2 frag_UV;"
		"out vec4 outColor;"
		"void main() {"
			"outColor = texture(tex, frag_UV);"
			"if (outColor == vec4(0, 0, 0, 1)) { discard; }" // texture clip transparency (discard any fully black pixels in unshaded)
		"}"
	);
}