# Doll's Secret Tea Party - OpenGL Project

A 2D animated story project developed using C++ and OpenGL/GLUT for the Computer Graphics course.

## Project Idea

The project presents a short animated story about a girl named Lily and her dolls during a tea party. The story is divided into multiple scenes where the dolls come to life after Lily leaves the room.

## Features

- 2D animated story with six scenes
- Scene navigation using keyboard controls
- Textured background and character images
- Basic shapes such as a table, cups, and biscuits
- Transformations including translation, rotation, and scaling
- Simple animation using timer-based movement
- Dialogue bubbles and narration text

## Technologies Used

- C++
- OpenGL
- GLUT / FreeGLUT
- BMP Textures

## Controls

| Key | Function |
|---|---|
| N | Next scene |
| P | Previous scene |
| R | Reset scene and transformations |
| G | Move Lily |
| Arrow Keys | Move dolls |
| + / - | Scale objects |
| L | Rotate clockwise |
| Z | Rotate counter-clockwise |
| ESC | Exit |

## Project Files

- `main.cpp` - Main source code
room.bmp - Room background texture
character_1.bmp, character_2.bmp - Doll character textures - 
- `Project-Dolls-Secret-Tea-Party.pdf` - Project report

## My Contribution

I worked on user interaction and scene transitions, including keyboard controls for moving between scenes, resetting the animation, and controlling movement.

## How to Run

Compile and run the project using a C++ compiler with OpenGL and GLUT/FreeGLUT installed.

Example on macOS with GLUT support:

```bash
g++ main.cpp -framework OpenGL -framework GLUT -o tea_party
./tea_party
```

Make sure the BMP texture files are in the same folder as `main.cpp`.
