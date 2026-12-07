/*

  UNIVERSITY CAMPUS NAVIGATION AND ROUTE MANAGEMENT SYSTEM
  Data Structures and Algorithms (DSA) Lab Project (BCS-3C) 
  
*/

#include <iostream>
#include <fstream>
#include <string>
using namespace std;

const int INF = 1000000000;                
const int MAX_PARTS = 8;                    // max fields in one line of the data file
const string DATA_FILE = "campus_data.txt"; 

// =====================================================================
//  SECTION 1 : SMALL HELPER FUNCTIONS (input reading and strings)
// =====================================================================

string toLower(string s)
{
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z')
            s[i] = (char)(s[i] + 32);
    return s;
}

string trim(const string& s)
{
    int start = 0;
    int end = (int)s.length() - 1;
    while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
        start++;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n'))
        end--;
    return s.substr(start, end - start + 1);
}

bool isNumber(const string& s)
{
    if (s.length() == 0 || s.length() > 9)
        return false;
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] < '0' || s[i] > '9')
            return false;
    return true;
}

int parseInt(const string& s)
{
    int result = 0;
    for (int i = 0; i < (int)s.length(); i++)
        result = result * 10 + (s[i] - '0');
    return result;
}

string intToString(int n)
{
    if (n == 0)
        return "0";
    string result = "";
    while (n > 0)
    {
        result = (char)('0' + n % 10) + result;
        n = n / 10;
    }
    return result;
}

// Splits "a|b|c" into parts[0]="a", parts[1]="b", parts[2]="c". Returns how many parts.
int splitLine(const string& line, string parts[], int maxParts)
{
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == '|' && count < maxParts - 1)
        {
            parts[count] = current;
            count++;
            current = "";
        }
        else
            current += line[i];
    }
    parts[count] = current;
    count++;
    return count;
}

// A name must not be empty, must not contain '|' (used in the file) and must not be only digits
bool validName(const string& name)
{
    if (name.length() == 0)
        return false;
    if (isNumber(name))
        return false;
    for (int i = 0; i < (int)name.length(); i++)
        if (name[i] == '|')
            return false;
    return true;
}

string readLine(const string& prompt)
{
    cout << prompt;
    string s;
    getline(cin, s);
    return trim(s);
}

// Keeps asking until the user types a whole number between minV and maxV.
int readInt(const string& prompt, int minV, int maxV)
{
    while (true)
    {
        string s = readLine(prompt);
        if (cin.eof())
            return minV;        // input ended (e.g. Ctrl+Z): behave like choosing the minimum / exit
        if (isNumber(s))
        {
            int v = parseInt(s);
            if (v >= minV && v <= maxV)
                return v;
        }
        cout << "  Invalid input. Please enter a number from " << minV << " to " << maxV << ".\n";
    }
}

bool readYesNo(const string& prompt)
{
    while (true)
    {
        string s = toLower(readLine(prompt));
        if (cin.eof())
            return false;
        if (s == "y" || s == "yes")
            return true;
        if (s == "n" || s == "no")
            return false;
        cout << "  Please type y or n.\n";
    }
}

void pauseScreen()
{
    cout << "\nPress Enter to continue...";
    string dummy;
    getline(cin, dummy);
}

// =====================================================================
//  SECTION 2 : QUEUE (singly linked list)  -  used by BFS
//  Follows the Rule of Three: destructor + copy constructor + operator=
// =====================================================================
struct QNode
{
    int data;
    QNode* next;
    QNode(int d) : data(d), next(NULL) {}
};

class IntQueue
{
private:
    QNode* front;
    QNode* rear;

    void copyFrom(const IntQueue& other)
    {
        for (QNode* cur = other.front; cur != NULL; cur = cur->next)
            enqueue(cur->data);
    }

public:
    IntQueue() : front(NULL), rear(NULL) {}
    IntQueue(const IntQueue& other) : front(NULL), rear(NULL) { copyFrom(other); }
    IntQueue& operator=(const IntQueue& other)
    {
        if (this != &other)
        {
            clear();
            copyFrom(other);
        }
        return *this;
    }
    ~IntQueue() { clear(); }

    bool isEmpty() const { return front == NULL; }

    void enqueue(int value)
    {
        QNode* node = new QNode(value);
        if (rear == NULL)
            front = rear = node;
        else
        {
            rear->next = node;
            rear = node;
        }
    }

