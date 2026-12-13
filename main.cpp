// ==========================================================
//  MAZE RUNNER  -  DSA semester project
//
//  Union-Find  -> builds a new maze every level (Kruskal)
//  Quadtree    -> collision between player and coins/keys/traps/monsters
//  A* search   -> monsters chase the player, hint button
//
//  Press TAB at any time to see the algorithms working.
// ==========================================================

#include "raylib.h"
#include "maze.h"
#include "quadtree.h"
#include "astar.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
using namespace std;

// ---------------- screen ----------------
const int SCREEN_W = 1200;
const int SCREEN_H = 760;
const int PANEL_W = 320;
const int AREA_W = SCREEN_W - PANEL_W;   // the part where the maze is

Color BG_COL = { 16, 16, 26, 255 };
Color FLOOR_COL = { 34, 34, 52, 255 };
Color WALL_COL = { 190, 195, 230, 255 };
Color PANEL_COL = { 24, 24, 38, 255 };
Color PLAYER_COL = { 170, 240, 80, 255 };

enum GameState { MENU, HOWTO, BUILDING, PLAYING, PAUSED, LEVEL_DONE, GAME_OVER };

// something that walks from cell to cell (player and monsters)
struct Mover {
    int cx, cy;     // cell it is in
    int nx, ny;     // cell it is walking to
    float t;        // 0 -> 1 progress between the two
    float speed;    // cells per second
    bool moving;
};

struct Monster {
    Mover m;
    GameObject obj;
    AStarResult lastSearch;
    int spawnX, spawnY;
};

// ---------------- globals ----------------
GameState state = MENU;
Maze maze;
Maze menuMaze;
float menuTimer = 0;
int cellSize = 40;
int offX = 0, offY = 0;

Mover player;
float playerRadius = 10;
vector<GameObject> items;
vector<Monster> monsters;
QuadTree* tree = nullptr;

int level = 1;
int score = 0;
int lives = 3;
int keysHave = 0;
int keysNeeded = 1;
int highScore = 0;
bool newHigh = false;
int levelBonus = 0;

float levelTime = 0;
float graceTimer = 0;    // monsters wait a bit at the start
float freezeTimer = 0;
float hurtTimer = 0;     // after getting hit you cant get hit again for a bit
float hintTimer = 0;
float msgTimer = 0;
string message = "";
vector<int> hintPath;
bool atExitBefore = false;

bool visualMode = false;

// numbers for the side panel
int qtChecks = 0;
int bruteChecks = 0;
int qtNodes = 0;
int astarExpanded = 0;
int pathLen = 0;
Rectangle lastQueryRange = { 0, 0, 0, 0 };

// ---------------- small helpers ----------------
float cellCenterX(int cx) { return offX + cx * cellSize + cellSize / 2.0f; }
float cellCenterY(int cy) { return offY + cy * cellSize + cellSize / 2.0f; }

float moverX(Mover& m) {
    return cellCenterX(m.cx) + (cellCenterX(m.nx) - cellCenterX(m.cx)) * m.t;
}
float moverY(Mover& m) {
    return cellCenterY(m.cy) + (cellCenterY(m.ny) - cellCenterY(m.cy)) * m.t;
}

void placeMover(Mover& m, int x, int y, float speed) {
    m.cx = m.nx = x;
    m.cy = m.ny = y;
    m.t = 0;
    m.speed = speed;
    m.moving = false;
}

// returns true when it arrives in the next cell
bool updateMover(Mover& m, float dt) {
    if (!m.moving) return false;
    m.t += m.speed * dt;
    if (m.t >= 1.0f) {
        m.cx = m.nx;
        m.cy = m.ny;
        m.t = 0;
        m.moving = false;
        return true;
    }
    return false;
}

bool startMove(Mover& m, int dir) {
    if (m.moving) return false;
    if (!maze.canMove(m.cx, m.cy, dir)) return false;
    m.nx = m.cx + dx[dir];
    m.ny = m.cy + dy[dir];
    m.t = 0;
    m.moving = true;
    return true;
}

void showMessage(string text, float seconds) {
    message = text;
    msgTimer = seconds;
}

void loadHighScore() {
    ifstream f("highscore.txt");
    if (f) f >> highScore;
}

void saveHighScore() {
    ofstream f("highscore.txt");
    f << highScore;
}

