#ifndef MAZE_H
#define MAZE_H

#include <vector>
#include "unionfind.h"
using namespace std;

enum Dir { NORTH = 0, EAST = 1, SOUTH = 2, WEST = 3 };

extern int dx[4];
extern int dy[4];

struct Cell {
    bool wall[4];   // N E S W
};

// a wall between cell a and cell b (b is to the EAST or SOUTH of a)
struct Wall {
    int a, b;
    int dir;
};

// Maze generated with randomized Kruskal's algorithm.
// 1. put every inner wall in a list and shuffle it
// 2. go through the list, if the two cells on both sides are in
//    different sets (Union-Find) -> remove the wall and join the sets
// 3. stop when everything is one set  -> perfect maze (no loops, always solvable)
// step() does ONE wall at a time so we can animate it on screen.
class Maze {
public:
    int w, h;
    vector<Cell> cells;
    vector<Wall> walls;
    UnionFind uf;
    int wallIndex;       // next wall to look at
    bool done;

    // for drawing / stats
    int lastWall;        // index in walls[] of the wall we just checked
    bool lastRemoved;    // was it removed or rejected
    int removedCount;
    int rejectedCount;

    Maze();
    void create(int width, int height);
    bool step();
    void finishAll();
    void addLoops(int count);
    void removeWall(int a, int b, int dir);
    bool canMove(int x, int y, int dir);
    int id(int x, int y) { return y * w + x; }
};

#endif