    int dequeue()
    {
        if (front == NULL)
            return -1;
        QNode* old = front;
        int value = old->data;
        front = front->next;
        if (front == NULL)
            rear = NULL;
        delete old;
        return value;
    }

    void clear()
    {
        while (!isEmpty())
            dequeue();
    }
};



// =====================================================================
//  SECTION 3 : CAMPUS TREE (general tree)
//  Every node can have many children, so each node stores
//     firstChild  -> its first child
//     nextSibling -> the next node on the same level
//  (the children of a node form a singly linked list).
//  Area nodes (Campus, Academic Block ...) have graphId = -1.
//  Location nodes (Library, Cafeteria ...) store their graph vertex id.
// =====================================================================
struct TreeNode
{
    string name;
    int graphId;
    TreeNode* firstChild;
    TreeNode* nextSibling;
    TreeNode(const string& n, int id) : name(n), graphId(id), firstChild(NULL), nextSibling(NULL) {}
    bool isArea() const { return graphId == -1; }
};

class CampusTree
{
private:
    TreeNode* root;

    CampusTree(const CampusTree&);             
    CampusTree& operator=(const CampusTree&);

   
    void destroy(TreeNode* node)
    {
        if (node == NULL)
            return;
        destroy(node->firstChild);
        destroy(node->nextSibling);
        delete node;
    }

    TreeNode* findRec(TreeNode* node, const string& lowerName) const
    {
        if (toLower(node->name) == lowerName)
            return node;
        for (TreeNode* child = node->firstChild; child != NULL; child = child->nextSibling)
        {
            TreeNode* found = findRec(child, lowerName);
            if (found != NULL)
                return found;
        }
        return NULL;
    }

    // Builds "Campus > Academic Block > Library" when the target is inside this subtree
    bool pathRec(const TreeNode* node, const string& lowerTarget, string& path) const
    {
        if (toLower(node->name) == lowerTarget)
        {
            path = node->name;
            return true;
        }
        for (const TreeNode* child = node->firstChild; child != NULL; child = child->nextSibling)
        {
            if (pathRec(child, lowerTarget, path))
            {
                path = node->name + " > " + path;
                return true;
            }
        }
        return false;
    }

    void printRec(const TreeNode* node, int depth) const
    {
        for (int i = 0; i < depth; i++)
            cout << "    ";
        if (depth > 0)
            cout << "+-- ";
        cout << node->name;
        if (node->isArea())
            cout << "  [area]";
        else
            cout << "  (ID " << node->graphId + 1 << ")";
        cout << "\n";
        for (const TreeNode* child = node->firstChild; child != NULL; child = child->nextSibling)
            printRec(child, depth + 1);
    }

    int countLocationsRec(const TreeNode* node) const
    {
        int total = node->isArea() ? 0 : 1;
        for (const TreeNode* child = node->firstChild; child != NULL; child = child->nextSibling)
            total += countLocationsRec(child);
        return total;
    }

    // Pre-order: a parent line is always written before its children, so loading works
    void saveRec(ofstream& out, const TreeNode* node, const string& parentName) const
    {
        if (node != root)
        {
            if (node->isArea())
                out << "A|" << node->name << "|" << parentName << "\n";
            else
                out << "L|" << node->name << "|" << parentName << "\n";
        }
        for (const TreeNode* child = node->firstChild; child != NULL; child = child->nextSibling)
            saveRec(out, child, node->name);
    }

public:
    CampusTree() { root = new TreeNode("Campus", -1); }
    ~CampusTree() { destroy(root); }

    // Removes everything and starts again with only the root "Campus"
    void clear()
    {
        destroy(root);
        root = new TreeNode("Campus", -1);
    }

    TreeNode* find(const string& name) const { return findRec(root, toLower(name)); }

    // Adds a new child at the END of the parent's children list
    void addChild(TreeNode* parent, const string& name, int graphId)
    {
        TreeNode* node = new TreeNode(name, graphId);
        if (parent->firstChild == NULL)
            parent->firstChild = node;
        else
        {
            TreeNode* last = parent->firstChild;
            while (last->nextSibling != NULL)
                last = last->nextSibling;
            last->nextSibling = node;
        }
    }

    void print() const { printRec(root, 0); }
    void printSubtree(const TreeNode* node) const { printRec(node, 0); }
    int countLocations() const { return countLocationsRec(root); }
    int countLocationsIn(const TreeNode* node) const { return countLocationsRec(node); }

