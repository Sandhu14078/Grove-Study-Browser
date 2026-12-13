#include "SearchEngine.h"
#include <cstdio>

namespace {
template<class T>
int compare(T a, T b) { return (a > b) - (a < b); }

struct ScoreOrder {
    int operator()(const Match& a, const Match& b) const {
        const int score = compare(a.score, b.score);
        return score ? score : compare(b.item->id, a.item->id);
    }
};

struct ShortestOrder {
    int operator()(const Match& a, const Match& b) const { return TimeOrder{}(a.item, b.item); }
};

struct Spelling {
    Word word;
    int distance = 0;
    int frequency = 0;
};
struct SpellingOrder {
    int operator()(const Spelling& a, const Spelling& b) const {
        if (a.distance != b.distance) return compare(a.distance, b.distance);
        if (a.frequency != b.frequency) return compare(b.frequency, a.frequency);
        return std::strcmp(a.word.text, b.word.text);
    }
};

template<class Visitor>
void tokens(const char* p, Visitor visit) {
    while (*p) {
        while (*p && !alphanumeric(*p)) ++p;
        Word token;
        int length = 0;
        while (alphanumeric(*p)) {
            if (length < WordCapacity - 1) token.text[length] = lower(*p);
            ++length;
            ++p;
        }
        if (length > 0) visit(token, length < WordCapacity);
    }
}

Query normalized(const char* text) {
    Query result;
    int length = 0;
    tokens(text, [&](const Word& word, bool fits) {
        const int size = static_cast<int>(std::strlen(word.text));
        if (!fits || length + size + (length > 0) >= QueryCapacity) return;
        if (length) result.text[length++] = ' ';
        std::strcpy(result.text + length, word.text);
        length += size;
    });
    return result;
}

void appendWord(Query& query, const char* word, bool& fits) {
    const auto used = std::strlen(query.text);
    const auto size = std::strlen(word);
    if (used + size + (used > 0) >= QueryCapacity) {
        fits = false;
        return;
    }
    if (used) query.text[used] = ' ';
    std::strcpy(query.text + used + (used > 0), word);
}
}

int TitleOrder::operator()(const Item* a, const Item* b) const {
    const int order = alphabetical(a->title, b->title);
    return order ? order : compare(a->id, b->id);
}
int TimeOrder::operator()(const Item* a, const Item* b) const {
    const int order = compare(a->minutes, b->minutes);
    return order ? order : compare(a->id, b->id);
}

SearchEngine::SearchEngine() {
    const char* words[] = {"a", "an", "and", "are", "at", "best", "for", "from", "in",
                           "is", "of", "on", "or", "please", "the", "to", "with"};
    for (const char* word : words) *stops_.ensure(word) = true;
}

bool SearchEngine::load(const char* path, char (&error)[256]) {
    error[0] = '\0';
    if (loaded_) {
        std::snprintf(error, sizeof error, "A catalog is already loaded.");
        return false;
    }
    std::FILE* input = std::fopen(path, "rb");
    if (!input) {
        std::snprintf(error, sizeof error, "Cannot open catalog: %.215s", path);
        return false;
    }

    DynamicArray<Item> parsed;
    HashTable<bool> ids;
    char line[3100];
    int lineNumber = 0;
    while (std::fgets(line, sizeof line, input)) {
        ++lineNumber;
        if (std::strlen(line) == sizeof line - 1 && line[sizeof line - 2] != '\n') {
            std::snprintf(error, sizeof error, "CSV line %d exceeds the length limit.", lineNumber);
            break;
        }
        const char* row = line;
        if (lineNumber == 1 && static_cast<unsigned char>(row[0]) == 0xEF &&
            static_cast<unsigned char>(row[1]) == 0xBB &&
            static_cast<unsigned char>(row[2]) == 0xBF) row += 3;
        constexpr char header[] = "ID,Title,Category,Tags,Minutes,Question,Answer";
        constexpr auto headerLength = sizeof header - 1;
        if (lineNumber == 1 && std::strncmp(row, header, headerLength) == 0 &&
            (!row[headerLength] || row[headerLength] == '\r' || row[headerLength] == '\n')) continue;
        while (whitespace(*row)) ++row;
        if (!*row) continue;
        Item item;
        if (!parseItem(row, item)) {
            std::snprintf(error, sizeof error, "Invalid catalog record at CSV line %d.", lineNumber);
            break;
        }
        char key[16];
        std::snprintf(key, sizeof key, "%d", item.id);
        if (ids.find(key)) {
            std::snprintf(error, sizeof error, "Duplicate item ID %d at CSV line %d.", item.id, lineNumber);
            break;
        }
        *ids.ensure(key) = true;
        parsed.push(item);
    }
    if (!error[0] && std::ferror(input)) std::snprintf(error, sizeof error, "Catalog read failed.");
    std::fclose(input);
    if (!error[0] && parsed.empty()) std::snprintf(error, sizeof error, "The catalog has no items.");
    if (error[0]) return false;

    for (int i = 0; i < parsed.size(); ++i) items_.push(parsed[i]);
    // The catalog array is complete before any tree stores pointers into it.
    for (int i = 0; i < items_.size(); ++i) {
        const Item& item = items_[i];
        counts_.push(0);
        titles_.insert(&item);
        times_.insert(&item);
        indexText(item.title, i);
        indexText(item.category, i);
        for (int j = 0; j < item.tagCount; ++j) indexText(item.tags[j].text, i);
    }
    loaded_ = true;
    return true;
}

