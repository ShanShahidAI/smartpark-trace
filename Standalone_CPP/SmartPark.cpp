#include <iostream>
#include <string>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <fstream>
#include <ctime>
using namespace std;

// ============================================================
// SMARTPARK TRACE - STANDALONE DSA FINAL PROJECT
// RIPHAH INTERNATIONAL UNIVERSITY, ISLAMABAD
// Sir Mueed Ahmad | AI-3-1
// Muhammad Salman (72373) | Shaheryar Khan (72775) | Shan (72387)
// One .cpp file | Raw Arrays & Pointers | No STL Containers
// ============================================================

// ============================================================
// MODULE 1: SIMPLE SCREEN, INPUT AND TIME FUNCTIONS
// ============================================================
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H";
#endif
}
void pauseScreen() {
    cout << "\nPress Enter to return to Admin Menu...";
    string temp;
    getline(cin, temp);
}
string ask(string label) {
    string value;
    cout << label;
    if (!getline(cin, value)) exit(0);
    return value;
}
int askInt(string label, int lowest, int highest) {
    while (true) {
        string s = ask(label);
        if (s.empty()) return lowest;
        // Read digits only; stop before the number can exceed the maximum.
        int n = 0;
        bool valid = true;
        for (char ch : s) {
            if (ch < '0' || ch > '9') { valid = false; break; }
            int digit = ch - '0';
            if (n > highest / 10 || (n == highest / 10 && digit > highest % 10)) {
                valid = false; break;
            }
            n = n * 10 + digit;
        }
        if (valid && n >= lowest) return n;
        cout << "Invalid input. Choose " << lowest << " to " << highest << ".\n";
    }
}
void makeUpper(string& s) {
    for (int i = 0; i < (int)s.size(); i++) s[i] = (char)toupper((unsigned char)s[i]);
}
string upperCopy(string s) { makeUpper(s); return s; }
void createDataFolder() {
#ifdef _WIN32
    system("if not exist data mkdir data >nul 2>nul");
#else
    system("mkdir -p data >/dev/null 2>&1");
#endif
}
long long nowSeconds() { return (long long)time(NULL); }

// Convert time safely for Visual Studio and other C++ compilers.
tm getLocalTime(time_t value) {
    tm result = {};
#ifdef _WIN32
    localtime_s(&result, &value);     // Visual Studio: no C4996 error
#else
    tm* p = localtime(&value);
    if (p != NULL) result = *p;
#endif
    return result;
}

string dateText(long long sec) {
    if (sec <= 0) return "-";
    time_t raw = (time_t)sec;
    tm d = getLocalTime(raw);
    char buf[64];
    strftime(buf, sizeof(buf), "%d %b %Y, %I:%M:%S %p", &d);
    return string(buf);
}
int billableHours(long long seconds) {
    if (seconds < 0) return 0;
    int hours = (int)((seconds + 3599) / 3600);
    if (hours < 1) return 1;
    return hours;
}
string ticketLabel(int ticket) {
    string digits = to_string(ticket);
    while (digits.size() < 8) digits = "0" + digits;
    return "SP-" + digits;
}
int ticketValue(string label) {
    int p = (int)label.find_last_of('-');
    if (p < 0) return atoi(label.c_str());
    return atoi(label.substr(p + 1).c_str());
}
void line() { cout << string(78, '-') << "\n"; }

// ============================================================
// MODULE 2: STRUCTURES, FIXED ARRAYS AND GLOBAL DATA
// ============================================================
const int MAX_SLOTS = 240;
const int MAX_VERTICES = 310;
const int MAX_HOLDS = 100;
const int MAX_GROUPS = 200;
const int MAX_STACK = 100;
const string DATA_FILE = "data/cpp_state.txt";
const string RATE_FILE = "data/parking_rates.txt";
string typeName[11] = {
    "Car", "Motorcycle", "Van", "Emergency", "Sedan", "SUV",
    "Sports Car", "Pickup", "Bus", "Taxi", "Truck"
};
int hourlyRate[11] = { 100,50,150,100,100,130,180,150,220,100,250 };
int neededSize[11] = { 2,1,3,2,2,3,2,3,3,2,3 };
int floorsCount = 2, slotsEachFloor = 6, slotCount = 0;
int nextTicket = 1, served = 0, nextGroup = 1;
long long revenue = 0;
bool emergencyOn = false;
char emergencyBuilding = '-';
string lastRecovery = "";

struct Vehicle {
    int ticket, type, priority, floorPreference, hours, fee;
    string plate, owner, slot, buildingPreference;
    string entryText, exitText;
    long long entryEpoch, exitEpoch, durationSeconds;
};
struct Slot {
    string id, note;
    char building;
    int floor, number, size, restriction, ticket;
};
struct Node { Vehicle v; Node* next; };                 // Singly Linked List
struct QNode { Vehicle v; QNode* next; };               // Priority Waiting Queue
struct HNode { Vehicle v; HNode* prev; HNode* next; };  // Doubly History List
struct CNode { int slotIndex; CNode* next; };           // Circular Slot List
struct Tree { int ticket, height; Tree* left; Tree* right; };
struct PlateTree { string plate; int ticket, height; PlateTree* left; PlateTree* right; };
struct Hold { bool active; string plate, owner, building, slot, path; int type, floor; };
struct Group {
    string id, plate[4], owner[4], building;
    int type[4], floor, count;
    bool vip;
};
struct GroupNode { Group group; GroupNode* next; };
struct TreeEvent { char operation; int ticket; string plate; };

Slot slots[MAX_SLOTS];
Node* parkedHead = NULL;
QNode* waitingFront = NULL;
HNode* historyHead = NULL;
CNode* circularHead = NULL;
CNode* circularCurrent = NULL;
Tree* bstRoot = NULL;
Tree* avlRoot = NULL;
PlateTree* plateRoot = NULL;
Hold holds[MAX_HOLDS];
GroupNode* groupFront = NULL;
Vehicle recentExit[MAX_STACK];
int stackTop = -1;
TreeEvent events[15000];
int eventCount = 0;

int typeIndex(string name) {
    for (int i = 0; i < 11; i++) if (typeName[i] == name) return i;
    return -1;
}
void showTypes() {
    for (int i = 0; i < 11; i++) cout << setw(2) << i + 1 << ". " << typeName[i] << "\n";
}
int selectType() { showTypes(); return askInt("Vehicle type (1-11): ", 1, 11) - 1; }
Vehicle blankVehicle() {
    Vehicle v = {}; // All numbers start at 0; strings start empty.
    return v;
}
int priorityOf(Vehicle v) {
    if (v.type == 3) return 3; // Emergency
    if (v.priority) return 2; // VIP
    return 1;                // Normal
}
string priorityText(Vehicle v) {
    if (priorityOf(v) == 3) return "Emergency";
    if (priorityOf(v) == 2) return "VIP";
    return "Normal";
}
void printVehicle(Vehicle v) {
    cout << left << setw(14) << ticketLabel(v.ticket)
        << setw(16) << v.plate << setw(15) << typeName[v.type]
        << setw(19) << v.owner.substr(0, 18)
        << setw(12) << (v.slot.empty() ? "WAITING" : v.slot) << "\n";
}
void vehicleHeader() {
    cout << left << setw(14) << "Ticket" << setw(16) << "Number"
        << setw(15) << "Type" << setw(19) << "Owner" << setw(12) << "Slot" << "\n";
    line();
}
int occupiedCount() { int n = 0; for (int i = 0; i < slotCount; i++)if (slots[i].ticket > 0)n++; return n; }
int waitingCount() { int n = 0; for (QNode* p = waitingFront; p; p = p->next)n++; for (GroupNode* g = groupFront; g; g = g->next)n += g->group.count; return n; }

// ============================================================
// MODULE 3: SINGLE LINKED LIST, QUEUE, HISTORY AND STACK
// ============================================================
Node* findParked(string plate) {
    plate = upperCopy(plate);
    for (Node* p = parkedHead; p; p = p->next)if (p->v.plate == plate)return p;
    return NULL;
}
QNode* findWaiting(string plate) {
    plate = upperCopy(plate);
    for (QNode* p = waitingFront; p; p = p->next)if (p->v.plate == plate)return p;
    return NULL;
}
bool duplicatePlate(string plate) {
    if (findParked(plate) || findWaiting(plate))return true;
    for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active && holds[i].plate == plate)return true;
    for (GroupNode* p = groupFront; p; p = p->next)
        for (int j = 0; j < p->group.count; j++)if (p->group.plate[j] == plate)return true;
    return false;
}
void addParkedNode(Vehicle v) {
    Node* p = new Node; p->v = v; p->next = parkedHead; parkedHead = p;
}
Vehicle removeParkedNode(string plate) {
    Vehicle empty = blankVehicle();
    Node* p = parkedHead, * previous = NULL;
    while (p && p->v.plate != plate) { previous = p; p = p->next; }
    if (!p)return empty;
    if (previous)previous->next = p->next; else parkedHead = p->next;
    Vehicle result = p->v; delete p; return result;
}
void enqueue(Vehicle v) {                  // Sorted by priority, FIFO on ties
    QNode* p = new QNode; p->v = v; p->next = NULL;
    if (waitingFront == NULL || priorityOf(v) > priorityOf(waitingFront->v)) {
        p->next = waitingFront; waitingFront = p; return;
    }
    QNode* q = waitingFront;
    while (q->next && priorityOf(q->next->v) >= priorityOf(v))q = q->next;
    p->next = q->next; q->next = p;
}
void removeQueueNode(QNode* target, QNode* previous) {
    if (previous)previous->next = target->next; else waitingFront = target->next;
    delete target;
}
void addHistory(Vehicle v) {
    HNode* p = new HNode; p->v = v; p->prev = NULL; p->next = historyHead;
    if (historyHead)historyHead->prev = p;
    historyHead = p;
    if (stackTop < MAX_STACK - 1)recentExit[++stackTop] = v;
    else { for (int i = 1; i < MAX_STACK; i++)recentExit[i - 1] = recentExit[i]; recentExit[MAX_STACK - 1] = v; }
}
// Delete each circular node once, then rebuild the ring when layout changes.
void clearCircle() {
    if (!circularHead) return;
    CNode* p = circularHead->next;
    while (p != circularHead) {
        CNode* next = p->next;
        delete p;
        p = next;
    }
    delete circularHead;
    circularHead = NULL;
    circularCurrent = NULL;
}
void makeCircle() {
    clearCircle();
    CNode* last = NULL;
    for (int i = 0; i < slotCount; i++) {
        CNode* p = new CNode; p->slotIndex = i; p->next = NULL;
        if (!circularHead)circularHead = p; else last->next = p;
        last = p;
    }
    if (last)last->next = circularHead;
    circularCurrent = circularHead;
}
void showCircle() {
    if (!circularHead) { cout << "Empty parking circle.\n"; return; }
    CNode* p = circularHead;
    for (int i = 0; i < slotCount && i < 20; i++) {
        cout << slots[p->slotIndex].id << " -> "; p = p->next;
    }
    cout << "... repeat\n";
    cout << "Next inspection: " << slots[circularCurrent->slotIndex].id << "\n";
    circularCurrent = circularCurrent->next;
}