    string pathTo(const string& name) const
    {
        string path = "";
        pathRec(root, toLower(name), path);
        return path;
    }

    void save(ofstream& out) const { saveRec(out, root, ""); }
};

// =====================================================================
//  SECTION 4 : WEIGHTED GRAPH (adjacency lists made of linked lists)
//  Every location is a vertex (stored in a dynamic array).
//  Every vertex has a singly linked list of Edge nodes = its neighbours.
//  Paths are undirected, so each path is stored twice (A->B and B->A).
// =====================================================================
struct Edge
{
    int dest;        // vertex at the other end of the path
    int weight;      // distance in metres
    Edge* next;

    Edge(int d, int w)
    {
        dest = d;
        weight = w;
        next = NULL;
    }
};

struct Vertex
{
    string name;
    Edge* head;   // head of this vertex's adjacency (linked) list
    Vertex() : head(NULL) {}
};

class Graph
{
private:
    Vertex* verts;     // dynamic array of vertices
    int count;         // how many vertices are used
    int capacity;      // size of the dynamic array

    void init()
    {
        capacity = 10;
        count = 0;
        verts = new Vertex[capacity];
    }

    void freeLists()
    {
        for (int i = 0; i < count; i++)
        {
            Edge* cur = verts[i].head;
            while (cur != NULL)
            {
                Edge* nextEdge = cur->next;
                delete cur;
                cur = nextEdge;
            }
            verts[i].head = NULL;
        }
    }

    // Doubles the vertex array when it is full
    void grow()
    {
        int newCapacity = capacity * 2;
        Vertex* bigger = new Vertex[newCapacity];
        for (int i = 0; i < count; i++)
        {
            bigger[i].name = verts[i].name;
            bigger[i].head = verts[i].head;   // the lists themselves are not copied, just moved
        }
        delete[] verts;
        verts = bigger;
        capacity = newCapacity;
    }

    // Deep copy of one linked list
    Edge* cloneList(const Edge* source) const
    {
        Edge* head = NULL;
        Edge* tail = NULL;
        for (; source != NULL; source = source->next)
        {
            Edge* node = new Edge(*source);
            node->next = NULL;
            if (head == NULL)
                head = node;
            else
                tail->next = node;
            tail = node;
        }
        return head;
    }

    void copyFrom(const Graph& other)
    {
        capacity = other.capacity;
        count = other.count;
        verts = new Vertex[capacity];
        for (int i = 0; i < count; i++)
        {
            verts[i].name = other.verts[i].name;
            verts[i].head = cloneList(other.verts[i].head);
        }
    }

    // Adds an edge node at the END of the linked list of vertex u
    void appendEdge(int u, int v, int w)
    {
        Edge* node = new Edge(v, w);
        if (verts[u].head == NULL)
            verts[u].head = node;
        else
        {
            Edge* cur = verts[u].head;
            while (cur->next != NULL)
                cur = cur->next;
            cur->next = node;
        }
    }

    // Deletes the node (u -> v) from the linked list of u
    bool removeFromList(int u, int v)
    {
        Edge* prev = NULL;
        Edge* cur = verts[u].head;
        while (cur != NULL)
        {
            if (cur->dest == v)
            {
                if (prev == NULL)
                    verts[u].head = cur->next;
                else
                    prev->next = cur->next;
                delete cur;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // Recursion: rebuilds the route src ... v by following the parent array backwards
    void fillPath(const int* parent, int src, int v, int* out, int& len) const
    {
        if (v != src)
            fillPath(parent, src, parent[v], out, len);
        out[len] = v;
        len++;
    }

    // Recursive DFS. 'depth' only controls how far the line is indented.
    void dfsRec(int u, int depth, bool* visited, int& visitedCount) const
    {
        visited[u] = true;
        visitedCount++;
        cout << "  ";
        for (int i = 0; i < depth; i++)
            cout << "    ";
        cout << "-> " << verts[u].name << "\n";
        for (Edge* e = verts[u].head; e != NULL; e = e->next)
            if (isUsable(e) && !visited[e->dest])
                dfsRec(e->dest, depth + 1, visited, visitedCount);
    }

    // Dijkstra with a simple array scan: every round we look through ALL
    // vertices to find the unfinished one with the smallest distance.
    void dijkstraCore(int src, int* dist, int* parent) const
    {
        bool* done = new bool[count];
        for (int i = 0; i < count; i++)
        {
            dist[i] = INF;
            parent[i] = -1;
            done[i] = false;
        }
        dist[src] = 0;

        for (int round = 0; round < count; round++)
        {
            int u = -1;
            for (int i = 0; i < count; i++)
                if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u]))
                    u = i;
            if (u == -1)
                break;              // remaining vertices cannot be reached
            done[u] = true;

            for (Edge* e = verts[u].head; e != NULL; e = e->next)
            {
                if (!isUsable(e))
                    continue;
                int newDist = dist[u] + e->weight;
                if (newDist < dist[e->dest])
                {
                    dist[e->dest] = newDist;
                    parent[e->dest] = u;
                }
            }
        }
        delete[] done;
    }

public:
    Graph() { init(); }
    Graph(const Graph& other) { copyFrom(other); }
    Graph& operator=(const Graph& other)
    {
        if (this != &other)
        {
            freeLists();
            delete[] verts;
            copyFrom(other);
        }
        return *this;
    }
    ~Graph()
    {
        freeLists();
        delete[] verts;
    }

