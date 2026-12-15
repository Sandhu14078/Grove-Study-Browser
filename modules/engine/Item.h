#pragma once
#include <cstring>

// Fixed limits keep every card at the same address while the program runs.
const int MaxCards = 200;
const int MaxWords = 1024;
const int WordCapacity = 64;
const int QueryCapacity = 160;
const int MaxTags = 24;

struct Word {
    char text[WordCapacity] = "";
};

struct Query {
    char text[QueryCapacity] = "";
};

struct Item {
    int id = 0;
    char title[128] = "";
    char category[48] = "";
    Word tags[MaxTags];
    int tagCount = 0;
    int minutes = 0;
    char question[112] = "";
    char answer[112] = "";
};

struct Match {
    const Item* item;
    double score;
};

struct Results {
    Match rows[MaxCards];
    int count = 0;
    int total = 0;
    Query suggestion;

    void clear() {
        count = 0;
        total = 0;
        suggestion.text[0] = 0;
    }

    void add(const Item* card, double score) {
        rows[count].item = card;
        rows[count].score = score;
        count++;
        total = count;
    }
};

bool whitespace(char c);
char lower(char c);
int alphabetical(const char a[], const char b[], bool prefix = false);
bool parseMinutes(const char text[], int& minutes);
bool parseItem(const char line[], Item& card);
bool hasTag(const Item& card, const char tag[]);
