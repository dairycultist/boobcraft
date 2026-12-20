/**
 * Main initializes the SDL context
 */

#include <stdlib.h>
#include <string.h>

#include "level.h"
#include "res.h"

// static uint rng_state = 1; // uint32_t? time(NULL)?

// // stole this from nash so I don't have to use rand(). it's deterministic!
// uint random_uint(uint bound) {
	
//     rng_state ^= rng_state << 13;
//     rng_state ^= rng_state >> 17;
//     rng_state ^= rng_state << 5;
//     return rng_state % bound;
// }

int main() {

	printf("Starting game\n");

	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		fprintf(stderr, "Could not initialize SDL: %s\n", SDL_GetError());
		return 1;
	}

	// init OpenGL
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

	// create the window
	SDL_Window *window = SDL_CreateWindow("Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 600 * ASPECT, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

	if (!window) {
		fprintf(stderr, "Could not create window: %s\n", SDL_GetError());
		return 1;
    }

	SDL_GLContext context = SDL_GL_CreateContext(window);

	glewExperimental = GL_TRUE;
	glewInit();

	SDL_SetRelativeMouseMode(SDL_TRUE); // lock mouse

	initialize_shaders();
	glFrontFace(GL_CCW);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	
	load_resources();

	// logical start
	load_level();

	// process events until window is closed
	SDL_Event event;
	ubyte_t running = 1;
	ubyte_t use_original_res = 1;

	ubyte_t up       = 0;
	ubyte_t down     = 0;
	ubyte_t left     = 0;
	ubyte_t right    = 0;
	ubyte_t action_1 = 0;
	ubyte_t action_2 = 0;
	int turn_x = 0;
	int turn_y = 0;

	while (running) {

		turn_x = 0;
		turn_y = 0;

		while (SDL_PollEvent(&event)) {

			if (event.type == SDL_QUIT) {

				running = 0;

			} else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_RESIZED) {

				int window_w, window_h, window_x, window_y;

				if (ASPECT > event.window.data1 / (float) event.window.data2) {

					window_w = event.window.data1;
					window_h = event.window.data1 / ASPECT;

					window_x = 0;
					window_y = (event.window.data2 - window_h) / 2;

				} else {

					window_w = event.window.data2 * ASPECT;
					window_h = event.window.data2;

					window_x = (event.window.data1 - window_w) / 2;
					window_y = 0;
				}

				glViewport(window_x, window_y, window_w, window_h);
			
			} else if (event.type == SDL_MOUSEMOTION) {

				turn_x = event.motion.xrel;
				turn_y = event.motion.yrel;

			} else if (event.type == SDL_KEYDOWN && event.key.repeat == 0 && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {

				SDL_SetRelativeMouseMode(!SDL_GetRelativeMouseMode());

			} else if (SDL_GetRelativeMouseMode()) {

				if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {

					if (event.key.keysym.scancode == SDL_SCANCODE_LEFT) {
						left = 1;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_RIGHT) {
						right = 1;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_UP) {
						up = 1;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_DOWN) {
						down = 1;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_Z) {
						action_1 = 1;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_X) {
						action_2 = 1;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_O) {
						use_original_res = !use_original_res;
					}
				}

				else if (event.type == SDL_KEYUP) {

					if (event.key.keysym.scancode == SDL_SCANCODE_LEFT) {
						left = 0;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_RIGHT) {
						right = 0;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_UP) {
						up = 0;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_DOWN) {
						down = 0;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_Z) {
						action_1 = 0;
					} else if (event.key.keysym.scancode == SDL_SCANCODE_X) {
						action_2 = 0;
					}
				}
			}
		}

		process_level(up, down, left, right, action_1, action_2, turn_x, turn_y, !SDL_GetRelativeMouseMode());

		SDL_GL_SwapWindow(window);
		SDL_Delay(1000 / 30);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	// free everything
	unload_resources();

	SDL_DestroyWindow(window);
	SDL_GL_DeleteContext(context);
	SDL_Quit();

	return 0;
}