    // Removes all locations and paths
    void clear()
    {
        freeLists();
        delete[] verts;
        init();
    }

    int getCount() const { return count; }
    bool validId(int id) const { return id >= 0 && id < count; }
    const string& getName(int id) const { return verts[id].name; }

    // A path can be used unless it is blocked / not accessible (when those modes are on)
    bool isUsable(const Edge* e) const
    {
        (void)e;
        return true;
    }

    // Adds a vertex and returns its id (or -1 if the name already exists)
    int addVertex(const string& name)
    {
        if (findVertex(name) != -1)
            return -1;
        if (count == capacity)
            grow();
        verts[count].name = name;
        verts[count].head = NULL;
        count++;
        return count - 1;
    }

    // LINEAR SEARCH through the vertex array (case-insensitive)
    int findVertex(const string& name) const
    {
        string key = toLower(name);
        for (int i = 0; i < count; i++)
            if (toLower(verts[i].name) == key)
                return i;
        return -1;
    }

    // Walks the linked list of u looking for the node that leads to v
    Edge* findEdge(int u, int v) const
    {
        for (Edge* e = verts[u].head; e != NULL; e = e->next)
            if (e->dest == v)
                return e;
        return NULL;
    }

    // Returns 0 = invalid, 1 = new path added, 2 = existing path's distance updated
    int addEdge(int u, int v, int w)
    {
        if (!validId(u) || !validId(v) || u == v || w <= 0)
            return 0;
        Edge* existing = findEdge(u, v);
        if (existing != NULL)
        {
            existing->weight = w;
            findEdge(v, u)->weight = w;
            return 2;
        }
        appendEdge(u, v, w);
        appendEdge(v, u, w);
        return 1;
    }

    bool removeEdge(int u, int v)
    {
        if (!validId(u) || !validId(v))
            return false;
        bool first = removeFromList(u, v);
        bool second = removeFromList(v, u);
        return first && second;
    }

    // Shows the adjacency lists exactly as they are stored
    void printAdjacency() const
    {
        for (int i = 0; i < count; i++)
        {
            cout << "  [ID " << i + 1 << "] " << verts[i].name << "  ->  ";
            if (verts[i].head == NULL)
                cout << "(no paths)";
            for (Edge* e = verts[i].head; e != NULL; e = e->next)
            {
                cout << "[" << verts[e->dest].name << ", " << e->weight << " m";
                cout << "]";
                if (e->next != NULL)
                    cout << " -> ";
            }
            cout << "\n";
        }
    }

    void printConnected(int u) const
    {
        cout << "  Locations directly connected to " << verts[u].name << ":\n";
        int total = 0;
        for (Edge* e = verts[u].head; e != NULL; e = e->next)
        {
            total++;
            cout << "    - " << verts[e->dest].name << "  (" << e->weight << " m)";
            cout << "\n";
        }
        if (total == 0)
            cout << "    (none - this location has no paths yet)\n";
        else
            cout << "  Total: " << total << " connected location(s).\n";
    }