// ---------------- level setup ----------------
void startLevel() {
    int w = 13 + 4 * (level - 1);
    int h = 9 + 3 * (level - 1);
    if (w > 41) w = 41;
    if (h > 29) h = 29;

    maze.create(w, h);
    cellSize = min(840 / w, 720 / h);
    offX = (AREA_W - w * cellSize) / 2;
    offY = (SCREEN_H - h * cellSize) / 2;

    items.clear();
    monsters.clear();
    hintPath.clear();
    keysHave = 0;
    keysNeeded = 1 + level / 2;
    if (keysNeeded > 4) keysNeeded = 4;
    levelTime = 0;
    freezeTimer = 0;
    hurtTimer = 0;
    hintTimer = 0;
    atExitBefore = false;
    state = BUILDING;

    cout << "[level " << level << "] maze " << w << "x" << h
         << ", walls in list: " << maze.walls.size() << endl;
}

// called when the maze is done building
void setupObjects() {
    int w = maze.w;
    int h = maze.h;
    maze.addLoops(w * h / 12);

    playerRadius = cellSize * 0.3f;
    placeMover(player, 0, 0, 5.0f);

    // all cells we can put stuff in, shuffled
    vector<int> freeCells;
    for (int i = 0; i < w * h; i++) {
        int x = i % w, y = i / w;
        if (x + y < 3) continue;                 // keep the start clear
        if (x == w - 1 && y == h - 1) continue;  // exit
        freeCells.push_back(i);
    }
    for (int i = (int)freeCells.size() - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(freeCells[i], freeCells[j]);
    }
    vector<bool> used(w * h, false);

    // monsters go far away from the player
    int numMonsters = 1 + (level - 1) / 2;
    if (numMonsters > 4) numMonsters = 4;
    float mSpeed = 2.8f + 0.2f * level;
    if (mSpeed > 4.4f) mSpeed = 4.4f;

    for (int i = 0; i < (int)freeCells.size() && (int)monsters.size() < numMonsters; i++) {
        int c = freeCells[i];
        int x = c % w, y = c / w;
        if (x + y < (w + h) / 2) continue;
        Monster mon;
        placeMover(mon.m, x, y, mSpeed);
        mon.spawnX = x;
        mon.spawnY = y;
        mon.obj.r = cellSize * 0.32f;
        mon.obj.type = OBJ_MONSTER;
        mon.obj.alive = true;
        mon.obj.x = cellCenterX(x);
        mon.obj.y = cellCenterY(y);
        mon.lastSearch.expanded = 0;
        mon.lastSearch.found = false;
        monsters.push_back(mon);
        used[c] = true;
    }

    int numCoins = w * h / 10;
    int numTraps = level + 1;
    if (numTraps > 10) numTraps = 10;
    int numFreeze = 1 + level / 3;

    // list of what to place, then put each in the next free cell
    vector<int> toPlace;
    for (int i = 0; i < keysNeeded; i++) toPlace.push_back(OBJ_KEY);
    for (int i = 0; i < numCoins; i++) toPlace.push_back(OBJ_COIN);
    for (int i = 0; i < numTraps; i++) toPlace.push_back(OBJ_TRAP);
    for (int i = 0; i < numFreeze; i++) toPlace.push_back(OBJ_FREEZE);

    int k = 0;
    for (int i = 0; i < (int)freeCells.size() && k < (int)toPlace.size(); i++) {
        int c = freeCells[i];
        if (used[c]) continue;
        used[c] = true;
        GameObject o;
        o.x = cellCenterX(c % w);
        o.y = cellCenterY(c / w);
        o.type = toPlace[k];
        o.r = (o.type == OBJ_COIN) ? cellSize * 0.15f : cellSize * 0.22f;
        o.alive = true;
        items.push_back(o);
        k++;
    }

    graceTimer = 2.5f;
    showMessage(TextFormat("Find %d key(s), then reach the EXIT!", keysNeeded), 3.0f);
    state = PLAYING;
    cout << "[level " << level << "] " << monsters.size() << " monsters, "
         << items.size() << " items placed" << endl;
}

void newGame() {
    level = 1;
    score = 0;
    lives = 3;
    newHigh = false;
    startLevel();
}

void gameOver() {
    if (score > highScore) {
        highScore = score;
        newHigh = true;
        saveHighScore();
    }
    state = GAME_OVER;
    cout << "[game over] score " << score << endl;
}

void loseLife(string why) {
    lives--;
    hurtTimer = 2.0f;
    if (lives <= 0) {
        gameOver();
        return;
    }
    showMessage(why, 1.5f);
}

int playerTargetCell() {
    if (player.moving) return maze.id(player.nx, player.ny);
    return maze.id(player.cx, player.cy);
}

