#pragma once
#include "../ds/AVLTree.h"
#include "../ds/Heaps.h"
#include "../ds/LinkedList.h"

enum class MapKind { Hash, Max, Min, Titles, Times, History, Array };

struct MapNode {
    Query label;
    char detail[100] = "";
    int bucket = -1;
    int left = -1, right = -1, parent = -1;
    bool highlighted = false;
};

struct StructureMap {
    MapNode nodes[MaxWords];
    char caption[240] = "";
    int count = 0;
    int focus = 0;

    void reset(const char title[]) {
        count = 0;
        focus = 0;
        strcpy(caption, title);
    }
};

class SearchEngine {
    Item cards[MaxCards];
    int cardCount = 0;
    HashTable index;
    BST titles;
    AVLTree times;
    StructureMap maxMap, minMap;
    Query lastQuery, lastPrefix;
    int minimum = 0, maximum = -1;

    bool indexText(const char text[], int slot);
    Entry* correction(const char word[]);
public:
    LinkedList history;
    bool load(const char path[]);
    int size() { return cardCount; }
    const Item& card(int i) { return cards[i]; }

    void smart(const char query[], Results& out, bool record = true);
    void shortest(Results& out);
    void browse(const char prefix[], Results& out);
    void timeRange(int low, int high, Results& out);
    void recommend(const Item& selected, Results& out);
    const StructureMap& inspect(MapKind kind, StructureMap& map);
};

int editDistance(const char a[], const char b[]);
double jaccard(const Item& a, const Item& b);
void capture(StructureMap& map, Heap& heap, const char title[]);

bool nextWord(const char text[], int& pos, char word[]);