    // Breadth-First Search: visits the campus level by level using a QUEUE.
    // Level 0 = start, level 1 = direct neighbours, level 2 = their neighbours ...
    void bfs(int start) const
    {
        bool* visited = new bool[count];
        int* level = new int[count];
        for (int i = 0; i < count; i++)
        {
            visited[i] = false;
            level[i] = 0;
        }

        IntQueue queue;
        visited[start] = true;
        queue.enqueue(start);

        int currentLevel = -1;
        int reached = 0;
        while (!queue.isEmpty())
        {
            int u = queue.dequeue();
            reached++;
            if (level[u] != currentLevel)
            {
                if (currentLevel != -1)
                    cout << "\n";
                currentLevel = level[u];
                cout << "  Level " << currentLevel << ": " << verts[u].name;
            }
            else
                cout << ", " << verts[u].name;

            for (Edge* e = verts[u].head; e != NULL; e = e->next)
            {
                if (isUsable(e) && !visited[e->dest])
                {
                    visited[e->dest] = true;
                    level[e->dest] = level[u] + 1;
                    queue.enqueue(e->dest);
                }
            }
        }
        cout << "\n  Locations reached: " << reached << " of " << count << "\n";
        delete[] visited;
        delete[] level;
    }

    // Depth-First Search using recursion: goes as deep as possible, then backs up.
    void dfs(int start) const
    {
        bool* visited = new bool[count];
        for (int i = 0; i < count; i++)
            visited[i] = false;
        int visitedCount = 0;
        dfsRec(start, 0, visited, visitedCount);
        cout << "  Locations reached: " << visitedCount << " of " << count << "\n";
        delete[] visited;
    }

    // Shortest distance from src to EVERY location (dist[] must have 'count' items)
    void distancesFrom(int src, int* dist) const
    {
        int* parent = new int[count];
        dijkstraCore(src, dist, parent);
        delete[] parent;
    }

    // Shortest route from src to dst. Returns the distance (INF if there is no route).
    // The route is stored in path[] (it must have 'count' items); its length in pathLen.
    int shortestPath(int src, int dst, int* path, int& pathLen) const
    {
        int* dist = new int[count];
        int* parent = new int[count];
        dijkstraCore(src, dist, parent);
        int result = dist[dst];
        pathLen = 0;
        if (result < INF)
            fillPath(parent, src, dst, path, pathLen);
        delete[] dist;
        delete[] parent;
        return result;
    }


};

// =====================================================================
//  SECTION 5 : THE CAMPUS SYSTEM (ties everything together + menu)
// =====================================================================
const int MAX_CHOICE = 14;

class CampusSystem
{
private:
    Graph graph;
    CampusTree tree;

    CampusSystem(const CampusSystem&);              // copying disabled
    CampusSystem& operator=(const CampusSystem&);

    // ------------------------------------------------------------
    //  Building blocks used by the menu, the file loader and the default data
    // ------------------------------------------------------------
    int findLocation(const string& name) const
    {
        return graph.findVertex(name);          // linear search
    }

    bool createArea(const string& name, const string& parentName)
    {
        TreeNode* parent = tree.find(parentName);
        if (parent == NULL || !parent->isArea())
            return false;
        if (tree.find(name) != NULL)
            return false;
        tree.addChild(parent, name, -1);
        return true;
    }

    bool createLocation(const string& name, const string& parentName)
    {
        TreeNode* parent = tree.find(parentName);
        if (parent == NULL || !parent->isArea())
            return false;
        if (tree.find(name) != NULL)
            return false;
        int id = graph.addVertex(name);
        if (id < 0)
            return false;
        tree.addChild(parent, name, id);
        return true;
    }

    bool createPath(const string& a, const string& b, int distance)
    {
        int u = findLocation(a);
        int v = findLocation(b);
        if (u < 0 || v < 0)
            return false;
        return graph.addEdge(u, v, distance) != 0;
    }

    // Asks for a location by name or by ID number. Returns -1 if not found.
    int readLocation(const string& prompt) const
    {
        string s = readLine(prompt);
        if (isNumber(s))
        {
            int id = parseInt(s) - 1;
            if (graph.validId(id))
                return id;
        }
        else
        {
            int id = findLocation(s);
            if (id >= 0)
                return id;
        }
        cout << "  Location \"" << s << "\" was not found. (Menu option 6 lists all locations.)\n";
        return -1;
    }

    // Prints a route stop by stop with the distance of every step
    void printRoute(const int* path, int len, int totalDistance) const
    {
        cout << "  Route (" << len - 1 << " step(s)):\n";
        for (int i = 0; i < len; i++)
        {
            cout << "    " << i + 1 << ". " << graph.getName(path[i]) << "\n";
            if (i + 1 < len)
            {
                Edge* e = graph.findEdge(path[i], path[i + 1]);
                cout << "         |  " << e->weight << " m\n";
            }
        }
        cout << "  Total distance: " << totalDistance << " m\n";
    }

