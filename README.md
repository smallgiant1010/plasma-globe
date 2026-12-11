# Plasma Globe

An interactive plasma globe simulation built with C++ and OpenGL. This is an educational project focused on exploring real-time graphics programming, procedural generation, shaders, and GPU-based rendering techniques.

## Project Purpose

This project was created as an educational exploration of real-time computer graphics. It focuses on learning and applying OpenGL rendering techniques, GLSL shader programming, procedural generation, geometry shaders, procedural noise, HDR rendering, and post-processing effects.

## Technologies

- C++
- OpenGL 4.1
- GLSL
- GLFW
- GLAD
- GLM
- Dear ImGui
- CMake / Make

## Features

- Interactive plasma globe simulation
- Procedurally generated plasma filaments between the inner electrode and outer sphere
- Animated filament movement using wave functions and procedural noise
- Enhanced lightning filaments generated using a geometry shader
- Perlin noise for non-periodic filament animation
- HDR rendering and bloom for the electrical glow
- Configurable filament count and thickness
- ImGui performance and parameter monitoring

## Controls

| Key | Action |
|---|---|
| `W` | Move forward |
| `A` | Move left |
| `S` | Move backward |
| `D` | Move right |
| `K` | Lock/unlock the cursor |
| Hold `E` | Interact with the globe |

While holding `E`, enhanced filaments are generated and rendered around the globe.

## Rendering

The plasma filaments are procedurally generated between the inner electrode and outer sphere. Standard filaments use procedural animation, while enhanced filaments use a geometry shader to generate animated lightning-like ribbons from their endpoints.

Procedural noise is used to create less predictable filament movement than periodic wave functions. HDR rendering and bloom are used to produce the glowing appearance of the electrical discharges.

