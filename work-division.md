# Work Division: Maze Runner

There are two of us on this project, Ammar and me (Saifullah). We split the work by files so
we never edited the same code at the same time. I took everything that works on the maze grid
itself: building the maze and finding paths through it. Ammar took everything the player
touches: the quadtree, collisions and the items. We built the GUI and wrote the report together.

| Member | Reg no. | Part | Files |
|---|---|---|---|
| Saifullah Waseem | | Union-Find + maze generation, A* + monster AI + hint, tests | `unionfind.h/.cpp`, `maze.h/.cpp`, `astar.h/.cpp`, `tests.cpp`, monster loop + hint in `main.cpp` |
| Ammar Alam | | Quadtree + collisions + items | `quadtree.h/.cpp`, collision part + `setupObjects()` in `main.cpp` |
| Both | | GUI, menus, side panel, algorithm view, report | rest of `main.cpp`, report |

---

## Building and running

1. Install MSYS2 from https://www.msys2.org, open the **MSYS2 UCRT64** terminal and run:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
   ```
2. Add `C:\msys64\ucrt64\bin` to the Windows PATH.
3. Clone and build:
   ```
   git clone https://github.com/sa1ffffff/maze-runner.git
   cd maze-runner
   .\build.bat
   .\MazeRunner.exe
   .\tests.exe
   ```
4. Press **TAB** in the game to see all three structures working.

**How we worked:** we pulled before starting, worked only on our own files, then committed
and pushed. If one of us needed to change the other's file, we told each other first.

---

## My part (Saifullah): maze generation, A* and tests

**Files:** `unionfind.h`, `unionfind.cpp`, `maze.h`, `maze.cpp`, `astar.h`, `astar.cpp`,
`tests.cpp`, and in `main.cpp` the monster loop and the hint (H key) inside `updatePlaying()`.

Both halves of my part sit on the same grid. A* walks the maze that Kruskal builds, using
`Maze::canMove` and the same cell numbering (`id = y * w + x`).

### Part A: Union-Find and maze generation

Every level gets a brand new random maze. I build it with **randomized Kruskal's algorithm**,
and Union-Find is the data structure that makes it work.

1. All walls start up, and every cell is its own set (`uf.init(w*h)`).
2. I put every inner wall in a list (`walls`) and shuffle it with Fisher-Yates in `Maze::create`.
3. `Maze::step()` takes the next wall:
   - if the cells on both sides are in **different** sets, I remove the wall and `unite` the sets
   - if they are already in the **same** set, I keep the wall, because removing it would make a loop
4. I stop when only 1 set is left. At that point the maze is a spanning tree: every cell can be
   reached and there are no loops.
5. `addLoops()` then opens a few extra walls (cells / 12) on purpose, so the player has room to
   run around a monster instead of getting trapped in a dead end.

**Key functions**
- `UnionFind::find(x)`: returns the root of x's set, with **path compression** (every node on
  the way ends up pointing straight at the root).
- `UnionFind::unite(a, b)`: **union by rank** (the shorter tree goes under the taller one).
  It returns `false` if a and b were already in the same set, and that is how Kruskal detects a loop.
- `Maze::step()`: handles one wall per call, so `main.cpp` can animate the build.
- `Maze::canMove(x, y, dir)`: used by the player, the monsters and A*.

**Why it is correct and fast**
- The maze has no loops because a wall is only removed when it joins two different sets.
- Every cell is reachable because the build only stops when everything is one set.
- Exactly cells − 1 walls get removed, which is the number of edges in a spanning tree.
- Once 1 set is left, every remaining wall would be rejected, so I skip them.
- Each Union-Find operation is amortized O(α(n)) (inverse Ackermann, at most 4 in practice)
  thanks to path compression and union by rank. Without them, `find` can be O(n).

**How I show it works**
- In the game, with TAB on, the cell colours are the sets while the maze is built. A green flash
  means a wall was removed, and a red flash means it was rejected.
- In `tests.exe`, the "Maze (Kruskal)" section checks for cells − 1 openings and that BFS reaches
  every cell.

### Part B: A* search, monster AI and hint

Monsters chase the player along the **shortest path**. I use A* on the maze grid, where cells
are nodes and open walls are edges of cost 1.

1. `f = g + h`, where g is the number of steps from the start and h is the **Manhattan distance**
   to the goal.
2. The open list is a min-heap: a `priority_queue<pair<int,int>, ..., greater<...>>` of (f, cell).
3. I pop the cell with the lowest f. If it is already closed, it is an old copy in the heap and I
   skip it (lazy deletion). Otherwise I close it, and stop if it is the goal.
4. For each neighbour I can move to (`maze.canMove`), if the new g is better, I update g and the
   parent, then push it.
5. I rebuild the path by following `parent` back from the goal, then reverse it.

**Monster AI:** every time a monster reaches a cell, it runs A* to the player's cell and walks to
`path[1]`. Monsters wait 2.5 s at the start of a level (`graceTimer`) and stop while frozen.

**Hint:** pressing H costs 20 points and draws the A* path to the nearest key, or to the exit once
all the keys are collected.

**Why it is correct and fast**
- The path is always the shortest, because Manhattan distance never overestimates on a 4-way
  grid (the heuristic is admissible and consistent).
- BFS, Dijkstra and A* all find the shortest path here, but A* expands fewer cells because h pulls
  it toward the goal (in the tests, 9–192 cells expanded on a 450-cell maze).
- Worst case is O(E log V) because of the heap. In the game it only expands tens of cells.
- I re-run A* at every cell because the player keeps moving, so the old path goes stale.
- `state` (0/1/2) means not seen / open / closed. The TAB view draws it.
- A* needs `addLoops()` to have anything to choose between: in a perfect maze there is only one
  route.

**How I show it works**
- In the game, with TAB on, blue is the open list, orange is the closed list and the red line is
  each monster's path. The side panel shows cells expanded and path length.
- In `tests.exe`, the "A*" section checks that the A* path length equals the BFS shortest distance.

### Tests (`tests.cpp`)

I wrote 25 test cases, each comparing our code against something simple that is known to be right:
- Union-Find basics (5)
- Maze: cells − 1 openings and every cell reachable by BFS, on 5 random mazes (10)
- A*: path length equals the BFS shortest distance, on 5 random mazes with loops (5)
- Quadtree: query result equals brute force, on 5 random sets of objects (5), which covers Ammar's part

Running `tests.exe` prints `25 passed, 0 failed`.

---

## Ammar's part: Quadtree and collisions

**Files:** `quadtree.h`, `quadtree.cpp`, and in `main.cpp` the collision part of
`updatePlaying()` (the block starting `// ---- collisions with the quadtree`) plus
`setupObjects()` (where items are placed).

