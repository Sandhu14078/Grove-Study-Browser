#include "SearchEngine.h"
#include <iostream>
#include <fstream>
using namespace std;

bool letterOrDigit(char c) {
    c = lower(c);
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

// Move pos to the next word, then copy it in lowercase.
bool nextWord(const char text[], int& pos, char word[]) {
    while (text[pos] && !letterOrDigit(text[pos])) pos++;
    int n = 0;
    while (letterOrDigit(text[pos])) {
        if (n < WordCapacity - 1) word[n++] = lower(text[pos]);
        pos++;
    }
    word[n] = 0;
    return n > 0;
}

bool ignored(const char word[]) {
    const char words[][10] = {"a","an","and","are","at","best","for","from","in",
                              "is","of","on","or","please","the","to","with"};
    for (int i = 0; i < 17; i++) {
        if (strcmp(words[i], word) == 0) return true;
    }
    return false;
}

bool SearchEngine::indexText(const char text[], int slot) {
    int pos = 0;
    char word[WordCapacity];
    while (nextWord(text, pos, word)) {
        if (!ignored(word) && !index.insert(word, slot)) return false;
    }
    return true;
}

bool SearchEngine::load(const char path[]) {
    if (cardCount != 0) return false;
    ifstream file(path);
    if (!file) {
        cerr << "Cannot open " << path << endl;
        return false;
    }
    char line[3100];
    int lineNumber = 0;
    while (file.getline(line, 3100)) {
        lineNumber++;
        if (lineNumber == 1 && strncmp(line, "ID,Title,", 9) == 0) continue;
        if (line[0] == 0) continue;
        if (cardCount == MaxCards) {
            cerr << "Too many cards" << endl;
            return false;
        }
        Item& row = cards[cardCount];
        if (!parseItem(line, row)) {
            cerr << "Invalid card on line " << lineNumber << endl;
            return false;
        }
        for (int j = 0; j < cardCount; j++) {
            if (cards[j].id == row.id) {
                cerr << "Duplicate ID on line " << lineNumber << endl;
                return false;
            }
        }
        cardCount++;
    }
    if (!file.eof() || file.bad() || cardCount == 0) return false;
    file.close();

    for (int i = 0; i < cardCount; i++) {
        Item& row = cards[i];
        titles.root = titles.insert(titles.root, &row);
        times.root = times.insert(times.root, &row);
        if (!indexText(row.title, i)) return false;
        if (!indexText(row.category, i)) return false;
        for (int j = 0; j < row.tagCount; j++) {
            if (!indexText(row.tags[j].text, i)) return false;
        }
    }
    cout << cardCount << " cards loaded from " << path << endl;
    return true;
}

// dp[i][j] counts edits between the first i and j letters.
int editDistance(const char a[], const char b[]) {
    int dp[WordCapacity][WordCapacity];
    int n = strlen(a);
    int m = strlen(b);
    for (int i = 0; i <= n; i++) dp[i][0] = i;
    for (int j = 0; j <= m; j++) dp[0][j] = j;
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            int best = dp[i - 1][j - 1];
            if (a[i - 1] != b[j - 1]) best++;
            if (dp[i - 1][j] + 1 < best) best = dp[i - 1][j] + 1;
            if (dp[i][j - 1] + 1 < best) best = dp[i][j - 1] + 1;
            dp[i][j] = best;
        }
    }
    return dp[n][m];
}

Entry* SearchEngine::correction(const char word[]) {
    Heap choices;
    choices.smallestFirst = true;
    for (int i = 0; i < Buckets; i++) {
        Entry* node = index.bucket[i];
        while (node != nullptr) {
            int distance = editDistance(word, node->word);
            if (distance <= 2) {
                HeapEntry candidate;
                candidate.word = node;
                candidate.priority = distance;
                choices.push(candidate);
            }
            node = node->next;
        }
    }
    capture(minMap, choices, "Spelling candidates before extraction");
    if (choices.count == 0) return nullptr;
    return choices.extract().word;
}

bool appendWord(char text[], const char word[]) {
    int n = strlen(text);
    if (n + (n > 0) + strlen(word) >= QueryCapacity) return false;
    if (n > 0) strcat(text, " ");
    strcat(text, word);
    return true;
}

