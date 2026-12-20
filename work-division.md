# Work Division: Maze Runner

Each member owns whole files, so we don't edit the same code at the same time.
Put your name and reg no. in the table, read **your** section, and make sure you can explain
your part in the viva without looking at the code.

| Member | Reg no. | Part | Files |
|---|---|---|---|
| Saifullah Waseem | | Union-Find + maze generation, A* + monster AI + hint, tests | `unionfind.h/.cpp`, `maze.h/.cpp`, `astar.h/.cpp`, `tests.cpp`, monster loop + hint in `main.cpp` |
| Ammar Alam | | Quadtree + collisions + items | `quadtree.h/.cpp`, collision part + `setupObjects()` in `main.cpp` |
| Both | | GUI, menus, side panel, algorithm view, report | rest of `main.cpp`, report |

Saifullah's parts both work on the maze grid (A* walks the maze that Kruskal builds, using
`Maze::canMove` and the same cell ids). Ammar's part is everything the player touches.

---

## Getting started (everyone)

1. Install MSYS2 from https://www.msys2.org, open the **MSYS2 UCRT64** terminal and run:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
   ```
2. Add `C:\msys64\ucrt64\bin` to your Windows PATH.
3. Clone and build:
   ```
   git clone https://github.com/sa1ffffff/maze-runner.git
   cd maze-runner
   .\build.bat
   .\MazeRunner.exe
   .\tests.exe
   ```
4. Press **TAB** in the game to see all three structures working.

**Git rules:** `git pull` before you start, work on your own files, then commit and push.
If you must change someone else's file, tell them first.

---

## Member 1 (Saifullah Waseem): maze generation, A* and tests

**Files:** `unionfind.h`, `unionfind.cpp`, `maze.h`, `maze.cpp`, `astar.h`, `astar.cpp`,
`tests.cpp`, and in `main.cpp` the monster loop and the hint (H key) inside `updatePlaying()`.

## Part A: Union-Find and maze generation

### What it does
Every level gets a brand new random maze built with **randomized Kruskal's algorithm**, and
Union-Find is the data structure that makes it work.

1. All walls start up. Every cell is its own set (`uf.init(w*h)`).
2. All inner walls go in a list (`walls`), shuffled with Fisher-Yates in `Maze::create`.
3. `Maze::step()` takes the next wall:
   - cells on both sides in **different** sets → remove the wall, `unite` the sets
   - cells already in the **same** set → keep the wall (removing it would make a loop)
4. Stop when only 1 set is left: the maze is a spanning tree, so every cell can be reached and
   there are no loops.
5. `addLoops()` then opens a few extra walls (cells / 12) on purpose so the player can run
   around the monster.

### Key functions
- `UnionFind::find(x)`: returns the set's root, with **path compression** (every node on the
  way points straight at the root afterwards).
- `UnionFind::unite(a, b)`: **union by rank** (the shorter tree goes under the taller one).
  Returns `false` if a and b were already in the same set.
- `Maze::step()`: one wall per call, so `main.cpp` can animate the build.
- `Maze::canMove(x, y, dir)`: used by the player, the monsters and A*.

### Be ready to explain
- Why can't the maze have loops? (Kruskal only joins different sets, so it builds a tree.)
- Why is every cell reachable? (It stops at 1 set, which means everything is connected.)
- Complexity: O(α(n)) per operation (inverse Ackermann, ≤ 4 in practice) thanks to path
  compression + union by rank. Without them, find can be O(n).
- How many walls end up removed? Exactly cells − 1 (the edges of a spanning tree).
- Why stop early? Once 1 set is left, every remaining wall would be rejected anyway.

### How to show it works
- Game: TAB on, start a level. The colours are sets; green flash = removed, red flash = rejected.
- `tests.exe`, "Maze (Kruskal)" section: checks cells − 1 openings + all cells reachable by BFS.

## Part B: A* search, monster AI, hint

### What it does
Monsters chase the player along the **shortest path**, using A* on the maze grid
(cells = nodes, open walls = edges of cost 1).

1. `f = g + h`: g = steps from the start, h = **Manhattan distance** to the goal.
2. The open list is a min-heap: `priority_queue<pair<int,int>, ..., greater<...>>` of (f, cell).
3. Pop the lowest f. If it's already closed, skip it (an old copy in the heap = lazy deletion).
   Otherwise close it, and stop if it's the goal.
4. For each neighbour you can move to (`maze.canMove`), if the new g is better, update g and
   the parent, then push it.
5. Rebuild the path by following `parent` back from the goal, then reverse it.

**Monster AI:** every time a monster reaches a cell, it runs A* to the player's cell and walks to
`path[1]`. Monsters wait 2.5 s at the start of a level (`graceTimer`) and stop while frozen.
**Hint:** H costs 20 points and draws the A* path to the nearest key (or to the exit once you
have all the keys).

### Be ready to explain
- Why is the path always the shortest? Manhattan distance never overestimates on a 4-way grid
  (an admissible and consistent heuristic).
- A* vs Dijkstra vs BFS: all three find the shortest path here; A* expands fewer cells because
  h pulls it toward the goal (tests: 9–192 cells expanded on a 450-cell maze).
- Complexity: O(E log V) worst case because of the heap.
- Why re-run A* at every cell? The player keeps moving, so the old path goes stale.
- What does `state` (0/1/2) do? not seen / open / closed. It is also what the TAB view draws.
- Why does A* need `addLoops()`? In a perfect maze there is only one path, so A* would just
  find that one; the extra loops give it real choices (and give the player escape routes).

### How to show it works
- Game: TAB on. Blue = open list, orange = closed list, red line = each monster's path.
  The side panel shows cells expanded and path length.
- `tests.exe`, "A*" section: A* path length must equal the BFS shortest distance.

## Tests (`tests.cpp`)
25 cases, all comparing against something simple that is known to be right:
- Union-Find basics (5)
- Maze: cells − 1 openings + all reachable by BFS, on 5 random mazes (10)
- A*: path length = BFS shortest distance, on 5 random mazes with loops (5)
- Quadtree: query = brute force, on 5 random sets of objects (5), Ammar should be able to
  explain this section too

Run `tests.exe`; it should print `25 passed, 0 failed`.

---

## Member 2 (Ammar Alam): Quadtree and collisions

**Files:** `quadtree.h`, `quadtree.cpp`, and in `main.cpp` the collision part of
`updatePlaying()` (the block starting `// ---- collisions with the quadtree`) plus
`setupObjects()` (where items are placed).

