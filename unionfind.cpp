#include "unionfind.h"

UnionFind::UnionFind() {
    numSets = 0;
}

void UnionFind::init(int n) {
    parent.resize(n);
    rnk.assign(n, 0);
    for (int i = 0; i < n; i++) {
        parent[i] = i;   // everyone is their own boss at the start
    }
    numSets = n;
}

int UnionFind::find(int x) {
    if (parent[x] != x) {
        parent[x] = find(parent[x]);   // path compression
    }
    return parent[x];
}

bool UnionFind::unite(int a, int b) {
    int ra = find(a);
    int rb = find(b);
    if (ra == rb) return false;   // same set already -> would make a cycle

    // attach the smaller tree under the bigger one
    if (rnk[ra] < rnk[rb]) {
        parent[ra] = rb;
    } else if (rnk[ra] > rnk[rb]) {
        parent[rb] = ra;
    } else {
        parent[rb] = ra;
        rnk[ra]++;
    }
    numSets--;
    return true;
}

bool UnionFind::sameSet(int a, int b) {
    return find(a) == find(b);
}

int UnionFind::getSets() {
    return numSets;
}