void SearchEngine::indexText(const char* text, int slot) {
    tokens(text, [&](const Word& word, bool fits) {
        if (!fits || stops_.find(word.text)) return;
        auto* posting = index_.ensure(word.text);
        if (posting->empty() || (*posting)[posting->size() - 1] != slot) posting->push(slot);
    });
}

int editDistance(const char* a, const char* b) {
    DynamicArray<int> row;
    const int width = static_cast<int>(std::strlen(b));
    for (int j = 0; j <= width; ++j) row.push(j);
    for (int i = 1; a[i - 1]; ++i) {
        int diagonal = row[0];
        row[0] = i;
        for (int j = 1; j <= width; ++j) {
            const int above = row[j];
            const int deletion = above + 1;
            const int insertion = row[j - 1] + 1;
            const int substitution = diagonal + (a[i - 1] != b[j - 1]);
            const int gap = deletion < insertion ? deletion : insertion;
            row[j] = gap < substitution ? gap : substitution;
            diagonal = above;
        }
    }
    return row[width];
}

Word SearchEngine::correction(const char* token) {
    MinHeap<Spelling, SpellingOrder> choices;
    const int length = static_cast<int>(std::strlen(token));
    index_.each([&](const char* word, const DynamicArray<int>& postings) {
        const int difference = static_cast<int>(std::strlen(word)) - length;
        if (difference < -2 || difference > 2) return;
        const int distance = editDistance(token, word);
        if (distance > 2) return;
        Spelling candidate;
        std::strcpy(candidate.word.text, word);
        candidate.distance = distance;
        candidate.frequency = postings.size();
        choices.push(candidate);
    });
    if (!choices.size()) return {};
    minMap_.reset("Spelling candidates before extraction");
    std::snprintf(minMap_.caption, sizeof minMap_.caption, "Before extraction   /   Edits from %.120s", token);
    for (int i = 0; i < choices.size(); ++i) {
        MapNode node;
        const auto& candidate = choices.at(i);
        std::strcpy(node.label.text, candidate.word.text);
        std::snprintf(node.detail, sizeof node.detail, "%d edits   /   %d cards", candidate.distance, candidate.frequency);
        minMap_.nodes.push(node);
    }
    Spelling best;
    choices.extract(best);
    return best.word;
}

namespace {
template<class Heap>
void capture(StructureMap& map, const Heap& heap, const char* title, const char* format) {
    map.reset(title);
    for (int i = 0; i < heap.size(); ++i) {
        MapNode node;
        const Match& match = heap.at(i);
        std::strcpy(node.label.text, match.item->title);
        std::snprintf(node.detail, sizeof node.detail, format, match.score, match.item->id);
        map.nodes.push(node);
    }
}
}

