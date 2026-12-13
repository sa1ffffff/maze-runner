#ifndef ASTAR_H
#define ASTAR_H

#include <vector>
#include "maze.h"
using namespace std;

// result of one A* search, we keep the open/closed info so we can draw it
struct AStarResult {
    vector<int> path;     // cell ids from start to goal
    vector<char> state;   // 0 = not seen, 1 = in open list, 2 = closed (done)
    int expanded;         // how many cells we took out of the queue
    bool found;
};

// A* search on the maze grid
// f = g + h  where g = steps so far, h = manhattan distance to goal
// manhattan never overestimates on a grid, so the path is always the shortest
AStarResult aStar(Maze& maze, int start, int goal);

int manhattan(Maze& maze, int a, int b);

#endif