// ---------------- update ----------------
void updatePlaying(float dt) {
    levelTime += dt;
    if (graceTimer > 0) graceTimer -= dt;
    if (freezeTimer > 0) freezeTimer -= dt;
    if (hurtTimer > 0) hurtTimer -= dt;
    if (hintTimer > 0) hintTimer -= dt;
    if (msgTimer > 0) msgTimer -= dt;

    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
        state = PAUSED;
        return;
    }

    // ---- player movement ----
    if (!player.moving) {
        int dir = -1;
        if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) dir = NORTH;
        else if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) dir = SOUTH;
        else if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) dir = WEST;
        else if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dir = EAST;
        if (dir != -1) startMove(player, dir);
    }
    updateMover(player, dt);

    // ---- hint: A* from player to nearest key (or to the exit if we have them all) ----
    if (IsKeyPressed(KEY_H)) {
        if (score < 20) {
            showMessage("Hint costs 20 points!", 1.5f);
        } else {
            int from = maze.id(player.cx, player.cy);
            int goal = maze.id(maze.w - 1, maze.h - 1);
            if (keysHave < keysNeeded) {
                int best = 1000000;
                for (int i = 0; i < (int)items.size(); i++) {
                    if (!items[i].alive || items[i].type != OBJ_KEY) continue;
                    int kx = (int)((items[i].x - offX) / cellSize);
                    int ky = (int)((items[i].y - offY) / cellSize);
                    int d = manhattan(maze, from, maze.id(kx, ky));
                    if (d < best) {
                        best = d;
                        goal = maze.id(kx, ky);
                    }
                }
            }
            AStarResult r = aStar(maze, from, goal);
            hintPath = r.path;
            hintTimer = 4.0f;
            score -= 20;
            cout << "[hint] A* expanded " << r.expanded << " cells, path " << r.path.size() << endl;
        }
    }

    // ---- monsters: each time a monster reaches a cell it runs A* again ----
    for (int i = 0; i < (int)monsters.size(); i++) {
        Monster& mon = monsters[i];
        if (graceTimer > 0 || freezeTimer > 0) continue;
        if (!mon.m.moving) {
            int start = maze.id(mon.m.cx, mon.m.cy);
            mon.lastSearch = aStar(maze, start, playerTargetCell());
            if (mon.lastSearch.found && mon.lastSearch.path.size() > 1) {
                int next = mon.lastSearch.path[1];
                mon.m.nx = next % maze.w;
                mon.m.ny = next / maze.w;
                mon.m.t = 0;
                mon.m.moving = true;
            }
        }
        updateMover(mon.m, dt);
    }
    if (!monsters.empty()) {
        astarExpanded = monsters[0].lastSearch.expanded;
        pathLen = (int)monsters[0].lastSearch.path.size();
    }

    // ---- collisions with the quadtree (rebuilt every frame since monsters move) ----
    delete tree;
    tree = new QuadTree(Rectangle{ (float)offX, (float)offY,
                                   (float)(maze.w * cellSize), (float)(maze.h * cellSize) }, 0);
    int total = 0;
    for (int i = 0; i < (int)items.size(); i++) {
        if (!items[i].alive) continue;
        tree->insert(&items[i]);
        total++;
    }
    for (int i = 0; i < (int)monsters.size(); i++) {
        monsters[i].obj.x = moverX(monsters[i].m);
        monsters[i].obj.y = moverY(monsters[i].m);
        tree->insert(&monsters[i].obj);
        total++;
    }

    float px = moverX(player);
    float py = moverY(player);
    lastQueryRange = Rectangle{ px - cellSize, py - cellSize, cellSize * 2.0f, cellSize * 2.0f };
    vector<GameObject*> near;
    int checks = 0;
    tree->query(lastQueryRange, near, checks);
    qtChecks = checks;
    bruteChecks = total;
    qtNodes = tree->countNodes();

    for (int i = 0; i < (int)near.size(); i++) {
        GameObject* o = near[i];
        float ddx = o->x - px;
        float ddy = o->y - py;
        float dist = sqrt(ddx * ddx + ddy * ddy);
        if (dist > playerRadius + o->r) continue;   // close but not touching

        if (o->type == OBJ_COIN) {
            o->alive = false;
            score += 10;
        } else if (o->type == OBJ_KEY) {
            o->alive = false;
            keysHave++;
            score += 50;
            if (keysHave >= keysNeeded) showMessage("All keys! The exit is open!", 2.0f);
            else showMessage(TextFormat("Key %d / %d", keysHave, keysNeeded), 1.5f);
        } else if (o->type == OBJ_FREEZE) {
            o->alive = false;
            freezeTimer = 4.0f;
            showMessage("Monsters frozen!", 1.5f);
        } else if (o->type == OBJ_TRAP) {
            if (hurtTimer <= 0) {
                o->alive = false;
                loseLife("Ouch, a trap!");
                if (state == GAME_OVER) return;
            }
        } else if (o->type == OBJ_MONSTER) {
            if (hurtTimer <= 0) {
                loseLife("Caught by a monster!");
                if (state == GAME_OVER) return;
                // send everyone back to the start
                placeMover(player, 0, 0, player.speed);
                for (int m = 0; m < (int)monsters.size(); m++) {
                    placeMover(monsters[m].m, monsters[m].spawnX, monsters[m].spawnY, monsters[m].m.speed);
                }
                graceTimer = 2.0f;
                break;
            }
        }
    }

    // ---- exit ----
    bool atExit = (!player.moving && player.cx == maze.w - 1 && player.cy == maze.h - 1);
    if (atExit) {
        if (keysHave >= keysNeeded) {
            levelBonus = 300 - (int)levelTime * 5;
            if (levelBonus < 0) levelBonus = 0;
            levelBonus += level * 50;
            score += levelBonus;
            state = LEVEL_DONE;
            cout << "[level " << level << "] cleared in " << levelTime << "s" << endl;
        } else if (!atExitBefore) {
            showMessage(TextFormat("Locked! Need %d more key(s)", keysNeeded - keysHave), 1.5f);
        }
    }
    atExitBefore = atExit;
}