// ============================================================
// MODULE 4: LIVE BST (Binary Search Tree) AND AVL TREE
// ============================================================
Tree* newTree(int ticket) { Tree* p = new Tree; p->ticket = ticket; p->height = 1; p->left = NULL; p->right = NULL; return p; }
int treeHeight(Tree* p) { return p ? p->height : 0; }
void updateHeight(Tree* p) { if (p) { int a = treeHeight(p->left), b = treeHeight(p->right); p->height = 1 + (a > b ? a : b); } }
int treeBalance(Tree* p) { return p ? treeHeight(p->left) - treeHeight(p->right) : 0; }
Tree* rotateRight(Tree* y) { Tree* x = y->left; Tree* t = x->right; x->right = y; y->left = t; updateHeight(y); updateHeight(x); return x; }
Tree* rotateLeft(Tree* x) { Tree* y = x->right; Tree* t = y->left; y->left = x; x->right = t; updateHeight(x); updateHeight(y); return y; }
Tree* insertBST(Tree* p, int x) { if (!p)return newTree(x); if (x < p->ticket)p->left = insertBST(p->left, x); else if (x > p->ticket)p->right = insertBST(p->right, x); return p; }
// AVL: update height, then apply LL, LR, RR or RL rotation.
Tree* balanceAVL(Tree* p) {
    updateHeight(p);
    int balance = treeBalance(p);
    if (balance > 1) {
        if (treeBalance(p->left) < 0) p->left = rotateLeft(p->left);
        return rotateRight(p);
    }
    if (balance < -1) {
        if (treeBalance(p->right) > 0) p->right = rotateRight(p->right);
        return rotateLeft(p);
    }
    return p;
}
Tree* insertAVL(Tree* p, int x) {
    if (!p)return newTree(x);
    if (x < p->ticket)p->left = insertAVL(p->left, x);
    else if (x > p->ticket)p->right = insertAVL(p->right, x);
    else return p;
    return balanceAVL(p);
}
Tree* minimumTree(Tree* p) { while (p && p->left)p = p->left; return p; }
Tree* deleteBST(Tree* p, int x) {
    if (!p)return NULL;
    if (x < p->ticket)p->left = deleteBST(p->left, x);
    else if (x > p->ticket)p->right = deleteBST(p->right, x);
    else {
        if (!p->left) { Tree* t = p->right; delete p; return t; }
        if (!p->right) { Tree* t = p->left; delete p; return t; }
        Tree* t = minimumTree(p->right); p->ticket = t->ticket; p->right = deleteBST(p->right, t->ticket);
    }
    return p;
}
Tree* deleteAVL(Tree* p, int x) {
    if (!p)return NULL;
    if (x < p->ticket)p->left = deleteAVL(p->left, x);
    else if (x > p->ticket)p->right = deleteAVL(p->right, x);
    else {
        if (!p->left || !p->right) { Tree* t = p->left ? p->left : p->right; delete p; return t; }
        Tree* t = minimumTree(p->right); p->ticket = t->ticket; p->right = deleteAVL(p->right, t->ticket);
    }
    return balanceAVL(p);
}
int searchTree(Tree* p, int key, bool showPath) {
    int count = 0;
    while (p) {
        count++; if (showPath)cout << p->ticket << (p->ticket == key ? "\n" : " -> ");
        if (p->ticket == key)return count;
        if (key < p->ticket)p = p->left; else p = p->right;
    }
    if (showPath)cout << "NOT FOUND\n";
    return -count;
}
void inorder(Tree* p) { if (!p)return; inorder(p->left); cout << p->ticket << " "; inorder(p->right); }
void preorder(Tree* p) { if (!p)return; cout << p->ticket << " "; preorder(p->left); preorder(p->right); }
void postorder(Tree* p) { if (!p)return; postorder(p->left); postorder(p->right); cout << p->ticket << " "; }
void drawTree(Tree* p, int indent = 0) { if (!p)return; drawTree(p->right, indent + 5); cout << string(indent, ' ') << p->ticket << "\n"; drawTree(p->left, indent + 5); }
void deleteWholeTree(Tree* p) { if (!p)return; deleteWholeTree(p->left); deleteWholeTree(p->right); delete p; }
void treeEvent(char action, int ticket, string plate) {
    if (eventCount < 15000) { events[eventCount].operation = action; events[eventCount].ticket = ticket; events[eventCount].plate = plate; eventCount++; }
}
void addTreeIndexes(Vehicle v) { bstRoot = insertBST(bstRoot, v.ticket); avlRoot = insertAVL(avlRoot, v.ticket); treeEvent('I', v.ticket, v.plate); }
void removeTreeIndexes(Vehicle v) { bstRoot = deleteBST(bstRoot, v.ticket); avlRoot = deleteAVL(avlRoot, v.ticket); treeEvent('D', v.ticket, v.plate); }

// ============================================================
// MODULE 5: AVL TREE FOR VEHICLE NUMBER PLATES (FIND MY CAR)
// ============================================================
int plateHeight(PlateTree* p) { return p ? p->height : 0; }
void plateUpdate(PlateTree* p) { int l = plateHeight(p->left), r = plateHeight(p->right); p->height = 1 + (l > r ? l : r); }
int plateBalance(PlateTree* p) { return p ? plateHeight(p->left) - plateHeight(p->right) : 0; }
PlateTree* plateRight(PlateTree* y) { PlateTree* x = y->left; PlateTree* t = x->right; x->right = y; y->left = t; plateUpdate(y); plateUpdate(x); return x; }
PlateTree* plateLeft(PlateTree* x) { PlateTree* y = x->right; PlateTree* t = y->left; y->left = x; x->right = t; plateUpdate(x); plateUpdate(y); return y; }
PlateTree* insertPlate(PlateTree* p, string plate, int ticket) {
    if (!p) { p = new PlateTree; p->plate = plate; p->ticket = ticket; p->height = 1; p->left = NULL; p->right = NULL; return p; }
    if (plate < p->plate)p->left = insertPlate(p->left, plate, ticket);
    else if (plate > p->plate)p->right = insertPlate(p->right, plate, ticket);
    else { p->ticket = ticket; return p; }
    plateUpdate(p);
    if (plateBalance(p) > 1) { if (plate > p->left->plate)p->left = plateLeft(p->left); return plateRight(p); }
    if (plateBalance(p) < -1) { if (plate < p->right->plate)p->right = plateRight(p->right); return plateLeft(p); }
    return p;
}
void deleteWholePlate(PlateTree* p) { if (!p)return; deleteWholePlate(p->left); deleteWholePlate(p->right); delete p; }
void rebuildPlateAVL() { deleteWholePlate(plateRoot); plateRoot = NULL; for (Node* p = parkedHead; p; p = p->next)plateRoot = insertPlate(plateRoot, p->v.plate, p->v.ticket); }
int findPlateTicket(string plate, int& comparisons) {
    comparisons = 0; PlateTree* p = plateRoot; plate = upperCopy(plate);
    while (p) {
        comparisons++; if (plate == p->plate)return p->ticket;
        if (plate < p->plate)p = p->left; else p = p->right;
    }
    return 0;
}

// ============================================================
// MODULE 6: GRAPH CLASS - RAW ARRAY, BFS, DFS AND ROAD BLOCKS
// ============================================================
class ParkingGraph {
public:
    string name[MAX_VERTICES];
    int road[MAX_VERTICES][MAX_VERTICES];
    int closed[MAX_VERTICES][MAX_VERTICES];
    int totalNodes;