    // ------------------------------------------------------------
    //  Default campus (used when no data file exists yet)
    // ------------------------------------------------------------
    void loadDefaultData()
    {
        tree.clear();
        graph.clear();

        createArea("Entrance", "Campus");
        createArea("Administration", "Campus");
        createArea("Academic Block", "Campus");
        createArea("Student Facilities", "Campus");
        createArea("Sports Complex", "Campus");

        createLocation("Main Gate", "Entrance");
        createLocation("Parking", "Entrance");
        createLocation("Admin Office", "Administration");
        createLocation("Registrar Office", "Administration");
        createLocation("Auditorium", "Administration");
        createLocation("CS Department", "Academic Block");
        createLocation("EE Department", "Academic Block");
        createLocation("Computer Lab", "Academic Block");
        createLocation("Lecture Hall", "Academic Block");
        createLocation("Library", "Academic Block");
        createLocation("Cafeteria", "Student Facilities");
        createLocation("Mosque", "Student Facilities");
        createLocation("Medical Center", "Student Facilities");
        createLocation("Sports Ground", "Sports Complex");
        createLocation("Gym", "Sports Complex");

        createPath("Main Gate", "Parking", 60);
        createPath("Main Gate", "Admin Office", 120);
        createPath("Parking", "Auditorium", 150);
        createPath("Admin Office", "Registrar Office", 30);
        createPath("Admin Office", "Auditorium", 90);
        createPath("Admin Office", "Library", 110);
        createPath("Registrar Office", "Library", 130);
        createPath("Library", "CS Department", 70);
        createPath("Library", "Cafeteria", 100);
        createPath("CS Department", "Computer Lab", 25);
        createPath("CS Department", "Lecture Hall", 40);
        createPath("CS Department", "EE Department", 80);
        createPath("Computer Lab", "EE Department", 90);
        createPath("EE Department", "Lecture Hall", 55);
        createPath("Lecture Hall", "Cafeteria", 65);
        createPath("Cafeteria", "Mosque", 50);
        createPath("Cafeteria", "Medical Center", 85);
        createPath("Mosque", "Sports Ground", 140);
        createPath("Medical Center", "Sports Ground", 95);
        createPath("Sports Ground", "Gym", 45);
    }

    // ------------------------------------------------------------
    //  FILE HANDLING
    //  Line formats:   A|area name|parent area
    //                  L|location name|parent area
    //                  R|location 1|location 2|distance
    // ------------------------------------------------------------
    bool saveToFile(const string& filename) const
    {
        ofstream out(filename.c_str());
        if (!out)
            return false;
        out << "# Campus data file. A = area, L = location, R = route (path)\n";
        tree.save(out);
        for (int u = 0; u < graph.getCount(); u++)
        {
            for (int v = u + 1; v < graph.getCount(); v++)
            {
                Edge* e = graph.findEdge(u, v);
                if (e == NULL)
                    continue;       // each path is written only once (u < v)
                out << "R|" << graph.getName(u) << "|" << graph.getName(v) << "|" << e->weight;
                out << "\n";
            }
        }
        out.close();
        return true;
    }

    // Returns false if the file cannot be opened or contains no locations
    bool loadFromFile(const string& filename)
    {
        ifstream in(filename.c_str());
        if (!in)
            return false;

        tree.clear();
        graph.clear();

        int skipped = 0;
        string line;
        string parts[MAX_PARTS];
        while (getline(in, line))
        {
            line = trim(line);
            if (line.length() == 0 || line[0] == '#')
                continue;
            int n = splitLine(line, parts, MAX_PARTS);
            bool ok = false;
            if (parts[0] == "A" && n >= 3)
                ok = createArea(parts[1], parts[2]);
            else if (parts[0] == "L" && n >= 3)
                ok = createLocation(parts[1], parts[2]);
            else if (parts[0] == "R" && n >= 4 && isNumber(parts[3]))
            {
                int u = findLocation(parts[1]);
                int v = findLocation(parts[2]);
                int w = parseInt(parts[3]);
                if (graph.addEdge(u, v, w) != 0)
                {
                    ok = true;
                }
            }
            if (!ok)
                skipped++;
        }
        in.close();
        if (skipped > 0)
            cout << "  Note: " << skipped << " invalid line(s) in the data file were skipped.\n";
        return graph.getCount() > 0;
    }