// ---------------- drawing ----------------
Color setColor(int root) {
    return ColorFromHSV((float)((root * 47) % 360), 0.55f, 0.6f);
}

void drawMazeGrid(Maze& m, int cs, int ox, int oy, bool showSets, float alpha) {
    // floor
    for (int y = 0; y < m.h; y++) {
        for (int x = 0; x < m.w; x++) {
            Color c = FLOOR_COL;
            if (showSets) c = setColor(m.uf.find(m.id(x, y)));
            DrawRectangle(ox + x * cs, oy + y * cs, cs, cs, Fade(c, alpha));
        }
    }

    // walls
    float th = cs / 10.0f;
    if (th < 2) th = 2;
    Color wc = Fade(WALL_COL, alpha);
    for (int y = 0; y < m.h; y++) {
        for (int x = 0; x < m.w; x++) {
            Cell& c = m.cells[m.id(x, y)];
            float x1 = (float)(ox + x * cs), y1 = (float)(oy + y * cs);
            float x2 = x1 + cs, y2 = y1 + cs;
            if (c.wall[NORTH]) DrawLineEx(Vector2{ x1, y1 }, Vector2{ x2, y1 }, th, wc);
            if (c.wall[WEST]) DrawLineEx(Vector2{ x1, y1 }, Vector2{ x1, y2 }, th, wc);
            if (x == m.w - 1 && c.wall[EAST]) DrawLineEx(Vector2{ x2, y1 }, Vector2{ x2, y2 }, th, wc);
            if (y == m.h - 1 && c.wall[SOUTH]) DrawLineEx(Vector2{ x1, y2 }, Vector2{ x2, y2 }, th, wc);
        }
    }
}

// shows the wall kruskal just looked at: green = removed, red = rejected (would make a loop)
void drawLastWall() {
    if (maze.lastWall < 0 || maze.done) return;
    Wall wl = maze.walls[maze.lastWall];
    int ax = wl.a % maze.w, ay = wl.a / maze.w;
    Color c = maze.lastRemoved ? GREEN : RED;
    float x1, y1, x2, y2;
    if (wl.dir == EAST) {
        x1 = x2 = (float)(offX + (ax + 1) * cellSize);
        y1 = (float)(offY + ay * cellSize);
        y2 = y1 + cellSize;
    } else {
        y1 = y2 = (float)(offY + (ay + 1) * cellSize);
        x1 = (float)(offX + ax * cellSize);
        x2 = x1 + cellSize;
    }
    DrawLineEx(Vector2{ x1, y1 }, Vector2{ x2, y2 }, 5, c);
}

void drawPathLine(vector<int>& path, Color c, float thick) {
    for (int i = 0; i + 1 < (int)path.size(); i++) {
        int a = path[i], b = path[i + 1];
        Vector2 p1 = { cellCenterX(a % maze.w), cellCenterY(a / maze.w) };
        Vector2 p2 = { cellCenterX(b % maze.w), cellCenterY(b / maze.w) };
        DrawLineEx(p1, p2, thick, c);
    }
}