    ParkingGraph() { totalNodes = 0; }
    int node(string id) {
        for (int i = 0; i < totalNodes; i++)if (name[i] == id)return i;
        if (totalNodes >= MAX_VERTICES)return -1;
        name[totalNodes] = id; return totalNodes++;
    }
    int existing(string id) {
        for (int i = 0; i < totalNodes; i++)if (name[i] == id)return i;
        return -1;
    }
    void addEdge(string a, string b) {
        int x = node(a), y = node(b);
        if (x < 0 || y < 0)return;
        road[x][y] = road[y][x] = 1;
    }
    void build() {
        totalNodes = 0;
        for (int i = 0; i < MAX_VERTICES; i++)for (int j = 0; j < MAX_VERTICES; j++) {
            road[i][j] = 0; closed[i][j] = 0;
        }
        node("ENTRY");
        addEdge("PED", "ENTRY");
        for (char b = 'A'; b <= 'C'; b++) {
            string letter(1, b);
            string gate = "G-" + letter;
            addEdge("ENTRY", gate);
            addEdge(gate, "EXIT-" + letter);
            addEdge(gate, letter + "-F1");
            for (int f = 2; f <= floorsCount; f++)
                addEdge(letter + "-F" + to_string(f - 1), letter + "-F" + to_string(f));
        }
        addEdge("G-A", "G-B"); addEdge("G-B", "G-C");
        for (int i = 0; i < slotCount; i++) {
            string floorNode = string(1, slots[i].building) + "-F" + to_string(slots[i].floor);
            addEdge(floorNode, slots[i].id);
        }
    }
    bool setBlocked(string a, string b, bool block) {
        int x = existing(a), y = existing(b);
        if (x < 0 || y < 0 || !road[x][y])return false;
        closed[x][y] = closed[y][x] = (block ? 1 : 0); return true;
    }
    // BFS = Breadth First Search; returns number of vertices in path.
    int bfs(string from, string to, string result[], int limit) {
        int s = existing(from), t = existing(to);
        if (s < 0 || t < 0)return 0;
        int visited[MAX_VERTICES] = { 0 }, parent[MAX_VERTICES], queue[MAX_VERTICES];
        for (int i = 0; i < MAX_VERTICES; i++)parent[i] = -1;
        int front = 0, rear = 0;
        queue[rear++] = s; visited[s] = 1;
        while (front < rear) {
            int current = queue[front++];
            if (current == t)break;
            for (int next = 0; next < totalNodes; next++) {
                if (road[current][next] && !closed[current][next] && !visited[next]) {
                    visited[next] = 1; parent[next] = current; queue[rear++] = next;
                }
            }
        }
        if (!visited[t])return 0;
        int reversed[MAX_VERTICES], n = 0;
        for (int x = t; x != -1; x = parent[x])reversed[n++] = x;
        if (n > limit)return 0;
        for (int i = 0; i < n; i++)result[i] = name[reversed[n - 1 - i]];
        return n;
    }
    bool dfsStep(int current, int target, int visited[]) {
        if (current == target)return true;
        visited[current] = 1;
        for (int next = 0; next < totalNodes; next++)
            if (road[current][next] && !closed[current][next] && !visited[next])
                if (dfsStep(next, target, visited))return true;
        return false;
    }
    bool dfs(string from, string to) {
        int s = existing(from), t = existing(to);
        if (s < 0 || t < 0)return false;
        int visited[MAX_VERTICES] = { 0 }; return dfsStep(s, t, visited);
    }
    void showRoads() {
        for (int i = 0; i < totalNodes; i++)for (int j = i + 1; j < totalNodes; j++)if (road[i][j])
            cout << setw(15) << name[i] << " <-> " << setw(15) << name[j]
            << (closed[i][j] ? " [BLOCKED]" : " [OPEN]") << "\n";
    }
    void printRoute(string from, string to, bool directions = false) {
        string path[MAX_VERTICES]; int n = bfs(from, to, path, MAX_VERTICES);
        if (!n) { cout << "No accessible route found.\n"; return; }
        cout << "Route (" << n - 1 << " road segments): ";
        for (int i = 0; i < n; i++)cout << path[i] << (i == n - 1 ? "\n" : " -> ");
        if (directions) {
            // Array-based STACK: reverse and print from gate to target.
            string stepStack[MAX_VERTICES]; int top = -1;
            for (int i = n - 1; i >= 1; i--)stepStack[++top] = path[i - 1] + " -> " + path[i];
            cout << "Walking directions:\n";
            int step = 1;
            while (top >= 0)cout << "  " << step++ << ". " << stepStack[top--] << "\n";
        }
    }
};
ParkingGraph graph;

// ============================================================
// MODULE 7: BUILDING / FLOOR SLOT ARRAYS & ALLOCATION RULES
// ============================================================
int slotIndex(string id) { for (int i = 0; i < slotCount; i++)if (slots[i].id == id)return i; return -1; }
int slotByTicket(int ticket) { for (int i = 0; i < slotCount; i++)if (slots[i].ticket == ticket)return i; return -1; }
void createLayout(int floors, int perFloor) {
    floorsCount = floors; slotsEachFloor = perFloor; slotCount = 0;
    int sizes[6] = { 1,2,3,2,3,2 };
    for (char b = 'A'; b <= 'C'; b++)for (int f = 1; f <= floors; f++)for (int s = 1; s <= perFloor; s++) {
        Slot& slot = slots[slotCount++];
        slot.id = string(1, b) + "-F" + to_string(f) + "-S" + (s < 10 ? "0" : "") + to_string(s);
        slot.building = b; slot.floor = f; slot.number = s;
        slot.size = sizes[(s - 1) % 6]; slot.restriction = 0; slot.note = ""; slot.ticket = 0;
    }
    graph.build(); makeCircle();
}
bool isHeld(string id) { for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active && holds[i].slot == id)return true; return false; }
// Return BFS path length if the slot meets every allocation rule; 0 otherwise.
int compatibleRouteLength(int index, Vehicle v) {
    if (index < 0 || index >= slotCount) return 0;
    Slot& s = slots[index];
    if (s.ticket || s.size < neededSize[v.type] || s.restriction == 2 || isHeld(s.id)) return 0;
    if (s.restriction == 1 && priorityOf(v) < 2) return 0;
    if (emergencyOn && s.building == emergencyBuilding) return 0;
    if (!v.buildingPreference.empty() && v.buildingPreference != string(1, s.building)) return 0;
    if (v.floorPreference > 0 && v.floorPreference != s.floor) return 0;
    string path[MAX_VERTICES];
    return graph.bfs("ENTRY", s.id, path, MAX_VERTICES);
}
bool isCompatible(int index, Vehicle v) {
    return compatibleRouteLength(index, v) > 0;
}
int bestSlot(Vehicle v) {
    int answer = -1, bestScore = 999999;
    for (int i = 0; i < slotCount; i++) {
        int length = compatibleRouteLength(i, v);
        if (length == 0) continue;
        // Prefer a smaller suitable slot, shorter route and lower floor.
        int score = slots[i].size * 1000 + (length - 1) * 10 + slots[i].floor;
        if (slots[i].restriction == 1) {
            if (v.type == 3) score -= 5000; // Emergency gets reserved slot first.
            else score += 5000;
        }
        if (score < bestScore) { bestScore = score; answer = i; }
    }
    return answer;
}
string slotExplanation(int i) {
    if (i < 0)return "No suitable and reachable slot is currently available.";
    return "Selected " + slots[i].id + " (size compatible, available, road reachable, building/floor accepted).";
}
void showParkingMap() {
    cout << "\n========= BUILDING-WISE PARKING MAP =========\n";
    char lastBuilding = '?'; int lastFloor = 0;
    for (int i = 0; i < slotCount; i++) {
        Slot& s = slots[i];
        if (s.building != lastBuilding || s.floor != lastFloor) {
            lastBuilding = s.building; lastFloor = s.floor;
            cout << "\nBUILDING " << lastBuilding << " - FLOOR " << lastFloor << "\n";
        }
        string status = s.ticket ? "FULL" : s.restriction == 2 ? "CLOSED" : isHeld(s.id) ? "VIP HOLD" : s.restriction == 1 ? "RESERVED" : "FREE";
        cout << left << setw(14) << s.id << "[" << setw(9) << status << "] "
            << (s.size == 1 ? "Small" : s.size == 2 ? "Medium" : "Large") << "  ";
        if (s.number % 3 == 0)cout << "\n";
    }
    cout << "\n";
}

// ============================================================
// MODULE 8: VEHICLE PARKING / EXIT / QUEUE REASSIGNMENT
// ============================================================
bool saveData();                    // Definition is in Module 12
void dispatchWaiting();             // Called when a space becomes available.
void dispatchGroups();              // Called when adjacent spaces become available.

void parkAtIndex(Vehicle v, int index) {
    v.slot = slots[index].id;
    if (v.entryEpoch <= 0) { v.entryEpoch = nowSeconds(); v.entryText = dateText(v.entryEpoch); }
    slots[index].ticket = v.ticket; addParkedNode(v);
    addTreeIndexes(v); rebuildPlateAVL();
}
bool parkVehicle(Vehicle v) {
    makeUpper(v.plate);
    if (v.plate.empty() || duplicatePlate(v.plate)) { cout << "Duplicate or invalid number plate.\n"; return false; }
    if (emergencyOn && priorityOf(v) < 3) { cout << "INBOUND TRAFFIC LOCKED: evacuation in progress.\n"; return false; }
    int idx = bestSlot(v);
    v.ticket = nextTicket++;
    if (idx < 0) {
        enqueue(v);
        cout << "No compatible slot. Added to priority waiting queue.\n";
    }
    else {
        parkAtIndex(v, idx);
        cout << "Vehicle parked successfully: " << slots[idx].id << "\n";
        cout << slotExplanation(idx) << "\n";
        graph.printRoute("ENTRY", slots[idx].id);
    }
    if (!saveData())cout << "WARNING: Could not save updated state.\n";
    return true;
}
void dispatchWaiting() {
    QNode* p = waitingFront, * previous = NULL;
    while (p) {
        int idx = -1;
        if (!emergencyOn || priorityOf(p->v) == 3) idx = bestSlot(p->v);
        if (idx >= 0) {
            Vehicle v = p->v;
            QNode* done = p; p = p->next; removeQueueNode(done, previous);
            parkAtIndex(v, idx); cout << "Waiting vehicle " << v.plate << " -> " << slots[idx].id << "\n";
        }
        else { previous = p; p = p->next; }
    }
}
void exitVehicle() {
    string plate = upperCopy(ask("Vehicle number: "));
    Node* p = findParked(plate);
    if (!p) { cout << "Parked vehicle not found.\n"; return; }
    Vehicle v = p->v;
    v.exitEpoch = nowSeconds();
    v.durationSeconds = v.exitEpoch - v.entryEpoch;
    v.hours = billableHours(v.durationSeconds);
    v.fee = v.hours * hourlyRate[v.type];
    if (v.hours == 0) { cout << "Invalid clock data.\n"; return; }
    int s = slotByTicket(v.ticket);
    if (s < 0) { cout << "Slot data mismatch.\n"; return; }
    slots[s].ticket = 0;
    removeParkedNode(v.plate); removeTreeIndexes(v); rebuildPlateAVL();
    v.exitText = dateText(v.exitEpoch); addHistory(v);
    revenue += v.fee; served++;
    cout << "\n============ PARKING RECEIPT ============\n"
        << "Ticket: " << ticketLabel(v.ticket) << "\nVehicle: " << v.plate
        << "\nOwner: " << v.owner << "\nSlot: " << v.slot
        << "\nEntry: " << v.entryText << "\nExit : " << v.exitText
        << "\nActual seconds: " << v.durationSeconds
        << "\nBillable hours: " << v.hours
        << "\nHourly rate: Rs." << hourlyRate[v.type]
        << "\nTOTAL: Rs." << v.fee << "\n";
    // Save a human-readable receipt separately.
    ofstream receipt(("data/receipt_" + to_string(v.ticket) + ".txt").c_str());
    if (receipt) {
        receipt << "SMARTPARK TRACE PARKING RECEIPT\n" << ticketLabel(v.ticket) << " | " << v.plate
            << "\n" << v.slot << "\n" << v.entryText << "\n" << v.exitText
            << "\nHours: " << v.hours << " | Rs." << v.fee << "\n";
    }
    dispatchWaiting(); dispatchGroups();
    if (!saveData())cout << "WARNING: State saving failed.\n";
}
void entryMenu() {
    Vehicle v = blankVehicle();
    v.plate = upperCopy(ask("Vehicle number: "));
    if (duplicatePlate(v.plate) || v.plate.empty()) { cout << "Vehicle already exists.\n"; return; }
    v.owner = ask("Owner name: ");
    if (v.owner.empty()) { cout << "Owner is required.\n"; return; }
    v.type = selectType();
    v.priority = (askInt("VIP? (1=Yes, 0=No): ", 0, 1) == 1);
    v.buildingPreference = upperCopy(ask("Preferred building (A/B/C or blank): "));
    if (v.buildingPreference != "" && v.buildingPreference != "A" && v.buildingPreference != "B" && v.buildingPreference != "C") {
        cout << "Invalid building.\n"; return;
    }
    v.floorPreference = askInt("Preferred floor (0=Any): ", 0, floorsCount);
    parkVehicle(v);
}