Query normalized(const char text[]) {
    Query result;
    char word[WordCapacity];
    int pos = 0;
    while (nextWord(text, pos, word)) appendWord(result.text, word);
    return result;
}

void SearchEngine::smart(const char query[], Results& out, bool record) {
    out.clear();
    minMap.reset("No spelling candidates");
    if (strlen(query) >= QueryCapacity) return;
    strcpy(lastQuery.text, query);
    Query clean = normalized(query);
    if (record && clean.text[0]) history.visit(lastQuery);

    int hits[MaxCards] = {};
    Word seen[QueryCapacity];
    Word replacement[QueryCapacity];
    int used = 0;
    Query proposed;
    bool fits = true;
    bool changed = false;
    int pos = 0;
    char word[WordCapacity];
    while (nextWord(query, pos, word)) {
        int j = 0;
        while (j < used && strcmp(seen[j].text, word) != 0) j++;
        if (j == used) {
            strcpy(seen[j].text, word);
            strcpy(replacement[j].text, word);
            used++;
            if (!ignored(word)) {
                Entry* match = index.find(word);
                if (match != nullptr) {
                    for (int i = 0; i < match->count; i++) {
                        int slot = match->slots[i];
                        hits[slot]++;
                    }
                } else {
                    Entry* guess = correction(word);
                    if (guess != nullptr) {
                        strcpy(replacement[j].text, guess->word);
                        changed = true;
                    }
                }
            }
        }
        if (!appendWord(proposed.text, replacement[j].text)) fits = false;
    }
    if (changed && fits) out.suggestion = proposed;

    Heap ranking;
    for (int i = 0; i < cardCount; i++) {
        if (hits[i] == 0) continue;
        HeapEntry result;
        result.card = &cards[i];
        result.priority = hits[i] * 5;
        Query title = normalized(cards[i].title);
        if (strcmp(clean.text, title.text) == 0) result.priority += 10;
        ranking.push(result);
    }
    capture(maxMap, ranking, "Search scores before extraction");
    while (ranking.count > 0) {
        HeapEntry best = ranking.extract();
        out.add(best.card, best.priority);
    }
}

void SearchEngine::browse(const char prefix[], Results& out) {
    out.clear();
    if (strlen(prefix) >= QueryCapacity) return;
    strcpy(lastPrefix.text, prefix);
    titles.browse(titles.root, prefix, out);
}

void SearchEngine::timeRange(int low, int high, Results& out) {
    out.clear();
    minimum = low;
    maximum = high;
    times.range(times.root, low, high, out);
}

void SearchEngine::shortest(Results& out) {
    out.clear();
    Heap queue;
    queue.smallestFirst = true;
    for (int i = 0; i < cardCount; i++) {
        HeapEntry task;
        task.card = &cards[i];
        task.priority = cards[i].minutes;
        queue.push(task);
    }
    capture(minMap, queue, "Practice minutes before extraction");
    while (queue.count > 0) {
        HeapEntry next = queue.extract();
        out.add(next.card, next.priority);
    }
}

double jaccard(const Item& a, const Item& b) {
    int shared = 0;
    for (int i = 0; i < a.tagCount; i++) {
        if (hasTag(b, a.tags[i].text)) shared++;
    }
    int distinct = a.tagCount + b.tagCount - shared;
    if (distinct == 0) return 0;
    return 1.0 * shared / distinct;
}

void SearchEngine::recommend(const Item& selected, Results& out) {
    out.clear();
    Heap ranking;
    for (int i = 0; i < cardCount; i++) {
        if (cards[i].id == selected.id) continue;
        HeapEntry candidate;
        candidate.card = &cards[i];
        candidate.priority = jaccard(selected, cards[i]);
        if (candidate.priority > 0) ranking.push(candidate);
    }
    capture(maxMap, ranking, "Related cards before extraction");
    int matches = ranking.count;
    while (ranking.count > 0 && out.count < 4) {
        HeapEntry best = ranking.extract();
        out.add(best.card, best.priority);
    }
    out.total = matches;
}