void drawItems() {
    for (int i = 0; i < (int)items.size(); i++) {
        GameObject& o = items[i];
        if (!o.alive) continue;
        if (o.type == OBJ_COIN) {
            DrawCircle((int)o.x, (int)o.y, o.r, GOLD);
            DrawCircle((int)o.x, (int)o.y, o.r * 0.5f, YELLOW);
        } else if (o.type == OBJ_KEY) {
            float s = o.r;
            DrawCircleLines((int)(o.x - s * 0.5f), (int)o.y, s * 0.55f, ORANGE);
            DrawCircleLines((int)(o.x - s * 0.5f), (int)o.y, s * 0.45f, ORANGE);
            DrawRectangle((int)o.x, (int)(o.y - 2), (int)s, 4, ORANGE);
            DrawRectangle((int)(o.x + s * 0.6f), (int)o.y, 3, (int)(s * 0.5f), ORANGE);
        } else if (o.type == OBJ_TRAP) {
            float s = o.r;
            for (int k = -1; k <= 1; k++) {
                Vector2 a = { o.x + k * s * 0.7f, o.y - s };
                Vector2 b = { o.x + k * s * 0.7f - s * 0.35f, o.y + s * 0.6f };
                Vector2 c = { o.x + k * s * 0.7f + s * 0.35f, o.y + s * 0.6f };
                DrawTriangle(a, b, c, RED);
            }
        } else if (o.type == OBJ_FREEZE) {
            DrawCircle((int)o.x, (int)o.y, o.r, Fade(SKYBLUE, 0.4f));
            DrawCircleLines((int)o.x, (int)o.y, o.r, SKYBLUE);
            for (int k = 0; k < 3; k++) {
                float ang = k * PI / 3;
                Vector2 a = { o.x + cosf(ang) * o.r * 0.8f, o.y + sinf(ang) * o.r * 0.8f };
                Vector2 b = { o.x - cosf(ang) * o.r * 0.8f, o.y - sinf(ang) * o.r * 0.8f };
                DrawLineEx(a, b, 2, WHITE);
            }
        }
    }
}

void drawFace(float x, float y, float r, Color body, float lookX, float lookY) {
    DrawCircle((int)x, (int)y, r, body);
    float ex = r * 0.35f, ey = r * 0.2f, er = r * 0.25f;
    DrawCircle((int)(x - ex), (int)(y - ey), er, WHITE);
    DrawCircle((int)(x + ex), (int)(y - ey), er, WHITE);
    DrawCircle((int)(x - ex + lookX * er * 0.4f), (int)(y - ey + lookY * er * 0.4f), er * 0.5f, BLACK);
    DrawCircle((int)(x + ex + lookX * er * 0.4f), (int)(y - ey + lookY * er * 0.4f), er * 0.5f, BLACK);
}

void drawGameScene() {
    drawMazeGrid(maze, cellSize, offX, offY, false, 1.0f);

    // start and exit
    DrawRectangle(offX + 2, offY + 2, cellSize - 4, cellSize - 4, Fade(GREEN, 0.15f));
    int ex = offX + (maze.w - 1) * cellSize, ey = offY + (maze.h - 1) * cellSize;
    bool open = keysHave >= keysNeeded;
    DrawRectangle(ex + 4, ey + 4, cellSize - 8, cellSize - 8, open ? Fade(LIME, 0.6f) : Fade(MAROON, 0.7f));
    if (cellSize >= 34) DrawText("EXIT", ex + cellSize / 2 - MeasureText("EXIT", 12) / 2, ey + cellSize / 2 - 6, 12, WHITE);

    // A* view: open list, closed list and the path of every monster
    if (visualMode) {
        for (int i = 0; i < (int)monsters.size(); i++) {
            AStarResult& r = monsters[i].lastSearch;
            for (int c = 0; c < (int)r.state.size(); c++) {
                if (r.state[c] == 0) continue;
                Color col = (r.state[c] == 2) ? Fade(ORANGE, 0.22f) : Fade(SKYBLUE, 0.35f);
                DrawRectangle(offX + (c % maze.w) * cellSize + 2, offY + (c / maze.w) * cellSize + 2,
                              cellSize - 4, cellSize - 4, col);
            }
            drawPathLine(r.path, Fade(RED, 0.8f), 3);
        }
    }

    if (hintTimer > 0) drawPathLine(hintPath, Fade(YELLOW, 0.8f), 4);

    drawItems();

    for (int i = 0; i < (int)monsters.size(); i++) {
        Monster& mon = monsters[i];
        Color body = (freezeTimer > 0) ? SKYBLUE : Color{ 160, 70, 220, 255 };
        float lx = (float)(player.cx - mon.m.cx), ly = (float)(player.cy - mon.m.cy);
        float len = sqrt(lx * lx + ly * ly);
        if (len > 0) { lx /= len; ly /= len; }
        drawFace(moverX(mon.m), moverY(mon.m), mon.obj.r, body, lx, ly);
    }

    // player blinks after getting hurt
    bool show = true;
    if (hurtTimer > 0 && ((int)(hurtTimer * 10)) % 2 == 0) show = false;
    if (show) {
        float lx = 0, ly = 0;
        if (player.moving) { lx = (float)(player.nx - player.cx); ly = (float)(player.ny - player.cy); }
        drawFace(moverX(player), moverY(player), playerRadius, PLAYER_COL, lx, ly);
    }

    // quadtree view
    if (visualMode && tree != nullptr) {
        tree->draw(Fade(GREEN, 0.6f));
        DrawRectangleLinesEx(lastQueryRange, 2, YELLOW);
    }

    if (graceTimer > 0 && state == PLAYING) {
        const char* t = TextFormat("Monsters wake up in %.1f", graceTimer);
        DrawText(t, AREA_W / 2 - MeasureText(t, 20) / 2, SCREEN_H - 34, 20, Fade(WHITE, 0.8f));
    }

    if (msgTimer > 0 && message != "") {
        int tw = MeasureText(message.c_str(), 26);
        DrawRectangle(AREA_W / 2 - tw / 2 - 16, 14, tw + 32, 40, Fade(BLACK, 0.7f));
        DrawText(message.c_str(), AREA_W / 2 - tw / 2, 21, 26, RAYWHITE);
    }
}