    // ------------------------------------------------------------
    //  MENU ACTIONS
    // ------------------------------------------------------------
    void showMenu() const
    {
        cout << "\n==============================================================\n";
        cout << "   UNIVERSITY CAMPUS NAVIGATION AND ROUTE MANAGEMENT SYSTEM\n";
        cout << "==============================================================\n";
        cout << "  CAMPUS HIERARCHY AND LOCATIONS\n";
        cout << "   1. Show campus hierarchy (tree)\n";
        cout << "   2. Show everything inside an area\n";
        cout << "   3. Add a new area\n";
        cout << "   4. Add a new location\n";
        cout << "   5. Search a location\n";
        cout << "   6. List all locations with their paths (adjacency lists)\n";
        cout << "  ROUTE MANAGEMENT\n";
        cout << "   7. Add / update a path between two locations\n";
        cout << "   8. Remove a path\n";
        cout << "   9. Show locations directly connected to a location\n";
        cout << "  NAVIGATION\n";
        cout << "  10. BFS traversal (level by level)\n";
        cout << "  11. DFS traversal (depth first)\n";
        cout << "  12. Shortest route between two locations (Dijkstra)\n";
        cout << "  DATA\n";
        cout << "  13. Save data to file\n";
        cout << "  14. Reset to the default campus data\n";
        cout << "   0. Save and exit\n";
        cout << "--------------------------------------------------------------\n";
    }

    void menuShowHierarchy() const
    {
        cout << "\n--- Campus Hierarchy ---\n";
        tree.print();
        cout << "\n  Total locations: " << tree.countLocations() << "\n";
    }

    void menuShowArea() const
    {
        cout << "\n--- Everything inside an area ---\n";
        string name = readLine("  Area name (e.g. Academic Block): ");
        TreeNode* node = tree.find(name);
        if (node == NULL)
        {
            cout << "  \"" << name << "\" was not found in the campus tree.\n";
            return;
        }
        if (!node->isArea())
        {
            cout << "  \"" << node->name << "\" is a location, not an area. It is in: " << tree.pathTo(node->name) << "\n";
            return;
        }
        cout << "\n";
        tree.printSubtree(node);
        cout << "\n  Locations inside " << node->name << ": " << tree.countLocationsIn(node) << "\n";
    }

    void menuAddArea()
    {
        cout << "\n--- Add a new area ---\n";
        string name = readLine("  New area name: ");
        if (!validName(name))
        {
            cout << "  Invalid name (it must not be empty, only digits, or contain '|').\n";
            return;
        }
        string parent = readLine("  Parent area (type Campus for a top-level area): ");
        if (createArea(name, parent))
            cout << "  Area \"" << name << "\" added under \"" << parent << "\".\n";
        else
            cout << "  Could not add the area. The parent must be an existing area and the name must be new.\n";
    }

    void menuAddLocation()
    {
        cout << "\n--- Add a new location ---\n";
        string name = readLine("  New location name: ");
        if (!validName(name))
        {
            cout << "  Invalid name (it must not be empty, only digits, or contain '|').\n";
            return;
        }
        string parent = readLine("  Area it belongs to (e.g. Academic Block): ");
        if (createLocation(name, parent))
            cout << "  Location \"" << name << "\" added (ID " << findLocation(name) + 1 << "). Now connect it with option 7.\n";
        else
            cout << "  Could not add the location. The area must already exist and the name must be new.\n";
    }

    void menuSearch() const
    {
        cout << "\n--- Search a location ---\n";
        int id = readLocation("  Location name or ID: ");
        if (id < 0)
            return;
        cout << "  Found: " << graph.getName(id) << "  (ID " << id + 1 << ")\n";
        cout << "  Position in campus: " << tree.pathTo(graph.getName(id)) << "\n";
        graph.printConnected(id);
    }

    void menuListAll() const
    {
        cout << "\n--- All locations and their paths (adjacency lists) ---\n";
        graph.printAdjacency();
        cout << "\n  Total locations: " << graph.getCount() << "\n";
    }

