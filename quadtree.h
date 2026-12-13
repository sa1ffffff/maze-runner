#ifndef QUADTREE_H
#define QUADTREE_H

#include <vector>
#include "raylib.h"
using namespace std;

enum ObjType { OBJ_COIN, OBJ_KEY, OBJ_TRAP, OBJ_FREEZE, OBJ_MONSTER };

// anything in the game the player can bump into
struct GameObject {
    float x, y;    // centre in pixels
    float r;       // radius
    int type;
    bool alive;
};

// Quadtree
// splits the maze area into 4 boxes, then each box into 4 again, ... but only
// where there are lots of objects. To find what is near the player we only
// look inside the boxes that touch the player, not at every object in the level.
// brute force = O(n) checks per frame, quadtree = about O(log n + k)

const int QT_CAPACITY = 4;    // max objects in a box before it splits
const int QT_MAX_DEPTH = 6;   // dont split forever

class QuadTree {
private:
    Rectangle box;
    int depth;
    vector<GameObject*> objs;
    QuadTree* kids[4];   // NW NE SW SE
    bool divided;

    void subdivide();

public:
    QuadTree(Rectangle b, int d);
    ~QuadTree();
    bool insert(GameObject* o);
    void query(Rectangle range, vector<GameObject*>& found, int& checks);
    void draw(Color c);
    int countNodes();
};

#endif
