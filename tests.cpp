// test cases for the 3 parts of the project (console only, no window)
// build with build.bat, run tests.exe

#include "maze.h"
#include "quadtree.h"
#include "astar.h"
#include <iostream>
#include <queue>
#include <cstdlib>
#include <ctime>
using namespace std;

int passed = 0, failed = 0;

void check(bool ok, string name) {
    if (ok) { cout << "  [PASS] " << name << endl; passed++; }
    else    { cout << "  [FAIL] " << name << endl; failed++; }
}

// plain BFS distance, to compare against A*
int bfsDistance(Maze& m, int start, int goal) {
    vector<int> dist(m.w * m.h, -1);
    queue<int> q;
    q.push(start);
    dist[start] = 0;
    while (!q.empty()) {
        int c = q.front(); q.pop();
        if (c == goal) return dist[c];
        int x = c % m.w, y = c / m.w;
        for (int d = 0; d < 4; d++) {
            if (!m.canMove(x, y, d)) continue;
            int nb = m.id(x + dx[d], y + dy[d]);
            if (dist[nb] == -1) { dist[nb] = dist[c] + 1; q.push(nb); }
        }
    }
    return -1;
}

int countReachable(Maze& m) {
    vector<int> dist(m.w * m.h, -1);
    queue<int> q;
    q.push(0);
    dist[0] = 0;
    int count = 0;
    while (!q.empty()) {
        int c = q.front(); q.pop();
        count++;
        int x = c % m.w, y = c / m.w;
        for (int d = 0; d < 4; d++) {
            if (!m.canMove(x, y, d)) continue;
            int nb = m.id(x + dx[d], y + dy[d]);
            if (dist[nb] == -1) { dist[nb] = 1; q.push(nb); }
        }
    }
    return count;
}

int countOpenWalls(Maze& m) {
    int open = 0;
    for (int y = 0; y < m.h; y++)
        for (int x = 0; x < m.w; x++) {
            if (m.canMove(x, y, EAST)) open++;
            if (m.canMove(x, y, SOUTH)) open++;
        }
    return open;
}

int main() {
    srand((unsigned)time(0));

    cout << "=== Union-Find ===" << endl;
    UnionFind uf;
    uf.init(10);
    check(uf.getSets() == 10, "10 separate sets at start");
    uf.unite(1, 2);
    uf.unite(3, 4);
    uf.unite(2, 4);
    check(uf.sameSet(1, 3), "1 and 3 joined through 2-4");
    check(!uf.sameSet(1, 5), "1 and 5 still separate");
    check(!uf.unite(1, 4), "joining an already joined pair returns false");
    check(uf.getSets() == 7, "7 sets left after 3 unions");

    cout << "=== Maze (Kruskal) ===" << endl;
    for (int t = 0; t < 5; t++) {
        int w = 10 + rand() % 30, h = 8 + rand() % 20;
        Maze m;
        m.create(w, h);
        m.finishAll();
        check(countOpenWalls(m) == w * h - 1,
              "maze " + to_string(w) + "x" + to_string(h) + " has cells-1 openings (a tree, no loops)");
        check(countReachable(m) == w * h, "every cell can be reached");
    }

    cout << "=== A* ===" << endl;
    for (int t = 0; t < 5; t++) {
        Maze m;
        m.create(25, 18);
        m.finishAll();
        m.addLoops(30);
        int s = rand() % (25 * 18), g = rand() % (25 * 18);
        AStarResult r = aStar(m, s, g);
        int bfs = bfsDistance(m, s, g);
        check(r.found && (int)r.path.size() - 1 == bfs,
              "A* path length " + to_string(r.path.size() - 1) + " = BFS shortest " + to_string(bfs) +
              " (A* expanded " + to_string(r.expanded) + " cells)");
    }

    cout << "=== Quadtree ===" << endl;
    for (int t = 0; t < 5; t++) {
        int n = 200 + rand() % 800;
        vector<GameObject> objs(n);
        QuadTree qt(Rectangle{ 0, 0, 1000, 1000 }, 0);
        for (int i = 0; i < n; i++) {
            objs[i].x = (float)(rand() % 1000);
            objs[i].y = (float)(rand() % 1000);
            objs[i].r = 5;
            objs[i].type = OBJ_COIN;
            objs[i].alive = true;
            qt.insert(&objs[i]);
        }
        Rectangle range = { (float)(rand() % 900), (float)(rand() % 900), 80, 80 };
        vector<GameObject*> found;
        int checks = 0;
        qt.query(range, found, checks);

        int brute = 0;
        for (int i = 0; i < n; i++)
            if (CheckCollisionPointRec(Vector2{ objs[i].x, objs[i].y }, range)) brute++;

        check((int)found.size() == brute,
              to_string(n) + " objects: quadtree found " + to_string(found.size()) + " = brute force " +
              to_string(brute) + ", with " + to_string(checks) + " checks instead of " + to_string(n));
    }

    cout << endl << passed << " passed, " << failed << " failed" << endl;
    return failed == 0 ? 0 : 1;
}
