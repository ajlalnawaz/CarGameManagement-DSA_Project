#pragma once
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include "Queue.h"
#include "Stack.h"
#include "UI.h"
using namespace std;

// ============================================================================
//  Graph  -  a race track.  Every cell is a Node with up to 4 links (left, right,
//  top, bottom).  A missing link is a wall.
// ============================================================================
class Graph {
public:
    Node*** nodes;          // 2D dynamic array of Node pointers
    int rows;
    int cols;
    Queue queue;            // linked-list queue used by Dijkstra / BFS
    StringStack shortestPathStack;   // linked-list stack holding the path directions

    // cached positions (so we never have to scan the whole grid to find them)
    int startR, startC, finishR, finishC, carR, carC;

    long long lastVisited;  // nodes touched by the last search (statistics of the last search)

    Graph(int r, int c) : rows(r), cols(c) {
        startR = startC = finishR = finishC = carR = carC = 0;
        lastVisited = 0;
        nodes = new Node * *[rows];
        for (int i = 0; i < rows; ++i) {
            nodes[i] = new Node * [cols];
            for (int j = 0; j < cols; ++j) {
                nodes[i][j] = new Node(0);
                nodes[i][j]->row = i;
                nodes[i][j]->col = j;
            }
        }
        setVariables();
        connectNodes();
    }