void SearchEngine::smart(const char* text, Results& out, bool record) {
    Query typed;
    std::snprintf(typed.text, sizeof typed.text, "%s", text);
    out.clear();
    lastQuery_ = typed;
    minMap_.reset("No spelling candidates for this query");
    if (record) {
        for (const char* p = typed.text; *p; ++p) {
            if (!whitespace(*p)) { history_.visit(typed); break; }
        }
    }
    DynamicArray<int> touched;
    HashTable<Word> seen;
    Query proposed;
    bool corrected = false;
    bool suggestionFits = true;
    tokens(typed.text, [&](const Word& word, bool fits) {
        if (!fits) { suggestionFits = false; return; }
        if (stops_.find(word.text)) { appendWord(proposed, word.text, suggestionFits); return; }
        if (const Word* previous = seen.find(word.text)) {
            appendWord(proposed, previous->text, suggestionFits);
            return;
        }
        const auto* postings = index_.find(word.text);
        Word substitute = word;
        if (postings) {
            for (int i = 0; i < postings->size(); ++i) {
                const int slot = (*postings)[i];
                if (counts_[slot] == 0) touched.push(slot);
                ++counts_[slot];
            }
        } else {
            const Word guess = correction(word.text);
            if (guess.text[0]) { substitute = guess; corrected = true; }
        }
        *seen.ensure(word.text) = substitute;
        appendWord(proposed, substitute.text, suggestionFits);
    });
    if (corrected && suggestionFits) out.suggestion = proposed;

    MaxHeap<Match, ScoreOrder> ranking;
    const Query normalizedQuery = normalized(typed.text);
    for (int i = 0; i < touched.size(); ++i) {
        const int slot = touched[i];
        const Item& item = items_[slot];
        const bool exact = std::strcmp(normalizedQuery.text, normalized(item.title).text) == 0;
        ranking.push({&item, counts_[slot] * 5.0 + (exact ? 10.0 : 0.0)});
        counts_[slot] = 0;
    }
    capture(maxMap_, ranking, "Search scores before extraction", "%.0f points   /   #%d");
    std::snprintf(maxMap_.caption, sizeof maxMap_.caption, "Before extraction   /   Search scores for %.159s", typed.text);
    out.total = touched.size();
    Match next;
    while (ranking.extract(next)) out.rows.push(next);
}

void SearchEngine::shortest(Results& out) {
    out.clear();
    MinHeap<Match, ShortestOrder> queue;
    for (int i = 0; i < size(); ++i) queue.push({&items_[i], static_cast<double>(items_[i].minutes)});
    capture(minMap_, queue, "Before extraction   /   Shortest practice time", "%.0f min   /   #%d");
    Match next;
    while (queue.extract(next)) out.rows.push(next);
    out.total = out.rows.size();
}

void SearchEngine::browse(const char* prefix, Results& out) {
    out.clear();
    while (whitespace(*prefix)) ++prefix;
    Query trimmed;
    std::snprintf(trimmed.text, sizeof trimmed.text, "%s", prefix);
    auto length = std::strlen(trimmed.text);
    while (length && whitespace(trimmed.text[length - 1])) trimmed.text[--length] = '\0';
    prefix_ = trimmed;
    titles_.range([&](const Item* item) { return alphabetical(item->title, trimmed.text, true); },
                  [&](const Item* item) { out.rows.push({item, 0}); });
    out.total = out.rows.size();
}

void SearchEngine::timeRange(int low, int high, Results& out) {
    out.clear();
    low_ = low;
    high_ = high;
    if (low < 0 || low > high) return;
    times_.range([&](const Item* item) {
        if (item->minutes < low) return -1;
        return item->minutes > high ? 1 : 0;
    }, [&](const Item* item) { out.rows.push({item, 0}); });
    out.total = out.rows.size();
}

bool hasTag(const Item& item, const char* tag) {
    for (int i = 0; i < item.tagCount; ++i)
        if (std::strcmp(item.tags[i].text, tag) == 0) return true;
    return false;
}

double jaccard(const Item& a, const Item& b) {
    int intersection = 0;
    for (int i = 0; i < a.tagCount; ++i)
        if (hasTag(b, a.tags[i].text)) ++intersection;
    const int combined = a.tagCount + b.tagCount - intersection;
    return combined > 0 ? static_cast<double>(intersection) / combined : 0;
}

void SearchEngine::recommend(const Item& selected, Results& out) {
    recent_.pushBack(selected.id);
    if (++recentSize_ > 10) { recent_.remove(recent_.first()); --recentSize_; }
    out.clear();
    MaxHeap<Match, ScoreOrder> ranking;
    for (int i = 0; i < size(); ++i) {
        const Item& candidate = items_[i];
        if (candidate.id == selected.id) continue;
        const double similarity = jaccard(selected, candidate);
        if (similarity > 0) ranking.push({&candidate, similarity});
    }
    capture(maxMap_, ranking, "Recommendations", "%.3f match   /   #%d");
    std::snprintf(maxMap_.caption, sizeof maxMap_.caption, "Before extraction   /   Similarity to %s", selected.title);
    out.total = ranking.size();
    Match next;
    while (out.rows.size() < 4 && ranking.extract(next)) out.rows.push(next);
}