// ============================================================
// MODULE 9: COMPLEX COMPUTING PROBLEMS (CCP)
// FIND MY CAR, EVACUATION, VIP ROLLBACK, CONVOY GROUPS
// ============================================================
void findMyCarMenu() {
    string plate = upperCopy(ask("Vehicle number: "));
    int comparisons = 0, ticket = findPlateTicket(plate, comparisons);
    cout << "AVL comparisons: " << comparisons << "\n";
    if (ticket <= 0) { cout << "Vehicle not found in active parking.\n"; return; }
    int i = slotByTicket(ticket);
    if (i < 0) { cout << "No active parking slot found.\n"; return; }
    cout << "Vehicle located at " << slots[i].id << "\n";
    graph.printRoute("PED", slots[i].id, true);
}
void showEvacuationRoutes() {
    if (!emergencyOn) { cout << "Emergency mode is OFF.\n"; return; }
    int count = 0;
    for (Node* p = parkedHead; p; p = p->next) {
        int i = slotIndex(p->v.slot);
        if (i < 0 || slots[i].building != emergencyBuilding)continue;
        count++;
        int best = 9999; string bestExit = "", bestPath[MAX_VERTICES]; int bestLength = 0;
        for (char gate = 'A'; gate <= 'C'; gate++) {
            if (gate == emergencyBuilding)continue;
            string path[MAX_VERTICES];
            int n = graph.bfs(p->v.slot, "EXIT-" + string(1, gate), path, MAX_VERTICES);
            if (n > 0 && n < best) {
                best = n; bestExit = "EXIT-" + string(1, gate); bestLength = n;
                for (int j = 0; j < n; j++)bestPath[j] = path[j];
            }
        }
        cout << p->v.plate << " | " << p->v.slot << " -> ";
        if (bestLength == 0) { cout << "NO SAFE EXIT ROUTE. Ask staff for assistance.\n"; continue; }
        cout << bestExit << " (" << bestLength - 1 << " segments)\n  ";
        for (int j = 0; j < bestLength; j++)cout << bestPath[j] << (j + 1 == bestLength ? "\n" : " -> ");
    }
    if (count == 0)cout << "No vehicles parked in the affected building.\n";
    cout << "CAUTION: Simulation, not certified emergency navigation.\n";
}
void startEvacuation() {
    string b = upperCopy(ask("Affected Building (A/B/C): "));
    if (b != "A" && b != "B" && b != "C") { cout << "Invalid building.\n"; return; }
    emergencyOn = true; emergencyBuilding = b[0];
    cout << "Emergency mode started. New normal and VIP entries are locked.\n";
    showEvacuationRoutes(); saveData();
}
void stopEvacuation() {
    emergencyOn = false; emergencyBuilding = '-';
    cout << "Evacuation ended. Entry unlocked.\n";
    dispatchWaiting(); dispatchGroups(); saveData();
}
int holdIndex(string plate) { for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active && holds[i].plate == plate)return i; return -1; }
int freeHoldIndex() { for (int i = 0; i < MAX_HOLDS; i++)if (!holds[i].active)return i; return -1; }
// Convert a provisional hold into an ordinary vehicle record.
Vehicle vehicleFromHold(Hold h) {
    Vehicle v = blankVehicle();
    v.plate = h.plate; v.owner = h.owner; v.type = h.type;
    v.priority = 1; v.buildingPreference = h.building; v.floorPreference = h.floor;
    return v;
}
// Store BFS route for the held slot, used by reserve and rollback.
void updateHoldRoute(Hold& h) {
    string path[MAX_VERTICES];
    int n = graph.bfs("ENTRY", h.slot, path, MAX_VERTICES);
    h.path = "";
    for (int i = 0; i < n; i++) {
        if (i > 0) h.path += "|";
        h.path += path[i];
    }
}
void reserveVIP() {
    string plate = upperCopy(ask("VIP number plate: "));
    if (plate.empty() || duplicatePlate(plate)) { cout << "Duplicate plate.\n"; return; }
    string owner = ask("Owner: ");
    int type = selectType();
    string building = upperCopy(ask("Preferred Building (A/B/C or blank): "));
    if (building != "" && building != "A" && building != "B" && building != "C") { cout << "Invalid building.\n"; return; }
    int floor = askInt("Preferred floor (0=Any): ", 0, floorsCount);
    Vehicle v = blankVehicle(); v.plate = plate; v.owner = owner; v.type = type; v.priority = 1;
    v.buildingPreference = building; v.floorPreference = floor;
    int i = bestSlot(v), freeHold = freeHoldIndex();
    if (emergencyOn) { cout << "VIP admission locked during evacuation.\n"; return; }
    if (i < 0 || freeHold < 0) { cout << "No suitable hold slot available.\n"; return; }
    Hold& h = holds[freeHold]; h.active = true; h.plate = plate; h.owner = owner;
    h.type = type; h.building = building; h.floor = floor; h.slot = slots[i].id;
    updateHoldRoute(h);
    cout << "Provisional VIP hold placed at " << h.slot << ". Billing not started.\n";
    saveData();
}
void rollbackVIP(int index) {
    // Stack of one rollback action: remove old held position first, then retry.
    string rollbackStack[2]; int top = -1;
    Hold h = holds[index];
    rollbackStack[++top] = h.slot;
    holds[index].active = false;
    Vehicle v = vehicleFromHold(h);
    int newIndex = bestSlot(v);
    string old = rollbackStack[top--];
    if (newIndex >= 0) {
        holds[index].active = true; holds[index].slot = slots[newIndex].id;
        updateHoldRoute(holds[index]);
        lastRecovery = "VIP " + h.plate + ": rollback " + old + " -> new hold " + holds[index].slot;
    }
    else {
        v.ticket = nextTicket++; enqueue(v);
        lastRecovery = "VIP " + h.plate + ": rollback " + old + ", moved to waiting queue";
    }
    cout << lastRecovery << "\n";
}
void checkAllVipRoutes() {
    for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active) {
        string path[MAX_VERTICES];
        if (graph.bfs("ENTRY", holds[i].slot, path, MAX_VERTICES) == 0)rollbackVIP(i);
    }
}
void confirmVIP() {
    string plate = upperCopy(ask("VIP number plate: "));
    int h = holdIndex(plate);
    if (h < 0) { cout << "No VIP reservation for this number plate.\n"; return; }
    if (emergencyOn) { cout << "Cannot confirm during evacuation.\n"; return; }
    Hold copy = holds[h]; holds[h].active = false;
    Vehicle v = vehicleFromHold(copy);
    int index = slotIndex(copy.slot);
    if (index < 0 || !isCompatible(index, v)) {
        holds[h] = copy; rollbackVIP(h); cout << "Road/slot changed. Reservation recovered.\n"; saveData(); return;
    }
    v.ticket = nextTicket++; parkAtIndex(v, index);
    cout << "VIP arrival confirmed: " << v.plate << " -> " << copy.slot << "\n";
    saveData();
}