    ~Graph() {
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < cols; ++j) delete nodes[i][j];
            delete[] nodes[i];
        }
        delete[] nodes;
    }

    // Keeps generating mazes until one has a path from S to F.  Caller owns the result.
    static Graph* createSolvable(int r, int c) {
        while (true) {
            Graph* g = new Graph(r, c);
            if (g->dijkstra()) return g;
            delete g;
        }
    }

    /*
    Loops through every node. Each node randomly gets 1-4 edge attempts toward a
    neighbour. Edges are bidirectional and never leave the grid.  O(rows*cols)
    */
    void connectNodes() {
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < cols; ++j) {
                int numEdges = rand() % 4 + 1;
                for (int k = 0; k < numEdges; ++k) {
                    int direction = rand() % 4;
                    switch (direction) {
                    case 0: // left
                        if (j > 0 && nodes[i][j]->left == NULL) {
                            nodes[i][j]->left = nodes[i][j - 1];
                            nodes[i][j - 1]->right = nodes[i][j];
                        }
                        break;
                    case 1: // right
                        if (j < cols - 1 && nodes[i][j]->right == NULL) {
                            nodes[i][j]->right = nodes[i][j + 1];
                            nodes[i][j + 1]->left = nodes[i][j];
                        }
                        break;
                    case 2: // top
                        if (i > 0 && nodes[i][j]->top == NULL) {
                            nodes[i][j]->top = nodes[i - 1][j];
                            nodes[i - 1][j]->bottom = nodes[i][j];
                        }
                        break;
                    case 3: // bottom
                        if (i < rows - 1 && nodes[i][j]->bottom == NULL) {
                            nodes[i][j]->bottom = nodes[i + 1][j];
                            nodes[i + 1][j]->top = nodes[i][j];
                        }
                        break;
                    }
                }
            }
        }
    }

    /*
    Start (-1) goes on the left column, Finish (-2) on the right column.
    Obstacles (-3) and power-ups (-4) are scattered over the inner columns,
    so they can never overlap the start or the finish.
    */
    void setVariables() {
        startR = rand() % rows;
        startC = 0;
        nodes[startR][startC]->value = -1;
        nodes[startR][startC]->car = true;
        carR = startR; carC = startC;

        finishR = rand() % rows;
        finishC = cols - 1;
        nodes[finishR][finishC]->value = -2;

        int items = (int)(rows / 2.5);
        int inner = cols - 2;               // columns 1 .. cols-2
        if (inner < 1) inner = 1;

        for (int i = 0; i < items; i++) {   // obstacles
            int r = rand() % rows, c = 1 + rand() % inner;
            nodes[r][c]->value = -3;
        }
        for (int i = 0; i < items; i++) {   // power-ups (never on an obstacle)
            int r, c;
            do { r = rand() % rows; c = 1 + rand() % inner; } while (nodes[r][c]->value != 0);
            nodes[r][c]->value = -4;
        }

        for (int i = 0; i < rows; ++i)      // remember the generated layout
            for (int j = 0; j < cols; ++j)
                nodes[i][j]->baseValue = nodes[i][j]->value;
    }

    // Puts the car back on the start cell and restores consumed power-ups.
    void resetRun() {
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < cols; ++j) {
                nodes[i][j]->value = nodes[i][j]->baseValue;
                nodes[i][j]->car = false;
            }
        carR = startR; carC = startC;
        nodes[carR][carC]->car = true;
    }

    // ------------------------------------------------------------------------
    //  Drawing.  (ox, oy) is the top-left corner on screen.
    //  Each node uses 4 columns and 2 rows:  "S---"  and  "|   "
    // ------------------------------------------------------------------------
    void printGraph(int ox = 0, int oy = 0) {
        for (int i = 0; i < rows; ++i) {
            ui::gotoxy(ox, oy + i * 2);
            for (int j = 0; j < cols; ++j) {
                Node* n = nodes[i][j];
                if (n->car) {
                    // car: black letter on a bright background so it always stands out
                    if (n->value == -3)      ui::setColor(0xC0);   // on obstacle  -> red box
                    else if (n->value == -2) ui::setColor(0xD0);   // on finish    -> magenta box
                    else                     ui::setColor(0xE0);   // normal       -> yellow box
                    cout << 'C';
                }
                else if (n->value == -1) { ui::setColor(C_LCYAN);    cout << 'S'; }
                else if (n->value == -2) { ui::setColor(C_LMAGENTA); cout << 'F'; }
                else if (n->value == -3) { ui::setColor(C_LRED);     cout << 'O'; }
                else if (n->value == -4) { ui::setColor(C_LGREEN);   cout << 'P'; }
                else                     { ui::setColor(C_GRAY);     cout << DOT; }

                ui::setColor(C_GRAY);
                if (j < cols - 1) {
                    if (n->right != nullptr) cout << LINE_H << LINE_H << LINE_H;
                    else                     cout << "   ";
                }
            }
            if (i < rows - 1) {
                ui::gotoxy(ox, oy + i * 2 + 1);
                ui::setColor(C_GRAY);
                for (int j = 0; j < cols; ++j) {
                    cout << (nodes[i][j]->bottom != nullptr ? LINE_V : ' ');
                    if (j < cols - 1) cout << "   ";
                }
            }
        }
        ui::setColor(C_WHITE);
    }

    int drawnWidth() const { return cols * 4 - 3; }
    int drawnHeight() const { return rows * 2 - 1; }

    // ------------------------------------------------------------------------
    //  Shortest path.  All edges cost 1, so this "Dijkstra" with a FIFO queue
    //  behaves exactly like Breadth-First Search: every node enters the queue a
    //  single time.   Time O(V + E)   Space O(V)
    // ------------------------------------------------------------------------
    void resetDistances() {
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < cols; ++j) nodes[i][j]->distance = 9999;
    }

    bool dijkstra() {
        resetDistances();
        lastVisited = 0;
        while (!queue.isEmpty()) queue.dequeue();

        nodes[startR][startC]->distance = 0;
        queue.enqueue(nodes[startR][startC]);
        while (!queue.isEmpty()) {
            Node* current = queue.dequeue();
            lastVisited++;
            updateDistance(current->left, current);
            updateDistance(current->right, current);
            updateDistance(current->top, current);
            updateDistance(current->bottom, current);
        }
        return nodes[finishR][finishC]->distance != 9999;
    }

    void updateDistance(Node* neighbor, Node* current) {
        if (neighbor != nullptr) {
            int newDistance = current->distance + 1;   // every edge has weight 1
            if (newDistance < neighbor->distance) {
                neighbor->distance = newDistance;
                queue.enqueue(neighbor);
            }
        }
    }

    void findStartNode(int& row, int& col) { row = startR; col = startC; }
    void findFinishNode(int& row, int& col) { row = finishR; col = finishC; }
    void findCarNode(int& row, int& col) { row = carR; col = carC; }

    // Moves the car one step.  Returns true only if the car really moved
    // (false = there is a wall in that direction).
    bool MoveCar(const string& Direction) {
        Node* cur = nodes[carR][carC];
        Node* target = nullptr;
        if (Direction == "up")         target = cur->top;
        else if (Direction == "down")  target = cur->bottom;
        else if (Direction == "left")  target = cur->left;
        else if (Direction == "right") target = cur->right;

        if (target == nullptr) return false;
        cur->car = false;
        target->car = true;
        carR = target->row;
        carC = target->col;
        return true;
    }

    void findShortestPath() {
        if (!dijkstra()) {
            cout << "No path found from start to finish.\n";
            return;
        }
        reconstructPath(finishR, finishC);
    }

    // Walks back from the finish to the start following distance-1 neighbours and
    // pushes the direction needed to go FORWARD, so the stack top = first move.
    void reconstructPath(int row, int col) {
        shortestPathStack.clear();
        while (row != startR || col != startC) {
            Node* current = nodes[row][col];
            if (current->left != nullptr && current->left->distance == current->distance - 1) {
                shortestPathStack.push("right"); col--;
            }
            else if (current->right != nullptr && current->right->distance == current->distance - 1) {
                shortestPathStack.push("left"); col++;
            }
            else if (current->top != nullptr && current->top->distance == current->distance - 1) {
                shortestPathStack.push("down"); row--;
            }
            else if (current->bottom != nullptr && current->bottom->distance == current->distance - 1) {
                shortestPathStack.push("up"); row++;
            }
            else break;   // should never happen, protects against an endless loop
        }
    }

    int shortestPathSteps() { return nodes[finishR][finishC]->distance; }

    // ------------------------------------------------------------------------
    //  Depth-first search solvers (used to compare solvers).
    //  They find *a* path, not necessarily the shortest one.   O(V + E)
    // ------------------------------------------------------------------------
    void clearVisited() {
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < cols; ++j) nodes[i][j]->visited = false;
    }

    // RECURSIVE version: the call stack remembers where to backtrack to.
    bool dfsRecursive(Node* n, int depth, long long& visitedCount, int& pathLen) {
        n->visited = true;
        visitedCount++;
        if (n->value == -2) { pathLen = depth; return true; }
        Node* nb[4] = { n->right, n->bottom, n->left, n->top };
        for (int k = 0; k < 4; ++k)
            if (nb[k] != nullptr && !nb[k]->visited)
                if (dfsRecursive(nb[k], depth + 1, visitedCount, pathLen)) return true;
        return false;                                   // dead end -> backtrack
    }

    bool solveDfsRecursive(long long& visitedCount, int& pathLen) {
        clearVisited();
        visitedCount = 0; pathLen = -1;
        return dfsRecursive(nodes[startR][startC], 0, visitedCount, pathLen);
    }

    // ITERATIVE version: an explicit array-based stack replaces the call stack.
    bool solveDfsIterative(long long& visitedCount, int& pathLen) {
        clearVisited();
        visitedCount = 0; pathLen = -1;
        ArrayStack<Node*> nodeStack;
        ArrayStack<int> depthStack;
        nodeStack.push(nodes[startR][startC]);
        depthStack.push(0);
        while (!nodeStack.isEmpty()) {
            Node* n; int d;
            nodeStack.pop(n); depthStack.pop(d);
            if (n->visited) continue;
            n->visited = true;
            visitedCount++;
            if (n->value == -2) { pathLen = d; return true; }
            Node* nb[4] = { n->top, n->left, n->bottom, n->right };
            for (int k = 0; k < 4; ++k)
                if (nb[k] != nullptr && !nb[k]->visited) {
                    nodeStack.push(nb[k]);
                    depthStack.push(d + 1);
                }
        }
        return false;
    }

    // ------------------------------------------------------------------------
    bool isAtFinish() { return carR == finishR && carC == finishC; }
    bool isAtObstacle() { return nodes[carR][carC]->value == -3; }
    bool isAtPowerup() { return nodes[carR][carC]->value == -4; }
    void consumePowerup() { if (isAtPowerup()) nodes[carR][carC]->value = 0; }

private:
    Graph(const Graph&);
    Graph& operator=(const Graph&);
};