    void menuAddPath()
    {
        cout << "\n--- Add / update a path ---\n";
        int a = readLocation("  First location (name or ID): ");
        if (a < 0)
            return;
        int b = readLocation("  Second location (name or ID): ");
        if (b < 0)
            return;
        if (a == b)
        {
            cout << "  A path needs two different locations.\n";
            return;
        }
        int w = readInt("  Distance in metres (1 - 100000): ", 1, 100000);
        int result = graph.addEdge(a, b, w);
        if (result == 1)
            cout << "  New path added: " << graph.getName(a) << " <-> " << graph.getName(b) << " (" << w << " m)\n";
        else if (result == 2)
            cout << "  This path already existed. Its distance was updated to " << w << " m.\n";
    }

    void menuRemovePath()
    {
        cout << "\n--- Remove a path ---\n";
        int a = readLocation("  First location (name or ID): ");
        if (a < 0)
            return;
        int b = readLocation("  Second location (name or ID): ");
        if (b < 0)
            return;
        if (graph.removeEdge(a, b))
            cout << "  Path between " << graph.getName(a) << " and " << graph.getName(b) << " removed.\n";
        else
            cout << "  There is no path between these two locations.\n";
    }

    void menuConnected() const
    {
        cout << "\n--- Connected locations ---\n";
        int id = readLocation("  Location (name or ID): ");
        if (id < 0)
            return;
        graph.printConnected(id);
    }

    void menuBfs() const
    {
        cout << "\n--- BFS traversal ---\n";
        int start = readLocation("  Start location (name or ID): ");
        if (start < 0)
            return;
        cout << "\n  BFS from " << graph.getName(start) << ":\n";
        graph.bfs(start);
    }

    void menuDfs() const
    {
        cout << "\n--- DFS traversal ---\n";
        int start = readLocation("  Start location (name or ID): ");
        if (start < 0)
            return;
        cout << "\n  DFS from " << graph.getName(start) << " (indent = depth):\n";
        graph.dfs(start);
    }

    void menuShortestRoute()
    {
        cout << "\n--- Shortest route (Dijkstra) ---\n";
        int a = readLocation("  Start location (name or ID): ");
        if (a < 0)
            return;
        int b = readLocation("  Destination (name or ID): ");
        if (b < 0)
            return;
        if (a == b)
        {
            cout << "  You are already there. Distance: 0 m\n";
            return;
        }
        int* path = new int[graph.getCount()];
        int len = 0;
        int d = graph.shortestPath(a, b, path, len);
        cout << "\n";
        if (d >= INF)
            cout << "  No route exists between " << graph.getName(a) << " and " << graph.getName(b) << ".\n";
        else
        {
            printRoute(path, len, d);
        }
        delete[] path;
    }



public:
    CampusSystem() {}

    void run()
    {
        cout << "\nLoading campus data...\n";
        if (loadFromFile(DATA_FILE))
            cout << "  Loaded " << graph.getCount() << " locations from " << DATA_FILE << ".\n";
        else
        {
            cout << "  No saved data found. Loading the default campus.\n";
            loadDefaultData();
            saveToFile(DATA_FILE);
        }

        bool running = true;
        while (running)
        {
            showMenu();
            int choice = readInt("Enter your choice: ", 0, MAX_CHOICE);
            switch (choice)
            {
            case 1:  menuShowHierarchy(); break;
            case 2:  menuShowArea(); break;
            case 3:  menuAddArea(); break;
            case 4:  menuAddLocation(); break;
            case 5:  menuSearch(); break;
            case 6:  menuListAll(); break;
            case 7:  menuAddPath(); break;
            case 8:  menuRemovePath(); break;
            case 9:  menuConnected(); break;
            case 10: menuBfs(); break;
            case 11: menuDfs(); break;
            case 12: menuShortestRoute(); break;
            case 13:
                if (saveToFile(DATA_FILE))
                    cout << "\n  Data saved to " << DATA_FILE << ".\n";
                else
                    cout << "\n  Error: could not write " << DATA_FILE << ".\n";
                break;
            case 14:
                if (readYesNo("  This replaces ALL current data with the default campus. Continue? (y/n): "))
                {
                    loadDefaultData();
                    cout << "  Default campus loaded. (Use option 13 to save it.)\n";
                }
                break;
            case 0:
                running = false;
                break;
            }
            if (running)
                pauseScreen();
        }

        if (saveToFile(DATA_FILE))
            cout << "\nData saved to " << DATA_FILE << ". Goodbye!\n";
        else
            cout << "\nWarning: data could not be saved. Goodbye!\n";
    }
};

int main()
{
    CampusSystem campus;
    campus.run();
    return 0;
}
