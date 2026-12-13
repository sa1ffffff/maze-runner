#ifndef UNIONFIND_H
#define UNIONFIND_H

#include <vector>
using namespace std;

// Union-Find (also called Disjoint Set Union)
// every cell of the maze starts in its own set. When we knock down a wall
// between two cells we join their sets. If two cells are already in the
// same set, knocking the wall would make a loop, so we skip that wall.
//
// find()  -> uses path compression
// unite() -> uses union by rank
// both together make it almost O(1) per operation

class UnionFind {
private:
    vector<int> parent;
    vector<int> rnk;     // rank = rough height of the tree
    int numSets;

public:
    UnionFind();
    void init(int n);
    int find(int x);
    bool unite(int a, int b);   // returns false if a and b were already joined
    bool sameSet(int a, int b);
    int getSets();
};

#endif