void drawPanel() {
    int x = AREA_W;
    DrawRectangle(x, 0, PANEL_W, SCREEN_H, PANEL_COL);
    DrawLine(x, 0, x, SCREEN_H, Fade(WALL_COL, 0.3f));

    int px = x + 20;
    int y = 18;
    DrawText("MAZE RUNNER", px, y, 30, PLAYER_COL);
    y += 44;
    DrawText(TextFormat("Level  %d", level), px, y, 20, RAYWHITE); y += 26;
    DrawText(TextFormat("Score  %d", score), px, y, 20, RAYWHITE); y += 26;
    DrawText(TextFormat("Best   %d", highScore), px, y, 20, GRAY); y += 26;
    DrawText("Lives", px, y, 20, RAYWHITE);
    for (int i = 0; i < lives; i++) DrawCircle(px + 80 + i * 22, y + 10, 8, RED);
    y += 26;
    DrawText(TextFormat("Keys   %d / %d", keysHave, keysNeeded), px, y, 20, ORANGE); y += 26;
    DrawText(TextFormat("Time   %.1f s", levelTime), px, y, 20, RAYWHITE); y += 34;

    DrawLine(px, y, x + PANEL_W - 20, y, Fade(WALL_COL, 0.3f)); y += 12;
    DrawText(TextFormat("ALGORITHM VIEW [TAB]: %s", visualMode ? "ON" : "OFF"), px, y, 16,
             visualMode ? YELLOW : GRAY);
    y += 28;

    // union find
    DrawText("Union-Find (maze builder)", px, y, 18, SKYBLUE); y += 22;
    DrawText(TextFormat("sets left: %d", maze.uf.getSets()), px + 10, y, 16, LIGHTGRAY); y += 19;
    DrawText(TextFormat("walls removed: %d", maze.removedCount), px + 10, y, 16, LIGHTGRAY); y += 19;
    DrawText(TextFormat("rejected (loop): %d", maze.rejectedCount), px + 10, y, 16, LIGHTGRAY); y += 26;

    // quadtree
    DrawText("Quadtree (collisions)", px, y, 18, GREEN); y += 22;
    DrawText(TextFormat("nodes: %d", qtNodes), px + 10, y, 16, LIGHTGRAY); y += 19;
    DrawText(TextFormat("checks: %d  (brute force: %d)", qtChecks, bruteChecks), px + 10, y, 16, LIGHTGRAY); y += 26;

    // A*
    DrawText("A* (monster chase)", px, y, 18, ORANGE); y += 22;
    DrawText(TextFormat("cells expanded: %d", astarExpanded), px + 10, y, 16, LIGHTGRAY); y += 19;
    DrawText(TextFormat("path length: %d", pathLen > 0 ? pathLen - 1 : 0), px + 10, y, 16, LIGHTGRAY); y += 26;

    if (visualMode) {
        DrawRectangle(px, y + 2, 14, 14, Fade(SKYBLUE, 0.6f)); DrawText("open list", px + 22, y, 16, LIGHTGRAY);
        DrawRectangle(px + 140, y + 2, 14, 14, Fade(ORANGE, 0.5f)); DrawText("closed", px + 162, y, 16, LIGHTGRAY);
        y += 22;
        DrawRectangle(px, y + 7, 14, 3, RED); DrawText("monster path", px + 22, y, 16, LIGHTGRAY);
        DrawRectangleLines(px + 140, y + 2, 14, 14, GREEN); DrawText("quad box", px + 162, y, 16, LIGHTGRAY);
        y += 22;
        DrawRectangleLines(px, y + 2, 14, 14, YELLOW); DrawText("player search area", px + 22, y, 16, LIGHTGRAY);
    }

    int cy = SCREEN_H - 120;
    DrawLine(px, cy - 10, x + PANEL_W - 20, cy - 10, Fade(WALL_COL, 0.3f));
    DrawText("Arrows / WASD  move", px, cy, 16, GRAY); cy += 20;
    DrawText("H  hint (-20 pts)", px, cy, 16, GRAY); cy += 20;
    DrawText("TAB  algorithm view", px, cy, 16, GRAY); cy += 20;
    DrawText("P / ESC  pause", px, cy, 16, GRAY); cy += 20;
    DrawText("SPACE  skip maze build", px, cy, 16, GRAY);
}