// Build one vehicle record from the convoy arrays.
Vehicle vehicleFromGroup(Group g, int i) {
    Vehicle v = blankVehicle();
    v.plate = g.plate[i]; v.owner = g.owner[i]; v.type = g.type[i];
    v.priority = g.vip; v.buildingPreference = g.building; v.floorPreference = g.floor;
    return v;
}
// Find a consecutive window of k slots on the same floor.
// 'used' prevents the second group from overlapping the first.
bool findWindow(Group g, int first, int amount, int chosen[4], bool used[MAX_SLOTS]) {
    if (g.count < 1 || g.count>4 || first < 0 || amount<1 || first + amount>g.count)
        return false;
    if (slotCount<0 || slotCount>MAX_SLOTS) return false;
    for (int i = 0; i + amount <= slotCount; i++) {
        bool ok = true;
        for (int j = 0; j < amount; j++) {
            int s = i + j;
            if (used[s] || slots[s].building != slots[i].building || slots[s].floor != slots[i].floor ||
                slots[s].number != slots[i].number + j) {
                ok = false; break;
            }
            Vehicle v = vehicleFromGroup(g, first + j);
            if (!isCompatible(s, v)) { ok = false; break; }
        }
        if (ok) { for (int j = 0; j < amount; j++) { chosen[first + j] = i + j; used[i + j] = true; }return true; }
    }
    return false;
}
bool findGroupArrangement(Group g, int chosen[4], bool& split) {
    bool used[MAX_SLOTS] = { 0 }; split = false;
    if (findWindow(g, 0, g.count, chosen, used))return true;
    // A failed window does not mark any slots as used.
    if (!findWindow(g, 0, 2, chosen, used))return false;
    if (findWindow(g, 2, g.count - 2, chosen, used)) { split = true; return true; }
    return false;
}
void queueGroup(Group g) {
    GroupNode* p = new GroupNode; p->group = g; p->next = NULL;
    if (!groupFront || (g.vip && !groupFront->group.vip)) { p->next = groupFront; groupFront = p; return; }
    GroupNode* q = groupFront;
    while (q->next && (q->next->group.vip || !g.vip))q = q->next;
    p->next = q->next; q->next = p;
}
bool placeGroup(Group g, bool queueWhenFull) {
    if (emergencyOn) { cout << "Convoy inbound locked due to evacuation.\n"; return false; }
    int chosen[4] = { -1,-1,-1,-1 }; bool split = false;
    if (g.count < 3 || g.count>4) {
        cout << "Invalid convoy size.\n";
        return false;
    }
    if (!findGroupArrangement(g, chosen, split)) {
        if (queueWhenFull) { queueGroup(g); cout << "Convoy waiting as ONE group node.\n"; saveData(); }
        return false;
    }
    // Ensure no invalid (-1) array index can be used for a vehicle.
    for (int i = 0; i < g.count; i++) {
        if (chosen[i] < 0 || chosen[i] >= slotCount || chosen[i] >= MAX_SLOTS) {
            cout << "Invalid slot selection. Parking cancelled.\n";
            return false;
        }
    }
    // Commit all cars only after every slot passes the sliding-window checks.
    int savedTicket = nextTicket, savedEvents = eventCount;
    Vehicle inserted[4];
    for (int i = 0; i < g.count; i++) {
        Vehicle v = vehicleFromGroup(g, i);
        v.ticket = nextTicket++;
        parkAtIndex(v, chosen[i]); inserted[i] = v;
        cout << v.plate << " -> " << slots[chosen[i]].id << "\n";
    }
    if (saveData()) {
        cout << (split ? "Smart Split: two contiguous groups.\n" : "Contiguous convoy parking successful.\n");
        return true;
    }
    // Transaction rollback when file saving failed.
    for (int i = 0; i < g.count; i++) {
        int index = slotByTicket(inserted[i].ticket);
        if (index >= 0)slots[index].ticket = 0;
        removeParkedNode(inserted[i].plate);
    }
    deleteWholeTree(bstRoot); deleteWholeTree(avlRoot); bstRoot = avlRoot = NULL;
    eventCount = savedEvents; nextTicket = savedTicket;
    for (Node* p = parkedHead; p; p = p->next) { bstRoot = insertBST(bstRoot, p->v.ticket); avlRoot = insertAVL(avlRoot, p->v.ticket); }
    rebuildPlateAVL();
    cout << "SAVE FAILED: Whole group allocation rolled back.\n";
    return false;
}
void dispatchGroups() {
    if (emergencyOn)return;
    GroupNode* p = groupFront, * previous = NULL;
    while (p) {
        int chosen[4] = { 0 }; bool split = false;
        if (findGroupArrangement(p->group, chosen, split)) {
            Group g = p->group; GroupNode* done = p; p = p->next;
            if (previous)previous->next = p; else groupFront = p;
            delete done;
            if (!placeGroup(g, false))queueGroup(g);
        }
        else { previous = p; p = p->next; }
    }
}
void submitConvoy() {
    Group g; g.count = askInt("Number of vehicles (3-4): ", 3, 4);
    g.building = upperCopy(ask("Preferred building (A/B/C or blank): "));
    if (g.building != "" && g.building != "A" && g.building != "B" && g.building != "C") {
        cout << "Invalid building.\n"; return;
    }
    g.floor = askInt("Preferred floor (0=Any): ", 0, floorsCount);
    g.vip = askInt("VIP group? (1=Yes,0=No): ", 0, 1) == 1;
    g.id = "GRP-" + to_string(nextGroup++);
    for (int i = 0; i < g.count; i++) {
        cout << "\nVehicle " << i + 1 << " of " << g.count << "\n";
        g.plate[i] = upperCopy(ask("Plate number: "));
        g.owner[i] = ask("Owner: ");
        g.type[i] = selectType();
        if (g.plate[i].empty() || g.owner[i].empty() || duplicatePlate(g.plate[i])) {
            cout << "Invalid/duplicate vehicle. Group cancelled.\n"; return;
        }
        for (int j = 0; j < i; j++)if (g.plate[j] == g.plate[i]) {
            cout << "Duplicate inside same group. Group cancelled.\n"; return;
        }
    }
    placeGroup(g, true); saveData();
}
void viewCCP() {
    cout << "Emergency: " << (emergencyOn ? "ON - " + string(1, emergencyBuilding) : "OFF") << "\n";
    cout << "Last VIP recovery: " << (lastRecovery.empty() ? "None" : lastRecovery) << "\n";
    for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active)
        cout << "VIP HOLD | " << holds[i].plate << " | " << holds[i].slot << "\n";
    for (GroupNode* p = groupFront; p; p = p->next) {
        cout << "WAITING GROUP " << p->group.id << " (" << p->group.count << " cars)\n";
        for (int i = 0; i < p->group.count; i++)cout << "  " << p->group.plate[i] << "\n";
    }
}

// ============================================================
// MODULE 10: SEARCHING, SORTING AND LIVE ALGORITHM COMPARISON
// ============================================================
int collectTickets(int arr[MAX_SLOTS]) {
    int n = 0; for (Node* p = parkedHead; p; p = p->next)if (n < MAX_SLOTS)arr[n++] = p->v.ticket;
    return n;
}
void bubbleSort(int a[], int n, int& comparisons, int& swaps) {
    comparisons = swaps = 0;
    for (int i = 0; i < n - 1; i++)for (int j = 0; j < n - i - 1; j++) {
        comparisons++;
        if (a[j] > a[j + 1]) { int t = a[j]; a[j] = a[j + 1]; a[j + 1] = t; swaps++; }
    }
}
void selectionSort(int a[], int n, int& comparisons, int& swaps) {
    comparisons = swaps = 0;
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++) { comparisons++; if (a[j] < a[m])m = j; }
        if (m != i) { int t = a[i]; a[i] = a[m]; a[m] = t; swaps++; }
    }
}
int linearSearch(int a[], int n, int key, int& comp) {
    comp = 0; for (int i = 0; i < n; i++) { comp++; if (a[i] == key)return i; }return -1;
}
int binarySearch(int a[], int n, int key, int& comp) {
    comp = 0; int l = 0, r = n - 1;
    while (l <= r) {
        int m = (l + r) / 2; comp++; if (a[m] == key)return m;
        if (a[m] > key)r = m - 1; else l = m + 1;
    }
    return -1;
}
void sortingMenu() {
    int a[MAX_SLOTS], n = collectTickets(a);
    if (n == 0) { cout << "No active tickets.\n"; return; }
    cout << "1. Bubble Sort\n2. Selection Sort\n3. Linear Search\n4. Binary Search\n";
    int choice = askInt("Choose: ", 1, 4), comparison = 0, swaps = 0;
    if (choice == 1)bubbleSort(a, n, comparison, swaps);
    else if (choice == 2)selectionSort(a, n, comparison, swaps);
    else {
        int key = askInt("Ticket number (not SP prefix): ", 1, 99999999);
        if (choice == 4)bubbleSort(a, n, comparison, swaps);
        int pos = (choice == 3 ? linearSearch(a, n, key, comparison) : binarySearch(a, n, key, comparison));
        cout << (pos < 0 ? "Not found" : "Found") << " | comparisons: " << comparison << "\n";
        return;
    }
    cout << "Sorted IDs: "; for (int i = 0; i < n; i++)cout << a[i] << " ";
    cout << "\nComparisons: " << comparison << " | Swaps: " << swaps << "\n";
}
void algorithmLab() {
    int a[MAX_SLOTS], n = collectTickets(a);
    if (n == 0) { cout << "No parked tickets.\n"; return; }
    int key = askInt("Ticket number to compare: ", 1, 99999999);
    int comp = 0, pos = linearSearch(a, n, key, comp);
    cout << "\nLinear: " << comp << " comparisons | " << (pos >= 0 ? "FOUND" : "NOT FOUND") << "\n";
    cout << "BST path: "; int b = searchTree(bstRoot, key, true);
    cout << "BST comparisons: " << (b < 0 ? -b : b) << "\n";
    cout << "AVL path: "; int t = searchTree(avlRoot, key, true);
    cout << "AVL comparisons: " << (t < 0 ? -t : t) << "\n";
    int k[MAX_SLOTS]; for (int i = 0; i < n; i++)k[i] = a[i];
    int comparisons = 0, swaps = 0;
    bubbleSort(k, n, comparisons, swaps);
    cout << "Bubble Sort: " << comparisons << " comparisons, " << swaps << " swaps\n";
    for (int i = 0; i < n; i++)k[i] = a[i];
    selectionSort(k, n, comparisons, swaps);
    cout << "Selection Sort: " << comparisons << " comparisons, " << swaps << " swaps\n";
}
void treesMenu() {
    cout << "1. Live BST\n2. Live AVL\n3. Search both trees\n";
    int c = askInt("Choose: ", 1, 3);
    if (c == 3) {
        int ticket = askInt("Ticket number: ", 1, 99999999);
        cout << "BST: "; searchTree(bstRoot, ticket, true);
        cout << "AVL: "; searchTree(avlRoot, ticket, true); return;
    }
    Tree* root = c == 1 ? bstRoot : avlRoot;
    if (!root) { cout << "Tree is empty.\n"; return; }
    drawTree(root);
    cout << "Inorder: "; inorder(root); cout << "\nPreorder: "; preorder(root);
    cout << "\nPostorder: "; postorder(root); cout << "\n";
}

