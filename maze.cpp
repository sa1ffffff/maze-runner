#include "maze.h"
#include <cstdlib>
#include <iostream>

int dx[4] = { 0, 1, 0, -1 };
int dy[4] = { -1, 0, 1, 0 };

Maze::Maze() {
    w = h = 0;
    wallIndex = 0;
    done = false;
    lastWall = -1;
    lastRemoved = false;
    removedCount = rejectedCount = 0;
}

void Maze::create(int width, int height) {
    w = width;
    h = height;
    cells.clear();
    walls.clear();
    cells.resize(w * h);

    // all walls up at the start
    for (int i = 0; i < w * h; i++) {
        for (int d = 0; d < 4; d++) cells[i].wall[d] = true;
    }

    // list of inner walls (only east and south so we dont add any wall twice)
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (x + 1 < w) {
                Wall e = { id(x, y), id(x + 1, y), EAST };
                walls.push_back(e);
            }
            if (y + 1 < h) {
                Wall s = { id(x, y), id(x, y + 1), SOUTH };
                walls.push_back(s);
            }
        }
    }

    // shuffle (Fisher-Yates)
    for (int i = (int)walls.size() - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Wall temp = walls[i];
        walls[i] = walls[j];
        walls[j] = temp;
    }

    uf.init(w * h);
    wallIndex = 0;
    done = false;
    lastWall = -1;
    lastRemoved = false;
    removedCount = 0;
    rejectedCount = 0;
}

void Maze::removeWall(int a, int b, int dir) {
    cells[a].wall[dir] = false;
    cells[b].wall[(dir + 2) % 4] = false;   // the opposite side of the same wall
}

// one step of kruskal, returns true when the maze is finished
bool Maze::step() {
    if (done) return true;
    if (wallIndex >= (int)walls.size() || uf.getSets() == 1) {
        done = true;
        return true;
    }

    Wall wl = walls[wallIndex];
    lastWall = wallIndex;
    wallIndex++;

    if (uf.unite(wl.a, wl.b)) {
        removeWall(wl.a, wl.b, wl.dir);
        lastRemoved = true;
        removedCount++;
    } else {
        // both cells already connected, removing this wall would make a loop
        lastRemoved = false;
        rejectedCount++;
    }

    if (uf.getSets() == 1) {
        done = true;
        std::cout << "[maze] done: removed " << removedCount << " walls, rejected "
                  << rejectedCount << ", skipped " << (int)walls.size() - wallIndex
                  << " (already one set)" << std::endl;
    }
    return done;
}

void Maze::finishAll() {
    while (!step()) {
    }
}

// a perfect maze has only one path, so the monster always catches you in a dead end.
// we open a few random extra walls to make some loops to run around.
void Maze::addLoops(int count) {
    int tries = 0;
    while (count > 0 && tries < count * 20 + 100) {
        tries++;
        int x = rand() % w;
        int y = rand() % h;
        int d = rand() % 4;
        int nx = x + dx[d];
        int ny = y + dy[d];
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        if (!cells[id(x, y)].wall[d]) continue;   // already open
        removeWall(id(x, y), id(nx, ny), d);
        count--;
    }
}

bool Maze::canMove(int x, int y, int dir) {
    if (x < 0 || y < 0 || x >= w || y >= h) return false;
    int nx = x + dx[dir];
    int ny = y + dy[dir];
    if (nx < 0 || ny < 0 || nx >= w || ny >= h) return false;
    return !cells[id(x, y)].wall[dir];
}
