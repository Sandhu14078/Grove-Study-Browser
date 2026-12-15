#include "SearchEngine.h"
#include <cstdio>
using namespace std;

// Copy the heap while its root and children still exist.
void capture(StructureMap& map, Heap& heap, const char title[]) {
    map.reset(title);
    for (int i = 0; i < heap.count; i++) {
        HeapEntry value = heap.data[i];
        MapNode node;
        if (value.word != nullptr) {
            strcpy(node.label.text, value.word->word);
            snprintf(node.detail, 100, "%.0f edits", value.priority);
        } else {
            strcpy(node.label.text, value.card->title);
            snprintf(node.detail, 100, "Priority %.3f   /   #%d", value.priority, value.card->id);
        }
        map.nodes[i] = node;
        map.count++;
    }
}

// Return the index of this copied node. -1 means no child.
int copyBranch(TreeNode* root, StructureMap& map, int parent,
               bool byTime, const char prefix[], int low, int high) {
    if (root == nullptr) return -1;
    int i = map.count;
    map.count++;
    const Item* card = root->card;
    MapNode node;
    node.parent = parent;
    strcpy(node.label.text, card->title);
    snprintf(node.detail, 100, "%d min   /   #%d   /   h %d", card->minutes, card->id, root->height);
    if (byTime) node.highlighted = card->minutes >= low && card->minutes <= high;
    else node.highlighted = prefix[0] && alphabetical(card->title, prefix, true) == 0;
    if (node.highlighted && map.focus == -1) map.focus = i;
    node.left = copyBranch(root->left, map, i, byTime, prefix, low, high);
    node.right = copyBranch(root->right, map, i, byTime, prefix, low, high);
    map.nodes[i] = node;
    return i;
}

const StructureMap& SearchEngine::inspect(MapKind kind, StructureMap& map) {
    if (kind == MapKind::Max) return maxMap;
    if (kind == MapKind::Min) return minMap;
    map.reset("");
    if (kind == MapKind::Titles || kind == MapKind::Times) {
        bool byTime = kind == MapKind::Times;
        TreeNode* root = titles.root;
        if (byTime) root = times.root;
        snprintf(map.caption, 240, "Tree height %d   /   Green nodes match the last filter", height(root));
        map.focus = -1;
        copyBranch(root, map, -1, byTime, lastPrefix.text, minimum, maximum);
        if (map.focus < 0) map.focus = 0;
    } else if (kind == MapKind::Hash) {
        map.reset("257 buckets   /   Words in the same bucket form a chain");
        for (int b = 0; b < Buckets; b++) {
            Entry* node = index.bucket[b];
            while (node != nullptr) {
                MapNode row;
                row.bucket = b;
                strcpy(row.label.text, node->word);
                snprintf(row.detail, 100, "Bucket %d   /   %d cards", b, node->count);
                int pos = 0;
                char word[WordCapacity];
                while (nextWord(lastQuery.text, pos, word)) {
                    if (strcmp(word, node->word) == 0) row.highlighted = true;
                }
                if (row.highlighted) map.focus = map.count;
                map.nodes[map.count++] = row;
                node = node->next;
            }
        }
    } else if (kind == MapKind::History) {
        map.reset("Search history   /   Green marks the current query");
        HistoryNode* node = history.head;
        while (node != nullptr && map.count < MaxWords) {
            MapNode row;
            row.label = node->value;
            row.highlighted = node == history.current;
            if (row.highlighted) map.focus = map.count;
            snprintf(row.detail, 100, "%s   /   %s", node->prev ? "Previous" : "Head", node->next ? "Next" : "Tail");
            map.nodes[map.count++] = row;
            node = node->next;
        }
    } else {
        snprintf(map.caption, 240, "Catalog   /   %d of %d slots used   /   File order", cardCount, MaxCards);
        for (int i = 0; i < cardCount; i++) {
            MapNode row;
            strcpy(row.label.text, cards[i].title);
            snprintf(row.detail, 100, "Slot %d   /   #%d", i, cards[i].id);
            map.nodes[map.count++] = row;
        }
    }
    return map;
}