The game has to know when the player touches a coin, key, trap, snowflake or monster. Checking
every object every frame is O(n). The **Quadtree** splits the map into boxes so only the objects
near the player get checked.

1. The root box is the whole maze area.
2. `insert`: a box holds up to `QT_CAPACITY = 4` objects. When a 5th comes in, it `subdivide`s
   into 4 children (NW, NE, SW, SE) and pushes its objects down. The maximum depth is
   `QT_MAX_DEPTH = 6`, so it can't split forever.
3. Every frame, `main.cpp` deletes the old tree and builds a new one with all living items and
   monsters. Monsters move, so rebuilding is simpler than moving them inside the tree.
4. `query(range)` skips any box that doesn't overlap the player's search square (2 cells wide),
   and only checks objects inside boxes that do.
5. The few objects found get an exact circle-distance check, then the game reacts
   (coin +10, key +50, trap −1 life, snowflake freezes the monsters, monster −1 life and reset).

**Key functions**
- `QuadTree::insert(GameObject*)`, `subdivide()`, `query(range, found, checks)`
- `countNodes()` and `draw()`: used for the side panel and the TAB view.
- `checks` counts how many objects were looked at, so the panel can show
  "checks: 3 (brute force: 74)".

**Why it is correct and fast**
- A query costs about O(log n + k) instead of O(n) for a plain array.
- Capacity 4 keeps boxes small, so there are fewer checks. The depth limit stops endless
  splitting when several objects sit on the same spot.
- Rebuilding about 100 objects every frame is cheap (O(n log n)).
- A point exactly on a box edge stays in the parent box (the fallback in `insert`).

**How it is shown**
- In the game, with TAB on, green boxes are quadtree nodes and the yellow square is the player's
  search area. The side panel compares checks with brute force.
- In `tests.exe`, the "Quadtree" section uses 200–1000 random objects, and the query result must
  equal brute force.

---

## Shared: main.cpp

- **States:** `MENU → BUILDING → PLAYING ⇄ PAUSED → LEVEL_DONE → BUILDING ...`, `GAME_OVER → MENU`
- **Each frame in PLAYING** (`updatePlaying`): player input → hint → monsters (A*) →
  rebuild quadtree + collisions → exit check.
- **Drawing:** `drawGameScene()` (maze, items, monsters, player, TAB overlays),
  `drawPanel()` (side panel stats), `drawMenu()`, `drawHowTo()`, `drawCenterBox()` (pause, level done, game over).
- **Level scaling** (`startLevel`): maze 13×9 up to 41×29, keys 1→4, monsters 1→4,
  monster speed 3.0→4.4 cells/s (the player moves at 5).

## Still to do
- [ ] Fill in our reg nos. here and make sure the report (section 8) lists only the two of us
- [ ] Both of us: play through at least level 3 on the final build
- [ ] Add a line to the report saying where we took help, as the assignment asks
