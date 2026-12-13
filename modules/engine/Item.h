#pragma once
#include "../ds/HashTable.h"

inline constexpr int QueryCapacity = 160;
inline constexpr int TitleCapacity = 128;
inline constexpr int CategoryCapacity = 48;
inline constexpr int MaxTags = 24;

struct Word { char text[WordCapacity]{}; };
struct Query { char text[QueryCapacity]{}; };

struct Item {
    int id = 0;
    char title[TitleCapacity]{};
    char category[CategoryCapacity]{};
    Word tags[MaxTags]{};
    int tagCount = 0;
    int minutes = 0;
    char question[112]{};
    char answer[112]{};
};

inline char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }

inline bool alphanumeric(char c) {
    c = lower(c);
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

inline int alphabetical(const char* a, const char* b, bool prefix = false) {
    while (*a && *b && lower(*a) == lower(*b)) { ++a; ++b; }
    if (prefix && !*b) return 0;
    return static_cast<unsigned char>(lower(*a)) - static_cast<unsigned char>(lower(*b));
}

inline bool whitespace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Accepts whole minutes for inclusive time filters.
bool parseMinutes(const char* text, int& minutes);
bool parseItem(const char* line, Item& item);
