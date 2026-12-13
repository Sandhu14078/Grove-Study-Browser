#include "Item.h"
#include <climits>

namespace {
bool digit(char c) { return c >= '0' && c <= '9'; }

bool whole(const char*& p, int& value) {
    if (!digit(*p)) return false;
    value = 0;
    while (digit(*p)) {
        const int d = *p++ - '0';
        if (value > (INT_MAX - d) / 10) return false;
        value = value * 10 + d;
    }
    return true;
}

bool printable(const char* text) {
    while (*text) {
        if (*text < 32 || *text > 126) return false;
        ++text;
    }
    return true;
}

void trim(char* field) {
    char* begin = field;
    while (whitespace(*begin)) ++begin;
    int count = static_cast<int>(std::strlen(begin));
    while (count && whitespace(begin[count - 1])) --count;
    std::memmove(field, begin, count);
    field[count] = '\0';
}

bool readFields(const char* p, char (&fields)[7][512]) {
    for (int i = 0; i < 7; ++i) {
        while (*p == ' ' || *p == '\t') ++p;
        const bool quoted = *p == '"';
        if (quoted) ++p;
        bool closed = !quoted;
        int written = 0;
        while (*p && *p != '\r' && *p != '\n') {
            if (quoted && *p == '"') {
                ++p;
                if (*p != '"') { closed = true; break; }
            } else if (!quoted && *p == ',') break;
            else if (!quoted && *p == '"') return false;
            if (written == 511) return false;
            fields[i][written++] = *p++;
        }
        if (!closed) return false;
        fields[i][written] = '\0';
        trim(fields[i]);
        while (*p == ' ' || *p == '\t') ++p;
        if (i < 6) {
            if (*p++ != ',') return false;
        }
    }
    while (whitespace(*p)) ++p;
    return *p == '\0';
}

bool readTags(const char* p, Item& item) {
    if (!*p) return false;
    while (*p) {
        Word tag;
        int length = 0;
        while (*p && *p != '|') {
            if (length == WordCapacity - 1) return false;
            tag.text[length++] = lower(*p++);
        }
        trim(tag.text);
        if (!tag.text[0] || !printable(tag.text)) return false;
        bool duplicate = false;
        for (int i = 0; i < item.tagCount; ++i)
            if (std::strcmp(item.tags[i].text, tag.text) == 0) duplicate = true;
        if (!duplicate) {
            if (item.tagCount == MaxTags) return false;
            item.tags[item.tagCount++] = tag;
        }
        if (*p == '|' && !*++p) return false;
    }
    return true;
}
}

bool parseMinutes(const char* p, int& minutes) {
    while (whitespace(*p)) ++p;
    if (!whole(p, minutes)) return false;
    while (whitespace(*p)) ++p;
    return !*p;
}

bool parseItem(const char* line, Item& item) {
    char fields[7][512]{};
    if (!readFields(line, fields)) return false;

    Item row;
    const char* id = fields[0];
    if (!whole(id, row.id) || *id || row.id == 0 ||
        !fields[1][0] || !printable(fields[1]) || std::strlen(fields[1]) >= TitleCapacity ||
        !fields[2][0] || !printable(fields[2]) || std::strlen(fields[2]) >= CategoryCapacity ||
        !readTags(fields[3], row) || !parseMinutes(fields[4], row.minutes) ||
        row.minutes == 0 ||
        !fields[5][0] || !printable(fields[5]) || std::strlen(fields[5]) >= sizeof row.question ||
        !fields[6][0] || !printable(fields[6]) || std::strlen(fields[6]) >= sizeof row.answer) return false;
    std::strcpy(row.title, fields[1]);
    std::strcpy(row.category, fields[2]);
    std::strcpy(row.question, fields[5]);
    std::strcpy(row.answer, fields[6]);
    item = row;
    return true;
}