// ============================================================
// MODULE 11: DATE-WISE WEEKLY / MONTHLY HISTORY AND REPORTS
// ============================================================
long long localDate(int year, int month, int day, int hour, int minute) {
    tm d = {}; d.tm_year = year - 1900; d.tm_mon = month - 1; d.tm_mday = day;
    d.tm_hour = hour; d.tm_min = minute; d.tm_isdst = -1;
    return (long long)mktime(&d);
}
void reportWindow(long long from, long long until, string filterBuilding, string filterSlot) {
    int arrivals = 0, departures = 0;
    long long money = 0, occupiedSecs = 0;
    for (HNode* p = historyHead; p; p = p->next) {
        Vehicle v = p->v;
        if (!filterSlot.empty() && filterSlot != v.slot)continue;
        if (!filterBuilding.empty() && v.slot.substr(0, 1) != filterBuilding)continue;
        if (v.entryEpoch >= from && v.entryEpoch < until)arrivals++;
        if (v.exitEpoch >= from && v.exitEpoch < until) { departures++; money += v.fee; }
        long long start = v.entryEpoch > from ? v.entryEpoch : from;
        long long end = v.exitEpoch < until ? v.exitEpoch : until;
        if (end > start)occupiedSecs += end - start;
    }
    for (Node* p = parkedHead; p; p = p->next) {
        Vehicle v = p->v;
        if (!filterSlot.empty() && filterSlot != v.slot)continue;
        if (!filterBuilding.empty() && v.slot.substr(0, 1) != filterBuilding)continue;
        if (v.entryEpoch >= from && v.entryEpoch < until)arrivals++;
        long long end = nowSeconds() < until ? nowSeconds() : until;
        long long start = v.entryEpoch > from ? v.entryEpoch : from;
        if (end > start)occupiedSecs += end - start;
    }
    cout << "\nPeriod: " << dateText(from) << " to " << dateText(until) << "\n";
    cout << "Arrivals: " << arrivals << "\nDepartures: " << departures
        << "\nRevenue: Rs." << money << "\nOccupied minutes: " << occupiedSecs / 60 << "\n";
}
void historicalSlotLookup() {
    string id = upperCopy(ask("Exact slot (e.g. A-F1-S02): "));
    if (slotIndex(id) < 0) { cout << "Invalid slot.\n"; return; }
    int year = askInt("Year (2000-2100): ", 2000, 2100);
    int month = askInt("Month (1-12): ", 1, 12);
    int day = askInt("Day (1-31): ", 1, 31);
    int hour = askInt("Hour (0-23): ", 0, 23);
    int minute = askInt("Minute (0-59): ", 0, 59);
    long long at = localDate(year, month, day, hour, minute);
    bool found = false;
    for (HNode* p = historyHead; p; p = p->next) {
        Vehicle v = p->v;
        if (v.slot == id && v.entryEpoch <= at && at < v.exitEpoch) {
            cout << "Occupied by " << v.plate << " (" << ticketLabel(v.ticket) << ")\n";
            found = true; break;
        }
    }
    for (Node* p = parkedHead; p && !found; p = p->next) {
        Vehicle v = p->v;
        if (v.slot == id && v.entryEpoch <= at && at < nowSeconds()) {
            cout << "Occupied by " << v.plate << " (active session)\n"; found = true;
        }
    }
    if (!found)cout << "No recorded occupancy at that date/time.\n";
}
void historyReportMenu() {
    cout << "1. Weekly Report (Monday to Sunday)\n2. Monthly Report\n"
        << "3. Exact Date/Time Slot Lookup\n4. Completed Sessions\n";
    int choice = askInt("Choose: ", 1, 4);
    if (choice == 3) { historicalSlotLookup(); return; }
    if (choice == 4) {
        cout << "\nLATEST COMPLETED SESSIONS\n";
        vehicleHeader(); int count = 0;
        for (HNode* p = historyHead; p && count < 60; p = p->next, count++) {
            printVehicle(p->v);
            cout << "  Entry: " << p->v.entryText << " | Exit: " << p->v.exitText
                << " | Rs." << p->v.fee << "\n";
        }
        if (count == 0)cout << "No sessions yet.\n";
        return;
    }
    int y = askInt("Year: ", 2000, 2100);
    int m = askInt("Month: ", 1, 12);
    long long from = 0, until = 0;
    if (choice == 1) {
        int d = askInt("Day in that week (1-31): ", 1, 31);
        long long selected = localDate(y, m, d, 0, 0);
        time_t selectedTime = (time_t)selected;
        tm copy = getLocalTime(selectedTime);
        int daysBack = (copy.tm_wday + 6) % 7;
        from = localDate(y, m, d - daysBack, 0, 0);
        time_t t = (time_t)from; tm start = getLocalTime(t);
        start.tm_mday += 7; start.tm_isdst = -1; until = (long long)mktime(&start);
    }
    else {
        from = localDate(y, m, 1, 0, 0);
        until = localDate(y, m + 1, 1, 0, 0);
    }
    string building = upperCopy(ask("Building (A/B/C or blank): "));
    string slot = upperCopy(ask("Exact slot or blank: "));
    reportWindow(from, until, building, slot);
}

// ============================================================
// MODULE 12: FILE HANDLING - COMPATIBLE SMARTPARK DATA
// ============================================================
void saveRates() {
    ofstream out(RATE_FILE.c_str());
    if (!out) { cout << "Cannot save parking rates.\n"; return; }
    for (int i = 0; i < 11; i++)out << quoted(typeName[i]) << " " << hourlyRate[i] << "\n";
}
void loadRates() {
    ifstream in(RATE_FILE.c_str()); if (!in)return;
    string name; int price;
    while (in >> quoted(name) >> price) {
        int type = typeIndex(name);
        if (type >= 0 && price >= 1 && price <= 1000000)hourlyRate[type] = price;
    }
}
void writeVehicle(ofstream& out, Vehicle v) {
    out << quoted(ticketLabel(v.ticket)) << " " << quoted(v.plate) << " "
        << quoted(typeName[v.type]) << " " << quoted(v.owner) << " " << quoted(v.slot) << " "
        << quoted(v.entryText) << " " << quoted(v.exitText) << " "
        << (v.priority ? 1 : 0) << " " << v.fee << " " << v.hours << " "
        << quoted(v.buildingPreference) << " " << v.floorPreference << " "
        << v.entryEpoch << " " << v.exitEpoch << " " << v.durationSeconds << "\n";
}
bool readVehicle(ifstream& in, Vehicle& v) {
    string ticket, type; int vip;
    v = blankVehicle();
    if (!(in >> quoted(ticket) >> quoted(v.plate) >> quoted(type) >> quoted(v.owner)
        >> quoted(v.slot) >> quoted(v.entryText) >> quoted(v.exitText)
        >> vip >> v.fee >> v.hours >> quoted(v.buildingPreference) >> v.floorPreference))return false;
    // Both supported save formats (V5/V6) store exact timestamps.
    if (!(in >> v.entryEpoch >> v.exitEpoch >> v.durationSeconds)) return false;
    v.ticket = ticketValue(ticket); v.type = typeIndex(type); v.priority = vip;
    return v.ticket > 0 && v.type >= 0 && v.plate.size() > 0;
}
int queueRecords() { int n = 0; for (QNode* p = waitingFront; p; p = p->next)n++; return n; }
int historyRecords() { int n = 0; for (HNode* p = historyHead; p; p = p->next)n++; return n; }
int groupRecords() { int n = 0; for (GroupNode* p = groupFront; p; p = p->next)n++; return n; }
void copyFile(string from, string to) {
    ifstream in(from.c_str(), ios::binary);
    if (!in)return;
    ofstream out(to.c_str(), ios::binary);
    if (out) out << in.rdbuf();
}
bool saveData() {
    createDataFolder();
    // Keep previous version, so the user can restore it after interruption.
    ifstream old(DATA_FILE.c_str());
    if (old) { old.close(); copyFile(DATA_FILE, "data/cpp_state.previous.txt"); }
    ofstream out(DATA_FILE.c_str());
    if (!out)return false;
    out << "SMARTPARK_CPP_V6\n"
        << "NEXT_TICKET " << nextTicket << "\nREVENUE " << revenue
        << "\nSERVED " << served << "\nLAYOUT " << floorsCount << " " << slotsEachFloor << "\n";
    int restrictions = 0; for (int i = 0; i < slotCount; i++)if (slots[i].restriction)restrictions++;
    out << "SLOT_RULES " << restrictions << "\n";
    for (int i = 0; i < slotCount; i++)if (slots[i].restriction)
        out << quoted(slots[i].id) << " " << slots[i].restriction << " " << quoted(slots[i].note) << "\n";
    int roadClosures = 0;
    for (int i = 0; i < graph.totalNodes; i++)for (int j = i + 1; j < graph.totalNodes; j++)
        if (graph.road[i][j] && graph.closed[i][j])roadClosures++;
    out << "BLOCKED_ROADS " << roadClosures << "\n";
    for (int i = 0; i < graph.totalNodes; i++)for (int j = i + 1; j < graph.totalNodes; j++)
        if (graph.road[i][j] && graph.closed[i][j])
            out << quoted(graph.name[i]) << " " << quoted(graph.name[j]) << "\n";
    out << "PARKED " << occupiedCount() << "\n";
    for (Node* p = parkedHead; p; p = p->next)writeVehicle(out, p->v);
    out << "WAITING " << queueRecords() << "\n";
    for (QNode* p = waitingFront; p; p = p->next)writeVehicle(out, p->v);
    out << "HISTORY " << historyRecords() << "\n";
    for (HNode* p = historyHead; p; p = p->next)writeVehicle(out, p->v);
    out << "TREE_EVENTS " << eventCount << "\n";
    for (int i = 0; i < eventCount; i++)
        out << events[i].operation << " " << events[i].ticket << " " << quoted(events[i].plate) << "\n";
    int nHolds = 0;
    for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active)nHolds++;
    out << "CCP " << (emergencyOn ? 1 : 0) << " " << emergencyBuilding << " " << nextGroup << " " << quoted(lastRecovery) << "\n";
    out << "HOLDS " << nHolds << "\n";
    for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active) {
        Hold& h = holds[i];
        out << quoted(h.plate) << " " << quoted(typeName[h.type]) << " " << quoted(h.owner)
            << " " << quoted(h.building) << " " << h.floor << " " << quoted(h.slot)
            << " " << quoted(h.path) << "\n";
    }
    out << "GROUPS " << groupRecords() << "\n";
    for (GroupNode* p = groupFront; p; p = p->next) {
        Group& g = p->group;
        out << quoted(g.id) << " " << quoted(g.building) << " " << g.floor << " " << (g.vip ? 1 : 0) << " " << g.count;
        for (int i = 0; i < g.count; i++)out << " " << quoted(g.plate[i]) << " " << quoted(typeName[g.type[i]]) << " " << quoted(g.owner[i]);
        out << "\n";
    }
    out << "END\n"; out.flush(); return out.good();
}
void appendHistoryTail(Vehicle v) {
    HNode* p = new HNode; p->v = v; p->prev = NULL; p->next = NULL;
    if (!historyHead) { historyHead = p; return; }
    HNode* q = historyHead; while (q->next)q = q->next;
    q->next = p; p->prev = q;
}
// Parse previous V5/V6 save files, including the separate CCP structures.
bool loadData() {
    ifstream in(DATA_FILE.c_str());
    if (!in)return true;                   // First run; use fresh empty parking.
    string header, label;
    if (!(in >> header) || (header != "SMARTPARK_CPP_V5" && header != "SMARTPARK_CPP_V6"))return false;
    bool ccp = (header == "SMARTPARK_CPP_V6");
    if (!(in >> label >> nextTicket) || label != "NEXT_TICKET" || nextTicket < 1)return false;
    if (!(in >> label >> revenue) || label != "REVENUE")return false;
    if (!(in >> label >> served) || label != "SERVED")return false;
    int floors, each;
    if (!(in >> label >> floors >> each) || label != "LAYOUT" || floors < 1 || floors>4 || each < 3 || each>20)return false;
    createLayout(floors, each);
    int n;
    if (!(in >> label >> n) || label != "SLOT_RULES" || n<0 || n>slotCount)return false;
    for (int i = 0; i < n; i++) {
        string id, note; int mode;
        if (!(in >> quoted(id) >> mode >> quoted(note)))return false;
        int index = slotIndex(id);
        if (index < 0 || mode < 1 || mode>2)return false;
        slots[index].restriction = mode; slots[index].note = note;
    }
    if (!(in >> label >> n) || label != "BLOCKED_ROADS" || n<0 || n>MAX_VERTICES * MAX_VERTICES)return false;
    for (int i = 0; i < n; i++) {
        string a, b; if (!(in >> quoted(a) >> quoted(b)) || !graph.setBlocked(a, b, true))return false;
    }
    if (!(in >> label >> n) || label != "PARKED" || n<0 || n>slotCount)return false;
    for (int i = 0; i < n; i++) {
        Vehicle v; if (!readVehicle(in, v))return false;
        int s = slotIndex(v.slot);
        if (s<0 || slots[s].ticket || neededSize[v.type]>slots[s].size)return false;
        slots[s].ticket = v.ticket; addParkedNode(v); addTreeIndexes(v);
    }
    rebuildPlateAVL();
    if (!(in >> label >> n) || label != "WAITING" || n < 0 || n>20000)return false;
    for (int i = 0; i < n; i++) {
        Vehicle v; if (!readVehicle(in, v))return false;
        enqueue(v);
    }
    if (!(in >> label >> n) || label != "HISTORY" || n < 0 || n>200000)return false;
    for (int i = 0; i < n; i++) {
        Vehicle v; if (!readVehicle(in, v))return false;
        appendHistoryTail(v);
    }
    // Old save stores latest-first. Rebuild recent-exit stack oldest-first.
    HNode* tail = historyHead;
    if (tail) {
        while (tail->next)tail = tail->next;
        while (tail) {
            if (stackTop < MAX_STACK - 1)recentExit[++stackTop] = tail->v;
            tail = tail->prev;
        }
    }
    if (!(in >> label >> n) || label != "TREE_EVENTS" || n < 0 || n>400000)return false;
    // Replay old insert/delete tree events to retain search-tree shape.
    deleteWholeTree(bstRoot); deleteWholeTree(avlRoot); bstRoot = avlRoot = NULL;
    eventCount = 0;
    for (int i = 0; i < n; i++) {
        char op; int ticket; string plate;
        if (!(in >> op >> ticket >> quoted(plate)))return false;
        if (op == 'I') { bstRoot = insertBST(bstRoot, ticket); avlRoot = insertAVL(avlRoot, ticket); }
        else if (op == 'D') { bstRoot = deleteBST(bstRoot, ticket); avlRoot = deleteAVL(avlRoot, ticket); }
        else return false;
        if (eventCount < 15000)treeEvent(op, ticket, plate);
    }
    if (n == 0) {
        for (Node* p = parkedHead; p; p = p->next)
        {
            bstRoot = insertBST(bstRoot, p->v.ticket); avlRoot = insertAVL(avlRoot, p->v.ticket); treeEvent('I', p->v.ticket, p->v.plate);
        }
    }
    if (ccp) {
        int active; string incident;
        if (!(in >> label >> active >> incident >> nextGroup >> quoted(lastRecovery)) || label != "CCP")return false;
        emergencyOn = active != 0; emergencyBuilding = incident.empty() ? '-' : incident[0];
        if (!(in >> label >> n) || label != "HOLDS" || n<0 || n>MAX_HOLDS)return false;
        for (int i = 0; i < n; i++) {
            string type; Hold& h = holds[i]; h.active = true;
            if (!(in >> quoted(h.plate) >> quoted(type) >> quoted(h.owner) >> quoted(h.building)
                >> h.floor >> quoted(h.slot) >> quoted(h.path)))return false;
            h.type = typeIndex(type);
            if (h.type < 0 || slotIndex(h.slot) < 0)return false;
        }
        if (!(in >> label >> n) || label != "GROUPS" || n<0 || n>MAX_GROUPS)return false;
        for (int i = 0; i < n; i++) {
            Group g; int vip;
            if (!(in >> quoted(g.id) >> quoted(g.building) >> g.floor >> vip >> g.count))return false;
            if (g.count < 3 || g.count>4)return false;
            g.vip = vip != 0;
            for (int j = 0; j < g.count; j++) {
                string type;
                if (!(in >> quoted(g.plate[j]) >> quoted(type) >> quoted(g.owner[j])))return false;
                g.type[j] = typeIndex(type); if (g.type[j] < 0)return false;
            }
            queueGroup(g);
        }
    }
    if (!(in >> label) || label != "END")return false;
    return true;
}

