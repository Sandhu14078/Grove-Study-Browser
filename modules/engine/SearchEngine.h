#pragma once
#include "Item.h"
#include <cstdio>
#include "../ds/AVLTree.h"
#include "../ds/Heaps.h"

struct Match {
    const Item* item = nullptr;
    double score = 0;
};

struct Results {
    DynamicArray<Match> rows;
    Query suggestion;
    int total = 0;
    void clear() { rows.clear(); suggestion = {}; total = 0; }
};

struct TitleOrder { int operator()(const Item* a, const Item* b) const; };
struct TimeOrder { int operator()(const Item* a, const Item* b) const; };

struct MapNode {
    Query label;
    char detail[80]{};
    int bucket = -1;
    int left = -1, right = -1, parent = -1;
    bool highlighted = false;
};

struct StructureMap {
    DynamicArray<MapNode> nodes;
    char caption[240]{};
    int focus = 0;
    void reset(const char* description) {
        nodes.clear();
        focus = 0;
        std::snprintf(caption, sizeof caption, "%s", description);
    }
};

enum class MapKind { Hash, Max, Min, Titles, Times, History, Array };

class SearchEngine {
    StructureMap maxMap_, minMap_;
    Query lastQuery_, prefix_;
    int low_ = 0, high_ = -1;

    DynamicArray<Item> items_;
    HashTable<DynamicArray<int>> index_;
    HashTable<bool> stops_;
    BST<const Item*, TitleOrder> titles_;
    AVLTree<const Item*, TimeOrder> times_;
    DynamicArray<int> counts_;
    LinkedList<Query> history_;
    LinkedList<int> recent_;
    int recentSize_ = 0;
    bool loaded_ = false;

    void indexText(const char* text, int slot);
    Word correction(const char* token);

public:
    SearchEngine();
    bool load(const char* path, char (&error)[256]);
    const Item& card(int slot) const { return items_[slot]; }
    int size() const { return items_.size(); }
    bool validIndexes() const { return titles_.valid() && times_.valid(); }
    const LinkedList<Query>& history() const { return history_; }
    const LinkedList<int>& recent() const { return recent_; }

    const StructureMap& inspect(MapKind kind, StructureMap& scratch) const;
    void smart(const char* query, Results& out, bool record = true);
    void shortest(Results& out);
    void browse(const char* prefix, Results& out);
    void timeRange(int low, int high, Results& out);
    void recommend(const Item& item, Results& out);
    bool back(Query& out);
    bool forward(Query& out);
    void clearHistory() { history_.clear(); }
};

int editDistance(const char* a, const char* b);
bool hasTag(const Item& item, const char* tag);
double jaccard(const Item& a, const Item& b);

