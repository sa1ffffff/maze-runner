# Maze Runner (DSA Semester Project)

A maze escape game in C++ with raylib. Every level is a new random maze. Collect the keys and
reach the EXIT while monsters hunt you down. Press **TAB** in the game to see the algorithms working.

## Data structures and algorithm (beyond the course)

| Part | Used for | Why it fits | Cost |
|---|---|---|---|
| **Union-Find** (path compression + union by rank) | building the maze with randomized Kruskal | a wall is removed only if the two cells are in different sets, so the maze has no loops and every cell is reachable | almost O(1) per wall |
| **Quadtree** (capacity 4, max depth 6) | collisions between player and coins / keys / traps / monsters | only objects in boxes near the player are checked, not all of them | ~O(log n + k) per query vs O(n) |
| **A\* search** (Manhattan heuristic, min-heap) | monsters chasing the player, hint path | finds the shortest path but looks at far fewer cells than BFS/Dijkstra | O(E log V) worst case |

Files:
- `unionfind.h/.cpp`: Union-Find
- `maze.h/.cpp`: maze grid + Kruskal (one step at a time so it can be animated)
- `quadtree.h/.cpp`: Quadtree
- `astar.h/.cpp`: A* search
- `main.cpp`: game, screens, drawing, algorithm view
- `tests.cpp`: test cases

## Input / output
- Input: keyboard (arrows / WASD, H hint, TAB algorithm view, P pause, SPACE skip build).
- Output: the game window plus the side panel with live numbers (sets left, quadtree checks vs
  brute force, A* cells expanded). Console logs each level. High score saved in `highscore.txt`.
- No data files needed: every maze is generated.

## Build (Windows, MSYS2 UCRT64)
```
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
build.bat
```
Then run `MazeRunner.exe`. Keep the 3 DLLs (`libraylib.dll`, `glfw3.dll`, `libwinpthread-1.dll`)
next to the exe so it also runs on PCs without MSYS2.

## How we show it works
`tests.exe` runs 25 test cases:
- Union-Find: unions, same-set checks, set count.
- Maze: 5 random mazes each have exactly cells-1 openings (a tree, so no loops) and every cell is reachable (BFS).
- A*: path length equals the BFS shortest path on 5 random mazes with loops.
- Quadtree: query result equals brute force for up to 1000 random objects, with far fewer checks
  (for example 11 checks instead of 922).

In the game, the TAB view shows each one live: set colours while the maze is built
(green = wall removed, red = rejected because it would make a loop), the A* open/closed lists and
path, and the quadtree boxes with the player's search area.

## Speed
- Mazes go up to 41x29 (1189 cells). A* runs every time a monster reaches a cell and expands
  only tens of cells, so it is instant.
- The quadtree is rebuilt every frame (monsters move) and is still tiny next to drawing the frame.
- Runs at 60 FPS with vsync.