bool SearchEngine::back(Query& out) {
    const auto* node = history_.back();
    if (node) out = node->value;
    return node != nullptr;
}
bool SearchEngine::forward(Query& out) {
    const auto* node = history_.forward();
    if (node) out = node->value;
    return node != nullptr;
}

namespace {
template<class Node, class Predicate>
int copyBranch(const Node* root, StructureMap& map, int parent, Predicate& matches) {
    if (!root) return -1;
    MapNode entry;
    const Item& item = *root->value;
    std::strcpy(entry.label.text, item.title);
    std::snprintf(entry.detail, sizeof entry.detail, "%d min   /   #%d   /   h %d", item.minutes, item.id, root->height);
    entry.parent = parent;
    entry.highlighted = matches(item);
    const int index = map.nodes.size();
    if (entry.highlighted && map.focus < 0) map.focus = index;
    map.nodes.push(entry);
    // Recursive pushes can reallocate the backing array.
    int left = copyBranch(root->left, map, index, matches);
    int right = copyBranch(root->right, map, index, matches);
    map.nodes[index].left = left;
    map.nodes[index].right = right;
    return index;
}
}

const StructureMap& SearchEngine::inspect(MapKind kind, StructureMap& map) const {
    if (kind == MapKind::Max) return maxMap_;
    if (kind == MapKind::Min) return minMap_;
    map.reset("");
    if (kind == MapKind::Titles || kind == MapKind::Times) {
        map.focus = -1;
        if (kind == MapKind::Titles) {
            auto matches = [&](const Item& it) { return prefix_.text[0] && !alphabetical(it.title, prefix_.text, true); };
            copyBranch(titles_.root(), map, -1, matches);
            std::snprintf(map.caption, sizeof map.caption, "Title order   /   Height %d   /   Prefix   %s", titles_.height(),
                          prefix_.text[0] ? prefix_.text : "all");
        } else {
            auto matches = [&](const Item& it) { return it.minutes >= low_ && it.minutes <= high_; };
            copyBranch(times_.root(), map, -1, matches);
            std::snprintf(map.caption, sizeof map.caption, "Minutes then ID   /   Height %d   /   Green nodes match the last time range", times_.height());
        }
        if (map.focus < 0) map.focus = 0;
    } else if (kind == MapKind::Hash) {
        HashTable<bool> words;
        tokens(lastQuery_.text, [&](const Word& w, bool fits) { if (fits) words.ensure(w.text); });
        std::snprintf(map.caption, sizeof map.caption, "%d buckets   /   Equal bucket numbers form a collision chain   /   Last query   %.130s",
                      index_.bucketCount(), lastQuery_.text);
        index_.each([&](const char* word, const DynamicArray<int>& slots) {
            MapNode node;
            node.bucket = static_cast<int>(index_.bucketFor(word));
            std::strcpy(node.label.text, word);
            std::snprintf(node.detail, sizeof node.detail, "Bucket %u   /   %d %s", index_.bucketFor(word), slots.size(), slots.size() == 1 ? "card" : "cards");
            node.highlighted = words.find(word) != nullptr;
            if (node.highlighted) map.focus = map.nodes.size();
            map.nodes.push(node);
        });
    } else if (kind == MapKind::History) {
        map.reset("Session searches   /   Green marks the current query   /   Alt + Left or Right moves the cursor");
        for (auto* q = history_.head(); q; q = q->next) {
            MapNode node;
            node.label = q->value;
            node.highlighted = q == history_.current();
            if (node.highlighted) map.focus = map.nodes.size();
            std::snprintf(node.detail, sizeof node.detail, "%s   %s", q->prev ? "< prev" : "Head", q->next ? "next >" : "Tail");
            map.nodes.push(node);
        }
    } else {
        std::snprintf(map.caption, sizeof map.caption, "Card storage   /   %d used slots   /   Capacity %d   /   CSV insertion order", size(), items_.capacity());
        for (int i = 0; i < size(); ++i) {
            MapNode node;
            std::strcpy(node.label.text, items_[i].title);
            std::snprintf(node.detail, sizeof node.detail, "Slot %d   /   #%d", i, items_[i].id);
            map.nodes.push(node);
        }
    }
    return map;
}
