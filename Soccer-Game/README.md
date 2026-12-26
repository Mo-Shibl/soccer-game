# 2D Soccer Game

## 1. Project overview

A two-player, turn-based "flick" football game written in C++ with OpenGL and
GLUT, as a Computer Graphics course project.

Two players share one mouse. On your turn you press one of your own discs,
drag backwards and release, like a slingshot. The disc slides across the pitch,
bounces off the walls and the other discs, and can push the blue ball into the
opponent's goal. The score continues accumulating; play does not end at a
particular score.

Everything is drawn in 2D with the fixed-function OpenGL calls and the GLUT
toolkit that were used in the course: `glBegin/glEnd`, `gluOrtho2D`, texture
mapping with `stb_image.h`, `glLightfv/glMaterialfv` lighting, double buffering
with `glutSwapBuffers`, and a `glutTimerFunc` game loop.

---

## 2. Requirements

| Item | What is needed |
|---|---|
| Compiler | Any C++ compiler (Visual Studio 2019/2022, g++ 7 or newer, clang++) |
| Language standard | C++98 or newer (the code uses no modern C++ features) |
| Graphics libraries | OpenGL, GLU, GLUT (or freeglut) |
| Image loader | `stb_image.h`, included in the project folder, no installation needed |
| Operating system | Windows (Visual Studio, as in the course labs), Linux or macOS |

Nothing else has to be installed. There is no game engine, no physics library
and no external dependency beyond OpenGL / GLU / GLUT.

> **Important:** this project was written in an environment that has **no
> OpenGL or GLUT headers or libraries**, so it could not be compiled, linked or
> run there. See section 10, *Known limitations*, for the exact status of the
> build and the testing.

---

## 3. Project structure

```
Soccer-Game/
├── main.cpp            GLUT window, callbacks, the game screen, mouse and
│                       keyboard input
├── soccer.cpp          game rules and physics: positions, shooting, collisions,
│                       goals and turns
├── render.cpp          everything that is drawn: pitch, circles, aim arrow,
│                       score bar
├── textures.cpp        loads the grass, flags and ball textures (stb_image)
├── lighting.cpp        the light source, the materials and the arrow pulse
├── stb_image.h         the image loader used in the texture lab
├── Flags/              flag1.png, flag2.png      (team disc textures)
├── Textures/           grass.png, ball.png       (pitch and ball textures)
└── README.md
```

The code is plain procedural C++. There are three small `struct`s (`Circle`,
`Game`, `Setup`) and no classes, inheritance or templates, so every file can be
explained line by line.

### Flags and textures