void drawCenterBox(const char* title, Color titleCol, vector<string>& lines) {
    int bw = 520, bh = 110 + (int)lines.size() * 30;
    int bx = AREA_W / 2 - bw / 2, by = SCREEN_H / 2 - bh / 2;
    DrawRectangle(0, 0, AREA_W, SCREEN_H, Fade(BLACK, 0.55f));
    DrawRectangle(bx, by, bw, bh, PANEL_COL);
    DrawRectangleLinesEx(Rectangle{ (float)bx, (float)by, (float)bw, (float)bh }, 2, titleCol);
    DrawText(title, AREA_W / 2 - MeasureText(title, 40) / 2, by + 24, 40, titleCol);
    for (int i = 0; i < (int)lines.size(); i++) {
        const char* t = lines[i].c_str();
        DrawText(t, AREA_W / 2 - MeasureText(t, 20) / 2, by + 86 + i * 30, 20, RAYWHITE);
    }
}

// simple button, returns true when clicked
bool button(Rectangle r, const char* text) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? Color{ 60, 70, 40, 255 } : PANEL_COL);
    DrawRectangleLinesEx(r, 2, hover ? PLAYER_COL : Fade(WALL_COL, 0.5f));
    int tw = MeasureText(text, 24);
    DrawText(text, (int)(r.x + r.width / 2 - tw / 2), (int)(r.y + r.height / 2 - 12), 24,
             hover ? PLAYER_COL : RAYWHITE);
    return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

void drawMenu(bool& quit) {
    // a maze keeps building itself in the background
    drawMazeGrid(menuMaze, 20, 0, 0, true, 0.35f);

    const char* title = "MAZE RUNNER";
    DrawText(title, SCREEN_W / 2 - MeasureText(title, 72) / 2 + 4, 134, 72, BLACK);
    DrawText(title, SCREEN_W / 2 - MeasureText(title, 72) / 2, 130, 72, PLAYER_COL);
    const char* sub = "escape the maze before the monster gets you";
    DrawText(sub, SCREEN_W / 2 - MeasureText(sub, 22) / 2, 215, 22, RAYWHITE);
    const char* best = TextFormat("High score: %d", highScore);
    DrawText(best, SCREEN_W / 2 - MeasureText(best, 20) / 2, 250, 20, GOLD);

    float bx = SCREEN_W / 2.0f - 130;
    if (button(Rectangle{ bx, 320, 260, 56 }, "PLAY")) newGame();
    if (button(Rectangle{ bx, 392, 260, 56 }, "HOW TO PLAY")) state = HOWTO;
    if (button(Rectangle{ bx, 464, 260, 56 }, "QUIT")) quit = true;

    const char* foot = "DSA Project  |  Union-Find + Quadtree + A*  |  ENTER to play";
    DrawText(foot, SCREEN_W / 2 - MeasureText(foot, 18) / 2, SCREEN_H - 40, 18, GRAY);
}

void drawHowTo() {
    drawMazeGrid(menuMaze, 20, 0, 0, true, 0.2f);
    DrawRectangle(150, 70, SCREEN_W - 300, SCREEN_H - 140, Fade(PANEL_COL, 0.95f));
    int x = 190, y = 100;
    DrawText("HOW TO PLAY", x, y, 40, PLAYER_COL); y += 60;
    DrawText("- Move with the arrow keys or WASD.", x, y, 20, RAYWHITE); y += 30;
    DrawText("- Collect all the keys, then reach the EXIT in the bottom right.", x, y, 20, RAYWHITE); y += 30;
    DrawText("- Coins = +10, keys = +50, finishing fast = time bonus.", x, y, 20, RAYWHITE); y += 30;
    DrawText("- Red spikes cost a life. Blue snowflakes freeze the monsters.", x, y, 20, RAYWHITE); y += 30;
    DrawText("- Press H for a hint path (costs 20 points).", x, y, 20, RAYWHITE); y += 50;

    DrawText("WHAT IS GOING ON INSIDE (press TAB in game)", x, y, 24, YELLOW); y += 40;
    DrawText("Union-Find: every level the maze is built with Kruskal's algorithm.", x, y, 20, SKYBLUE); y += 26;
    DrawText("   Colours = sets. A wall is only removed if it joins two different sets.", x, y, 18, LIGHTGRAY); y += 36;
    DrawText("Quadtree: splits the map into boxes so collision checks stay small.", x, y, 20, GREEN); y += 26;
    DrawText("   Only objects in boxes near the player are checked.", x, y, 18, LIGHTGRAY); y += 36;
    DrawText("A*: monsters find the shortest path to you every time they reach a cell.", x, y, 20, ORANGE); y += 26;
    DrawText("   Blue = open list, orange = closed list, red = path.", x, y, 18, LIGHTGRAY); y += 50;

    DrawText("Press ENTER or ESC to go back", x, y, 20, GRAY);
}

