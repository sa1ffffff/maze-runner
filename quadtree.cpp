#include "quadtree.h"

QuadTree::QuadTree(Rectangle b, int d) {
    box = b;
    depth = d;
    divided = false;
    for (int i = 0; i < 4; i++) kids[i] = nullptr;
}

QuadTree::~QuadTree() {
    for (int i = 0; i < 4; i++) {
        delete kids[i];   // deleting nullptr is fine
    }
}

void QuadTree::subdivide() {
    float hw = box.width / 2;
    float hh = box.height / 2;
    kids[0] = new QuadTree(Rectangle{ box.x, box.y, hw, hh }, depth + 1);
    kids[1] = new QuadTree(Rectangle{ box.x + hw, box.y, hw, hh }, depth + 1);
    kids[2] = new QuadTree(Rectangle{ box.x, box.y + hh, hw, hh }, depth + 1);
    kids[3] = new QuadTree(Rectangle{ box.x + hw, box.y + hh, hw, hh }, depth + 1);
    divided = true;

    // push the objects we already had down into the children
    vector<GameObject*> old = objs;
    objs.clear();
    for (int i = 0; i < (int)old.size(); i++) {
        bool placed = false;
        for (int k = 0; k < 4; k++) {
            if (kids[k]->insert(old[i])) {
                placed = true;
                break;
            }
        }
        if (!placed) objs.push_back(old[i]);
    }
}

bool QuadTree::insert(GameObject* o) {
    if (!CheckCollisionPointRec(Vector2{ o->x, o->y }, box)) return false;

    if (!divided) {
        if ((int)objs.size() < QT_CAPACITY || depth >= QT_MAX_DEPTH) {
            objs.push_back(o);
            return true;
        }
        subdivide();
    }

    for (int k = 0; k < 4; k++) {
        if (kids[k]->insert(o)) return true;
    }
    // point exactly on an edge, just keep it here
    objs.push_back(o);
    return true;
}

// finds all objects whose centre is inside range
// checks counts how many objects we had to look at (to compare with brute force)
void QuadTree::query(Rectangle range, vector<GameObject*>& found, int& checks) {
    if (!CheckCollisionRecs(box, range)) return;   // whole box is far away, skip it

    for (int i = 0; i < (int)objs.size(); i++) {
        checks++;
        if (CheckCollisionPointRec(Vector2{ objs[i]->x, objs[i]->y }, range)) {
            found.push_back(objs[i]);
        }
    }
    if (divided) {
        for (int k = 0; k < 4; k++) kids[k]->query(range, found, checks);
    }
}

void QuadTree::draw(Color c) {
    DrawRectangleLinesEx(box, 1, c);
    if (divided) {
        for (int k = 0; k < 4; k++) kids[k]->draw(c);
    }
}

int QuadTree::countNodes() {
    int total = 1;
    if (divided) {
        for (int k = 0; k < 4; k++) total += kids[k]->countNodes();
    }
    return total;
}