// ============================================================
// MODULE 13: SIMPLE ADMIN LOGIN
// ============================================================
bool adminLogin() {
    // Fixed demo credentials for the DSA viva (not production security).
    for (int attempt = 1; attempt <= 3; attempt++) {
        clearScreen();
        cout << "=========== SMARTPARK ADMIN LOGIN ===========\n";
        cout << "Attempt " << attempt << " of 3\n";
        string user = ask("Username: ");
        string password = ask("Password: ");
        if (user == "admin" && password == "1234") {
            cout << "Login successful!\n";
            pauseScreen();
            return true;
        }
        else {
            cout << "Wrong username or password.\n";
            if (attempt < 3) pauseScreen();
        }
    }
    return false;
}

// ============================================================
// MODULE 14: ADMIN DASHBOARD, SETTINGS, ROUTE AND QUEUE MENUS
// ============================================================
void showWaiting() {
    cout << "\n====== WAITING QUEUE (PRIORITY + FIFO) ======\n";
    for (QNode* p = waitingFront; p; p = p->next)
        cout << ticketLabel(p->v.ticket) << " | " << p->v.plate << " | " << priorityText(p->v) << "\n";
    if (waitingFront == NULL)cout << "Normal queue is empty.\n";
    for (GroupNode* g = groupFront; g; g = g->next)
        cout << "GROUP " << g->group.id << " | " << g->group.count << " cars | "
        << (g->group.vip ? "VIP" : "Normal") << "\n";
}
void waitingMenu() {
    showWaiting();
    cout << "\n1. Cancel waiting vehicle\n2. Change VIP priority\n0. Back\n";
    int action = askInt("Choose: ", 0, 2);
    if (action == 0)return;
    string plate = upperCopy(ask("Number plate: "));
    QNode* p = waitingFront, * previous = NULL;
    while (p && p->v.plate != plate) { previous = p; p = p->next; }
    if (!p) { cout << "Waiting vehicle not found.\n"; return; }
    if (action == 1) { removeQueueNode(p, previous); cout << "Waiting ticket cancelled.\n"; }
    else {
        if (p->v.type == 3) { cout << "Emergency priority cannot be changed.\n"; return; }
        Vehicle v = p->v; removeQueueNode(p, previous);
        v.priority = askInt("VIP (1) or Normal (0): ", 0, 1); enqueue(v);
        cout << "Priority updated.\n";
    }
    saveData();
}
void historyMenu() {
    cout << "\n========== EXIT HISTORY ==========\n";
    vehicleHeader();
    for (HNode* p = historyHead; p; p = p->next)printVehicle(p->v);
    cout << "\nReverse order:\n";
    HNode* p = historyHead;
    if (p) { while (p->next)p = p->next; while (p) { cout << p->v.plate << " "; p = p->prev; } }
    cout << "\nStack top (latest exit): " << (stackTop >= 0 ? recentExit[stackTop].plate : "EMPTY") << "\n";
}
void structuresMenu() {
    cout << "1. Singly Linked List\n2. Doubly History List\n3. Circular Slot List\n4. Exit Stack\n";
    int c = askInt("Choose: ", 1, 4);
    if (c == 1) { vehicleHeader(); for (Node* p = parkedHead; p; p = p->next)printVehicle(p->v); }
    if (c == 2)historyMenu();
    if (c == 3)showCircle();
    if (c == 4) { for (int i = stackTop; i >= 0; i--)cout << recentExit[i].plate << "\n"; }
}
void searchVehicles() {
    string query = upperCopy(ask("Search number, owner, type, ticket or slot: "));
    int count = 0; vehicleHeader();
    for (Node* p = parkedHead; p; p = p->next) {
        Vehicle v = p->v;
        if (v.plate.find(query) != string::npos || upperCopy(v.owner).find(query) != string::npos ||
            upperCopy(typeName[v.type]).find(query) != string::npos ||
            upperCopy(v.slot).find(query) != string::npos || ticketLabel(v.ticket).find(query) != string::npos) {
            printVehicle(v); count++;
        }
    }
    if (count == 0)cout << "No matching active vehicle.\n";
}
void statisticsMenu() {
    cout << "\n========= PARKING DASHBOARD =========\n";
    cout << "Total slots       : " << slotCount << "\n"
        << "Occupied          : " << occupiedCount() << "\n"
        << "Physically empty  : " << slotCount - occupiedCount() << "\n"
        << "Waiting vehicles  : " << waitingCount() << "\n"
        << "Completed exits   : " << served << "\n"
        << "Total revenue     : Rs." << revenue << "\n";
    int usable = 0;
    Vehicle small = blankVehicle(); small.type = 1; // Illustration: motorcycle can fit all three sizes.
    for (int i = 0; i < slotCount; i++)if (isCompatible(i, small))usable++;
    cout << "Reachable, unrestricted slots (motorcycle): " << usable << "\n";
    cout << "Evacuation active : " << (emergencyOn ? "YES" : "NO") << "\n";
}
void buildingMenu() {
    cout << "Buildings: A, B, C\nFloors each: " << floorsCount
        << "\nSlots per floor: " << slotsEachFloor << "\nCapacity: " << slotCount << "\n";
    if (askInt("Reconfigure? (1=Yes,0=No): ", 0, 1) == 0)return;
    bool hasHold = false;
    for (int i = 0; i < MAX_HOLDS; i++)if (holds[i].active)hasHold = true;
    if (occupiedCount() || waitingFront || groupFront || hasHold) {
        cout << "Cannot change layout while parked, waiting or VIP-held vehicles exist.\n"; return;
    }
    int f = askInt("Floors (1-4): ", 1, 4);
    int s = askInt("Slots per floor (3-20): ", 3, 20);
    createLayout(f, s);
    for (int i = 0; i < MAX_HOLDS; i++)holds[i].active = false;
    cout << "Layout updated.\n"; saveData();
}
void slotRulesMenu() {
    cout << "\n1. Preview Best Slot\n2. Set Reservation / Dispute Rule\n3. View Restrictions\n";
    int c = askInt("Choose: ", 1, 3);
    if (c == 1) {
        Vehicle v = blankVehicle(); v.type = selectType();
        v.priority = askInt("VIP (1/0): ", 0, 1);
        v.buildingPreference = upperCopy(ask("Building or blank: "));
        v.floorPreference = askInt("Floor (0=Any): ", 0, floorsCount);
        int i = bestSlot(v); cout << slotExplanation(i) << "\n";
    }
    else if (c == 2) {
        string id = upperCopy(ask("Slot (example A-F1-S02): "));
        int i = slotIndex(id);
        if (i < 0) { cout << "Slot not found.\n"; return; }
        if (slots[i].ticket || isHeld(id)) { cout << "Occupied/VIP-held slot cannot be restricted.\n"; return; }
        int rule = askInt("0=Normal, 1=Reserved, 2=Disputed/Closed: ", 0, 2);
        slots[i].restriction = rule; slots[i].note = ask("Reason: ");
        cout << "Slot restriction saved.\n";
        dispatchWaiting(); dispatchGroups(); saveData();
    }
    else {
        for (int i = 0; i < slotCount; i++)if (slots[i].restriction)
            cout << slots[i].id << " | Mode " << slots[i].restriction << " | " << slots[i].note << "\n";
    }
}
void graphMenu() {
    cout << "1. Find BFS route\n2. DFS Reachability\n3. Block/Open road\n4. View Roads\n";
    int c = askInt("Choose: ", 1, 4);
    if (c == 4) { graph.showRoads(); return; }
    string from = upperCopy(ask("From vertex (ENTRY / G-A etc): "));
    string to = upperCopy(ask("To vertex (A-F1-S02 etc): "));
    if (c == 1)graph.printRoute(from, to);
    else if (c == 2)cout << (graph.dfs(from, to) ? "REACHABLE" : "UNREACHABLE") << "\n";
    else {
        bool block = askInt("Block road? (1=Block,0=Reopen): ", 0, 1) == 1;
        if (graph.setBlocked(from, to, block)) {
            cout << (block ? "Road blocked.\n" : "Road reopened.\n");
            checkAllVipRoutes();
            if (!block) { dispatchWaiting(); dispatchGroups(); }
            saveData();
        }
        else cout << "These vertices do not have a direct road.\n";
    }
}
void ratesMenu() {
    cout << "\n======= VEHICLE HOURLY PARKING RATES =======\n";
    for (int i = 0; i < 11; i++)cout << setw(2) << i + 1 << ". " << left << setw(17) << typeName[i] << " Rs." << hourlyRate[i] << " / hour\n";
    int n = askInt("Edit type (0=Back,1-11): ", 0, 11);
    if (n == 0)return;
    int r = askInt("New hourly rate (Rs. 1-1000000): ", 1, 1000000);
    hourlyRate[n - 1] = r; saveRates();
    cout << "Rate updated. New exit bills use the updated rate.\n";
}
void smartSafetyMenu() {
    while (true) {
        clearScreen();
        cout << "\n========== SMART SAFETY & GROUPS ==========\n"
            << "1. Find My Car (Plate AVL + Walking BFS + Stack)\n"
            << "2. Start Building Evacuation\n"
            << "3. End Evacuation\n"
            << "4. Provisional VIP Reservation\n"
            << "5. Confirm VIP Arrival\n"
            << "6. Convoy / Family Parking (3-4 vehicles)\n"
            << "7. View VIP Holds and Group Waiting Queue\n"
            << "0. Back\n";
        int c = askInt("Choose: ", 0, 7); if (c == 0)return;
        clearScreen();
        if (c == 1)findMyCarMenu();
        else if (c == 2)startEvacuation();
        else if (c == 3)stopEvacuation();
        else if (c == 4)reserveVIP();
        else if (c == 5)confirmVIP();
        else if (c == 6)submitConvoy();
        else if (c == 7)viewCCP();
        pauseScreen();
    }
}