// ---------------- main ----------------
int main() {
    srand((unsigned)time(0));

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Maze Runner - DSA Project");
    SetExitKey(KEY_NULL);   // ESC is used for pause, not for closing
    SetTargetFPS(60);

    loadHighScore();
    menuMaze.create(60, 38);

    bool quit = false;
    while (!WindowShouldClose() && !quit) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        if (IsKeyPressed(KEY_TAB)) visualMode = !visualMode;

        // ----- update -----
        if (state == MENU || state == HOWTO) {
            for (int i = 0; i < 12; i++) menuMaze.step();
            if (menuMaze.done) {
                menuTimer += dt;
                if (menuTimer > 2.0f) {
                    menuMaze.create(60, 38);
                    menuTimer = 0;
                }
            }
            if (state == MENU && IsKeyPressed(KEY_ENTER)) newGame();
            else if (state == HOWTO && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE))) state = MENU;
        } else if (state == BUILDING) {
            // slower in algorithm view so you can actually watch it
            int stepsPerFrame = (int)maze.walls.size() / (visualMode ? 400 : 100) + 1;
            for (int i = 0; i < stepsPerFrame; i++) maze.step();
            if (IsKeyPressed(KEY_SPACE)) maze.finishAll();
            if (maze.done) setupObjects();
        } else if (state == PLAYING) {
            updatePlaying(dt);
        } else if (state == PAUSED) {
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) state = PLAYING;
            if (IsKeyPressed(KEY_Q)) state = MENU;
        } else if (state == LEVEL_DONE) {
            if (IsKeyPressed(KEY_ENTER)) {
                level++;
                startLevel();
            }
        } else if (state == GAME_OVER) {
            if (IsKeyPressed(KEY_ENTER)) state = MENU;
        }

        // ----- draw -----
        BeginDrawing();
        ClearBackground(BG_COL);

        if (state == MENU) {
            drawMenu(quit);
        } else if (state == HOWTO) {
            drawHowTo();
        } else if (state == BUILDING) {
            drawMazeGrid(maze, cellSize, offX, offY, true, 1.0f);
            drawLastWall();
            const char* t = TextFormat("Building level %d with Kruskal + Union-Find...  %d sets left",
                                       level, maze.uf.getSets());
            DrawText(t, AREA_W / 2 - MeasureText(t, 20) / 2, 16, 20, RAYWHITE);
            const char* t2 = "green = wall removed   red = rejected (would make a loop)   SPACE = skip";
            DrawText(t2, AREA_W / 2 - MeasureText(t2, 16) / 2, SCREEN_H - 30, 16, LIGHTGRAY);
            drawPanel();
        } else {
            drawGameScene();
            drawPanel();
            if (state == PAUSED) {
                vector<string> lines = { "P / ESC  -  resume", "Q  -  quit to menu" };
                drawCenterBox("PAUSED", RAYWHITE, lines);
            } else if (state == LEVEL_DONE) {
                vector<string> lines = {
                    TextFormat("Time: %.1f seconds", levelTime),
                    TextFormat("Level bonus: +%d", levelBonus),
                    TextFormat("Score: %d", score),
                    "Press ENTER for the next level"
                };
                drawCenterBox(TextFormat("LEVEL %d CLEARED!", level), PLAYER_COL, lines);
            } else if (state == GAME_OVER) {
                vector<string> lines;
                lines.push_back(TextFormat("You reached level %d", level));
                lines.push_back(TextFormat("Final score: %d", score));
                if (newHigh) lines.push_back("NEW HIGH SCORE!");
                lines.push_back("Press ENTER to go to the menu");
                drawCenterBox("GAME OVER", RED, lines);
            }
        }

        EndDrawing();
    }

    delete tree;
    CloseWindow();
    return 0;
}
