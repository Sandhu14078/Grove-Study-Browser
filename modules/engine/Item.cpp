#include "Item.h"
#include <climits>
using namespace std;

bool whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

char lower(char c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    return c;
}

// In prefix mode "AVL rotations" matches "AVL".
int alphabetical(const char a[], const char b[], bool prefix) {
    int i = 0;
    while (a[i] && b[i] && lower(a[i]) == lower(b[i])) i++;
    if (prefix && b[i] == 0) return 0;
    return lower(a[i]) - lower(b[i]);
}

bool parseMinutes(const char text[], int& minutes) {
    int i = 0;
    while (whitespace(text[i])) i++;
    if (text[i] < '0' || text[i] > '9') return false;
    minutes = 0;
    while (text[i] >= '0' && text[i] <= '9') {
        int digit = text[i] - '0';
        if (minutes > (INT_MAX - digit) / 10) return false;
        minutes = minutes * 10 + digit;
        i++;
    }
    while (whitespace(text[i])) i++;
    return text[i] == 0;
}

bool hasTag(const Item& card, const char tag[]) {
    for (int i = 0; i < card.tagCount; i++) {
        if (strcmp(card.tags[i].text, tag) == 0) return true;
    }
    return false;
}

// Read one field. A comma inside quotation marks belongs to the question.
bool readField(const char line[], int& i, char field[], int capacity, bool last) {
    int n = 0;
    bool quoted = line[i] == '"';
    if (quoted) i++;
    while (line[i]) {
        if (quoted && line[i] == '"') {
            i++;
            if (line[i] != '"') {
                quoted = false;
                break;
            }
        } else if (!quoted && line[i] == ',') {
            break;
        } else if (line[i] == '"') return false;
        if (n >= capacity - 1) return false;
        field[n] = line[i];
        n++;
        i++;
    }
    field[n] = 0;
    if (quoted || n == 0) return false;
    if (last) return line[i] == 0;
    if (line[i] != ',') return false;
    i++;
    return true;
}

bool parseItem(const char line[], Item& card) {
    char id[16], time[16], tags[1600];
    int pos = 0;
    if (!readField(line, pos, id, 16, false)) return false;
    if (!readField(line, pos, card.title, 128, false)) return false;
    if (!readField(line, pos, card.category, 48, false)) return false;
    if (!readField(line, pos, tags, 1600, false)) return false;
    if (!readField(line, pos, time, 16, false)) return false;
    if (!readField(line, pos, card.question, 112, false)) return false;
    if (!readField(line, pos, card.answer, 112, true)) return false;
    if (!parseMinutes(id, card.id) || card.id < 1) return false;
    if (!parseMinutes(time, card.minutes) || card.minutes < 1) return false;

    card.tagCount = 0;
    int i = 0;
    while (tags[i]) {
        Word tag;
        int n = 0;
        while (tags[i] && tags[i] != '|') {
            if (n == WordCapacity - 1) return false;
            tag.text[n++] = lower(tags[i++]);
        }
        if (n == 0) return false;
        if (!hasTag(card, tag.text)) {
            if (card.tagCount == MaxTags) return false;
            card.tags[card.tagCount++] = tag;
        }
        if (tags[i] == '|') {
            i++;
            if (!tags[i]) return false;
        }
    }
    return true;
}
