#include "astar.h"
#include <queue>
#include <algorithm>
#include <climits>
#include <cstdlib>

int manhattan(Maze& maze, int a, int b) {
    int ax = a % maze.w, ay = a / maze.w;
    int bx = b % maze.w, by = b / maze.w;
    return abs(ax - bx) + abs(ay - by);
}

AStarResult aStar(Maze& maze, int start, int goal) {
    AStarResult res;
    int n = maze.w * maze.h;
    res.state.assign(n, 0);
    res.expanded = 0;
    res.found = false;

    vector<int> g(n, INT_MAX);
    vector<int> parent(n, -1);

    // min heap of (f, cell)
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> open;

    g[start] = 0;
    open.push(make_pair(manhattan(maze, start, goal), start));
    res.state[start] = 1;

    while (!open.empty()) {
        int cur = open.top().second;
        open.pop();

        if (res.state[cur] == 2) continue;   // old copy in the heap, already done
        res.state[cur] = 2;
        res.expanded++;

        if (cur == goal) {
            res.found = true;
            break;
        }

        int cx = cur % maze.w;
        int cy = cur / maze.w;
        for (int d = 0; d < 4; d++) {
            if (!maze.canMove(cx, cy, d)) continue;   // wall in the way
            int nb = maze.id(cx + dx[d], cy + dy[d]);
            if (res.state[nb] == 2) continue;

            int newG = g[cur] + 1;
            if (newG < g[nb]) {
                g[nb] = newG;
                parent[nb] = cur;
                open.push(make_pair(newG + manhattan(maze, nb, goal), nb));
                res.state[nb] = 1;
            }
        }
    }

    if (res.found) {
        for (int c = goal; c != -1; c = parent[c]) {
            res.path.push_back(c);
        }
        reverse(res.path.begin(), res.path.end());
    }
    return res;
}