`Flags/flag1.png` and `Flags/flag2.png` are the team disc textures: Player 1
uses Egypt's flag and Player 2 uses Morocco's flag. The images are from
[Wikimedia Commons' Egypt flag](https://commons.wikimedia.org/wiki/File:Flag_of_Egypt.svg)
and [Morocco flag](https://commons.wikimedia.org/wiki/File:Flag_of_Morocco.svg)
files, both marked public domain there. Each flag is center-cropped and
uniformly scaled to a square texture, preserving its proportions on the round
discs. `Textures/grass.png` (256 x 256) is the pitch texture.

`Textures/ball.png` is a square soccer-ball pattern from [Soccer ball.svg by
Pumbaa80 on Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Soccer_ball.svg),
rasterized from the 960 x 960 preview and mapped to the ball without stretching.
The source is licensed under [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/);
this texture is shared under the same license.

---

## 4. How to build and run

The program loads its textures with **relative paths** (`Flags/flag1.png`,
`Textures/grass.png`), so it must be started from the `Soccer-Game` folder.

### Windows, Visual Studio (the environment used in the course)

1. Create an empty **Console Application** (or *Empty Project*) in Visual Studio.
2. Copy `main.cpp`, `soccer.cpp`, `render.cpp`, `textures.cpp`, `lighting.cpp`
   and `stb_image.h` into the project.
3. Copy the `Flags` and `Textures` folders into the project folder, the same
   folder that contains the `.vcxproj` file.
4. Make sure GLUT is installed the way the course material describes
   (`glut.h` in the `gl` include folder, `glut32.lib` in `lib`, `glut32.dll`
   next to the `.exe` or in `SysWOW64`).
5. Build and run (**Ctrl+F5**).

### Linux

```bash
sudo apt install freeglut3-dev libglu1-mesa-dev   # once
cd Soccer-Game
g++ -o soccer main.cpp soccer.cpp render.cpp textures.cpp lighting.cpp \
    -lGL -lGLU -lglut
./soccer
```

### macOS

The course labs use `#include <GLUT/glut.h>` on macOS. The sources here include
`<GL/glut.h>` (the Windows / Linux path). On macOS either install GLUT through
Homebrew (`brew install freeglut`) or change the three includes in
`main.cpp`, `render.cpp`, `textures.cpp` and `lighting.cpp` from
`<GL/glut.h>` to `<GLUT/glut.h>`, then build with:

```bash
g++ -o soccer main.cpp soccer.cpp render.cpp textures.cpp lighting.cpp \
    -framework OpenGL -framework GLUT
```

---

## 5. Controls

| Input | Where | What it does |
|---|---|---|
| Press on your own disc and drag | Game | Aims the shot; the lighting arrow shows direction and power |
| Release the mouse button | Game | Shoots the disc (a very short drag cancels the shot) |
| Esc | Anywhere | Closes the program |

---

## 6. Game rules

**Players and turn order.** Player 1 starts and attacks the right goal;
player 2 attacks the left goal. Each team starts with five discs in an
arrowhead formation aimed toward its attacking goal, with the tip closer to
the center and wider spacing behind it. On your turn you may flick **one of
your own discs, once**. The other player's discs cannot be picked up. The
current player's discs are marked with a yellow ring.

**Shooting.** Press on your disc and drag away from it. The arrow points from
the mouse back to the disc, which is the direction the disc will travel
(slingshot). The drag distance sets the power, up to a fixed maximum, and the
arrow grows with the power. Releasing the mouse launches the disc. If the drag
is shorter than `MIN_DRAG` (a simple click), the shot is cancelled and your
turn is not used.

**Waiting.** After a shot, the mouse is locked out until every disc and the
ball have stopped. Only then does the turn pass to the other player.

**Collisions.** Discs bounce off each other and off the ball, with momentum
transfer based on the collision angle: the ball is lighter than a disc, so it
is pushed further. Circles bounce off the pitch border with the angle of
reflection equal to the angle of incidence. The goal rectangles are part of the
playable area, so their back wall and side walls reflect circles as well, and
nothing ever leaves the field.

**Goals.** A goal is scored once the whole ball has crossed the goal line into
a goal rectangle. The goal counts for the player who attacks that goal, so
pushing the ball into your own goal gives the point to the opponent. A goal is
counted once per entry: the ball has to leave the goal before it can count
again. The ball remains in the goal for one second; then all discs and the ball
return to their starting positions.
If a player disc stops inside a goal, it is sent back toward the pitch in a
random direction so it cannot remain in the goal mouth.

**After a goal.** Play restarts with the player who conceded the goal taking
the next turn.

**Ongoing play.** Reaching 3 goals does not end the game. The score keeps
increasing, and play continues with the usual reset and turn change after each
goal.

---

## 7. Implementation overview

The program is one GLUT application with a single game screen. A new match
starts immediately when the program opens.

* `main.cpp` owns the GLUT window and callbacks. `display()` draws the game,
  `timer()` advances the physics, and `mouse()` / `motion()` / `keyboard()`
  translate input into calls to the game logic. Mouse positions in pixels are
  converted to world coordinates by `screenToWorld()`.
* `soccer.cpp` is the game itself and contains no drawing code. A `Game` holds
  10 discs plus the ball as `Circle` structures (position, velocity, radius,
  mass, owner), the score, whose turn it is, and the current drag.
  `updatePhysics()` is called once per fixed step and does, in order: move every
  circle, resolve disc-disc and disc-ball collisions, keep everyone inside the
  field, check for a goal, reset after a goal, clear stationary discs from the
  goals, and hand the turn over when everything has stopped.
* `render.cpp` only draws. The world is 20 x 12 units with the goals attached to
  the short edges; `setWorldView()` builds an orthographic projection with
  `gluOrtho2D` that keeps the pitch's aspect ratio whatever the window size, and
  remembers the visible rectangle so mouse coordinates can be mapped back.
  Discs are triangle fans with texture coordinates and per-vertex normals, so
  the flat circle is shaded like a small sphere.
* `textures.cpp` loads the two team flags, the grass and the soccer-ball texture
  once at start-up and returns their OpenGL texture IDs. If a file is missing it
  prints a message and returns texture 0, and the game still runs.
* `lighting.cpp` sets up the single light (`glLightfv`) and the two materials
  (`glMaterialfv`): white for the flag discs, so the texture keeps its colours,
  and white for the textured ball. Lighting is switched on only while circles
  are drawn, so the score text keeps its flat colour.

**Timing.** The physics uses a fixed time step of 0.01 s (`FIXED_STEP`) that is
advanced by the `glutTimerFunc` callback every 10 ms, independent of how often
the window is redrawn, so the behaviour does not depend on the frame rate. The
maximum speed is 18 units/s, which moves a circle at most 0.18 units per step,
less than the smallest sum of two radii (0.45 + 0.70), so a fast circle cannot
tunnel through another circle, and the borders are handled by clamping the
position, so nothing can pass through them either.

**Where the constants live.** Every tunable number (pitch size, radii, masses,
friction, bounce factors, maximum speed, stop threshold, drag limits and timer
period) is named directly in the source files.

---

## 8. Course content compliance

The implementation was written after reading every file of the course folder
(Lab 2 to Lab 7 and Sections 1, 3, 4, 5). Everything below comes from those
files.

| Technique used | Where it comes from |
|---|---|
| GLUT window, display callback, event loop (`glutInit`, `glutInitDisplayMode`, `glutCreateWindow`, `glutDisplayFunc`, `glutMainLoop`) | Lab 2, Lab 4, Section 1 |
| `glClear`, `glClearColor` with RGBA | Lab 2, Section 3 |
| Immediate-mode drawing: `glBegin/glEnd` with `GL_QUADS`, `GL_TRIANGLES`, `GL_LINE_LOOP`, `GL_LINES`, `GL_TRIANGLE_FAN` | Lab 2, Lab 3, Lab 4 |
| `glColor3f`, `glShadeModel(GL_SMOOTH)` | Lab 3, Section 3 |
| Circle drawn as a `GL_TRIANGLE_FAN` from `cos`/`sin` of an angle | Lab 4 (`draw()`) |
| Animation by redrawing, `glutTimerFunc`, `glutPostRedisplay`, `glutSwapBuffers`, double buffering | Lab 4, Lab 5, Section 3 |
| Reshape callback, `glViewport`, projection reset, `gluOrtho2D`, keeping the aspect ratio | Lab 4 (`resize()`), Section 5 |
| Mouse and keyboard callbacks (`glutMouseFunc`, `glutMotionFunc`, `glutKeyboardFunc`), `GLUT_LEFT_BUTTON`, `GLUT_DOWN/UP` | Lab 4, Lab 6, Section 4 |
| Texture loading with `stb_image.h`, `glGenTextures`, `glBindTexture`, `glTexImage2D`, `glTexParameteri` (wrap + filter), `glTexCoord2f` on `GL_QUADS` | Lab 7 (`texture.cpp`), Section 5 |
| Lighting: `glLightfv` for ambient/diffuse/specular/position, `glMaterialfv` for ambient/diffuse/specular/shininess, `glEnable(GL_LIGHTING)`, `glEnable(GL_LIGHT0)` | Lab 6, Section 5 |
| Collision by comparing the distance between two circles with the sum of their radii | Lab 7 (`collision.cpp`), Section 5 |

**Requirement coverage**

| Requirement group | Status |
|---|---|
| Textures FR-T1 … FR-T7 (flags on discs, clipping to the circle, grass pitch, textured soccer ball, textures loaded from files) | Fully covered |
| Lighting FR-L1 … FR-L5 (light on top of the texture, one light direction, pulsing arrow, arrow follows the mouse, arrow length = power) | Partially covered, the lighting calls are course material; the per-vertex normal that makes a flat fan look round is not shown in the course (see section 9) |
| Collision FR-C1 … FR-C6 (bounce, separation, walls, goal walls, configurable physics, stop threshold) | Partially covered, the circle distance test is course material; the angle-based momentum exchange is not (see section 9) |
| Goal restart | All discs and the ball reset after scoring; the player scored against takes the next turn |
| Game rules FR-G1 … FR-G13 (turns, drag shooting, cancel, scoring, own goal, once per entry) | Partially covered by design: the game does not end at 3 goals |
| Player info and score FR-S1 … FR-S5 (names, score bar, highlight, live update) | Partially covered, drawing text is not in the course (see section 9) |
| User interface FR-8.2 (game screen) | Partially covered, drawing text is not in the course (see section 9) |
| Result screen FR-8.3 (game-over screen and rematch) | Not implemented by design; play continues after every goal |
| NFR-1 … NFR-5 (performance, aspect ratio, mouse input, fixed step, visual consistency) | Fully covered |

---

## 9. External techniques (if any)

Two techniques are used that are **not** in the course material. Both are
marked in the source with a `[NOT COVERED IN COURSE]` comment.

### 9.1 GLUT bitmap fonts

* **Exact technique:** `glutBitmapCharacter()` and `glutBitmapWidth()` with
  `GLUT_BITMAP_HELVETICA_18`, after `glRasterPos2f()`.
* **Where:** `render.cpp`, functions `drawText()` and `textWidth()`.
* **Why it was necessary:** the course never draws text, but the requirements
  ask for player names, the score bar and button labels (FR-S1, FR-S2, FR-8).
  GLUT is already the window toolkit of the course, so this adds no new library
  and no new dependency.
* **How it works:** `glRasterPos2f` places the current raster position in the
  scene; `glutBitmapCharacter` then draws one character of a built-in bitmap
  font at that position, in the current colour, and moves the raster position to
  the right. `glutBitmapWidth` returns the pixel width of a character, which is
  used to centre text and to right-align a player name next to the score.

### 9.2 Elastic collision impulse

* **Exact technique:** the impulse formula for two circles of different mass,
  `j = -(1 + e) * vn / (1/m1 + 1/m2)`, applied along the line between the
  centres.
* **Where:** `soccer.cpp`, function `collideTwoCircles()`.
* **Why it was necessary:** the collision lab only detects that two spheres
  touch and reverses a direction flag. FR-C1 asks for "direction and momentum
  transfer based on the collision angle" and FR-C5 for a lighter ball, which a
  flag flip cannot do. The distance test itself is still the lab's technique.
* **How it works:** `vn` is the relative velocity of the two circles along the
  line joining their centres (the collision normal). If it is positive they are
  already moving apart and nothing happens. Otherwise the impulse `j` is applied
  in opposite directions to the two circles, divided by their masses, so the
  total momentum is preserved and the energy loss is controlled by the bounce
  factor `e` (`DISC_BOUNCE`). The two circles are also pushed apart by their
  overlap first, so they can never stay stuck inside each other (FR-C2).
* **Learning resource:** any introductory physics or game-physics text on
  elastic collisions between circles, for example the "Collision detection"
  chapter of *Learn OpenGL* (listed in the links at the end of Section 5 of the
  course material).

### 9.3 Per-vertex normals for the 2D circles

* **Exact technique:** `glNormal3f()` before each vertex of the circle, with
  `glEnable(GL_NORMALIZE)`.
* **Where:** `render.cpp`, functions `drawDisc()` and `drawBall()`; the
  `GL_NORMALIZE` state is switched on in `lighting.cpp`, `setupLighting()`.
* **Why it was necessary:** the lighting lab lights a 3D solid
  (`glutSolidSphere`), which brings its own normals. A flat 2D triangle fan has
  none, and OpenGL lighting needs a normal to know how the surface faces the
  light. Without it every circle would be lit as if it were facing the camera
  flat, and FR-L1's spherical look would be lost.
* **How it works:** the centre of the fan gets the normal `(0, 0, 1)` (straight
  out of the screen) and every point on the edge gets `(cos a, sin a, 1)`. With
  `GL_NORMALIZE` on, OpenGL scales each normal to unit length before the lighting
  calculation, so the middle of the circle is fully lit and the rim is turned
  away from the light. Together with `GL_SMOOTH` shading and the white material
  this gives the soft highlight and the darker edge.

---

## 10. Known limitations

**Build and testing status, please read.** The project was written on a
machine that has **no OpenGL or GLUT headers and libraries**, so the real
program could not be built with the real GLUT and no window could be opened.
Here is exactly what was done instead.

*Compilation.* Every source file compiles on its own with
`g++ -std=c++11 -Wall -Wextra` against a small declaration-only GLUT header
that has the same prototypes as the real one. The project's own code produces
no errors and no warnings (the only warning left comes from inside
`stb_image.h`, which is third-party).

*Linking.* The whole program was linked against a no-op stub of the GL and GLUT
functions, which proves that every project symbol is defined exactly once and
that all headers and sources agree with each other. This step found one real
bug during development (a constant in a header that was defined in every object
file), which is fixed. It does not prove anything about real GLUT behaviour.

*Game logic.* `soccer.cpp` uses no OpenGL at all, so it was compiled together
with a temporary test program and run for real. 18 checks passed, covering: the
starting layout, ball on the centre spot, discs on their own halves, picking up
your own disc, refusing the opponent's disc, the slingshot direction, the
cancelled short drag, the turn passing after the shot, a goal in each goal, an
own goal counting for the opponent, the turn going to the player who conceded,
the ball being kicked out of a goal, continuing play past 3 goals, 400 random
shots with no circle ever leaving the field, and colliding circles never
staying stuck.

*Layout.* The projection numbers and score bar were checked numerically for
1000x700, 800x800 and 1400x600 windows, so every element stays inside the
visible area.

*Not tested.* Nothing that needs a window—the actual rendering, textures,
lighting and score bar—has been seen running. Treat the first real build as the
first test of the graphics side. If something does not compile on your
machine, the most likely causes are the GLUT installation and the
`<GL/glut.h>` include path (see section 4).

**Other limitations**

* Touch input is not implemented; the mouse is required (it was optional in the
  requirements).
* Team names are fixed to Player 1 and Player 2.
* The font is GLUT's built-in Helvetica bitmap font; there is no custom or
  scalable text.
* Out of scope, as in the requirements: sound, pause menu, goal celebration,
  turn timer, goalkeeper, saving a match, online play.