// ============================================================
// MODULE 15: RESET, MEMORY CLEANUP, BACKUP AND MAIN MENU
// ============================================================
void clearMemory() {
    while (parkedHead) { Node* p = parkedHead; parkedHead = p->next; delete p; }
    while (waitingFront) { QNode* p = waitingFront; waitingFront = p->next; delete p; }
    while (historyHead) { HNode* p = historyHead; historyHead = p->next; delete p; }
    while (groupFront) { GroupNode* p = groupFront; groupFront = p->next; delete p; }
    deleteWholeTree(bstRoot); deleteWholeTree(avlRoot); deleteWholePlate(plateRoot);
    clearCircle();
    bstRoot = avlRoot = NULL; plateRoot = NULL; eventCount = 0; stackTop = -1;
    for (int i = 0; i < MAX_HOLDS; i++)holds[i].active = false;
}
void resetMenu() {
    if (ask("Type RESET to clear everything (with backup): ") != "RESET") {
        cout << "Reset cancelled.\n"; return;
    }
    copyFile(DATA_FILE, "data/cpp_state.reset_backup.txt");
    clearMemory(); nextTicket = 1; served = 0; revenue = 0; nextGroup = 1;
    emergencyOn = false; emergencyBuilding = '-'; lastRecovery = "";
    createLayout(floorsCount, slotsEachFloor);
    if (saveData())cout << "Reset complete. Previous state backup created.\n";
    else cout << "WARNING: Could not save reset state.\n";
}
void showMenu() {
    cout << "\n================ SMARTPARK TRACE ================\n"
        << " 1. Park Vehicle\n"
        << " 2. Exit Vehicle / Automatic Hourly Receipt\n"
        << " 3. Search Vehicle\n"
        << " 4. Display Parking Slots\n"
        << " 5. Waiting Queue & Priority Queue\n"
        << " 6. Exit History (Stack / Doubly List)\n"
        << " 7. Searching & Sorting Algorithms\n"
        << " 8. Show DSA Structures (Circular List etc.)\n"
        << " 9. Statistics\n"
        << "10. Save Data\n"
        << "11. Reset Parking Data (with backup)\n"
        << "12. BST & AVL Trees (live indexes)\n"
        << "13. Logout\n"
        << "14. Buildings, Floors & Slot Configuration\n"
        << "15. Smart Allocation / Slot Restrictions\n"
        << "16. Graph Routes / BFS / DFS / Blocked Roads\n"
        << "17. Live Algorithm Performance Lab\n"
        << "18. Weekly / Monthly History & Slot Lookup\n"
        << "19. Parking Rates (Admin)\n"
        << "20. Smart Safety / Find My Car / Convoys\n"
        << " 0. Exit Program\n";
    line();
}

// ============================================================
// MAIN FUNCTION - CLEAN MENUS & ADMIN LOGIN
// ============================================================
int main() {
    createDataFolder();
    for (int i = 0; i < MAX_HOLDS; i++)holds[i].active = false;
    createLayout(2, 6); loadRates();
    if (!loadData()) {
        cout << "WARNING: Existing saved data is damaged or uses an unsupported format.\n"
            << "Original file has NOT been overwritten.\n"
            << "Restore the original program or backup to migrate it.\n";
        return 1;
    }
    bool quit = false;
    while (!quit && adminLogin()) {
        while (true) {
            clearScreen();
            cout << "SMARTPARK TRACE | ADMIN CONTROL CENTER\n";
            cout << "Total " << slotCount << " | Parked " << occupiedCount()
                << " | Waiting " << waitingCount() << " | Rs." << revenue << "\n";
            showMenu();
            int choice = askInt("Choose: ", 0, 20);
            if (choice == 0) { quit = true; break; }
            if (choice == 13)break;
            clearScreen();
            cout << "========= SMARTPARK OPERATION " << choice << " =========\n";
            if (choice == 1)entryMenu();
            else if (choice == 2)exitVehicle();
            else if (choice == 3)searchVehicles();
            else if (choice == 4)showParkingMap();
            else if (choice == 5)waitingMenu();
            else if (choice == 6)historyMenu();
            else if (choice == 7)sortingMenu();
            else if (choice == 8)structuresMenu();
            else if (choice == 9)statisticsMenu();
            else if (choice == 10)cout << (saveData() ? "Data saved.\n" : "Save failed.\n");
            else if (choice == 11)resetMenu();
            else if (choice == 12)treesMenu();
            else if (choice == 14)buildingMenu();
            else if (choice == 15)slotRulesMenu();
            else if (choice == 16)graphMenu();
            else if (choice == 17)algorithmLab();
            else if (choice == 18)historyReportMenu();
            else if (choice == 19)ratesMenu();
            else if (choice == 20)smartSafetyMenu();
            pauseScreen();
        }
    }
    saveData();
    clearMemory();
    cout << "Goodbye. Saved parking history is kept in the data folder.\n";
    return 0;
}
