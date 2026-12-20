We're gonna reference the internal format of [WAD files](https://zdoom.org/wiki/WAD) since they're smart though we're not gonna have compatibility with them

I'm probably gonna do tile-based level geometry since it doesn't sound like hell. procedural with varying height tho!

Doom clone written in C + OpenGL. Making new levels should be easy, I care less about adding custom weapons/guns/whatever.

TODO mouse input for camera control

TODO maps made out of brushes (as opposed to meshes) for simpler collision generation

## Installation

This project depends on SDL2, SDL2 Image, and GLEW. Your system also needs to support OpenGL 3.2.

Install those on **Ubuntu/Debian** with:

```
sudo apt install libsdl2-dev
sudo apt install libsdl2-image-dev
sudo apt install libglew-dev
```

Install those on **Mac** with:

```
brew install sdl2
brew install sdl2_image
brew install glew
```

Then, clone and run the project:

```
git clone https://github.com/dairycultist/boobcraft/
cd boobcraft
make run
```

## References

[Miku model used for testing](https://sketchfab.com/3d-models/hatsune-miku-low-poly-6668784e9dfa46ba92bc28f85d8154e5)

[Skybox texture](https://opengameart.org/content/sky-box-sunny-day)