### What it does
The player has to know when they touch a coin, key, trap, snowflake or monster. Checking every
object every frame is O(n). The **Quadtree** splits the map into boxes so we only check the
objects near the player.

1. The root box = the whole maze area.
2. `insert`: a box holds up to `QT_CAPACITY = 4` objects. When a 5th comes in, it
   `subdivide`s into 4 children (NW, NE, SW, SE) and pushes its objects down. Max depth
   `QT_MAX_DEPTH = 6`, so it can't split forever.
3. Every frame `main.cpp` deletes the old tree and builds a new one with all living items +
   monsters (monsters move, so rebuilding is simpler than moving them inside the tree).
4. `query(range)`: skips any box that doesn't overlap the player's search square
   (2 cells wide), and only checks objects inside boxes that do.
5. The few objects found get an exact circle-distance check, then the game reacts
   (coin +10, key +50, trap −1 life, snowflake freezes the monsters, monster −1 life and reset).

### Key functions
- `QuadTree::insert(GameObject*)`, `subdivide()`, `query(range, found, checks)`
- `countNodes()` and `draw()`: used for the side panel and the TAB view.
- `checks` counts how many objects were looked at, so the panel can show
  "checks: 3 (brute force: 74)".

### Be ready to explain
- Why a quadtree and not a plain array? Query is about O(log n + k) instead of O(n).
- Why capacity 4 and max depth 6? Small boxes = fewer checks; the depth limit stops endless
  splitting when objects sit on the same spot.
- Why rebuild every frame? Monsters move; rebuilding ~100 objects is cheap (O(n log n)).
- What if a point sits exactly on a box edge? It stays in the parent box (fallback in `insert`).

### How to show it works
- Game: TAB on. Green boxes = quadtree nodes, yellow square = the player's search area.
  The side panel compares checks with brute force.
- `tests.exe`, "Quadtree" section: 200–1000 random objects; the query result must equal brute force.

---

## Shared: main.cpp (both should know the flow)

- **States:** `MENU → BUILDING → PLAYING ⇄ PAUSED → LEVEL_DONE → BUILDING ...`, `GAME_OVER → MENU`
- **Each frame in PLAYING** (`updatePlaying`): player input → hint → monsters (A*) →
  rebuild quadtree + collisions → exit check.
- **Drawing:** `drawGameScene()` (maze, items, monsters, player, TAB overlays),
  `drawPanel()` (side panel stats), `drawMenu()`, `drawHowTo()`, `drawCenterBox()` (pause, level done, game over).
- **Level scaling** (`startLevel`): maze 13×9 up to 41×29, keys 1→4, monsters 1→4,
  monster speed 3.0→4.4 cells/s (the player moves at 5).

## Still to do
- [ ] Fill in reg nos. here and make sure the report (section 8) lists only the two of us
- [ ] Both: build and play through at least level 3
- [ ] Each member: practise explaining your section out loud
- [ ] Add a line to the report saying where we took help, as the assignment asks
