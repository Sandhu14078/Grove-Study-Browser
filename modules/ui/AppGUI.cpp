#include "AppGUI.h"
#include <climits>
#include <cstdio>

namespace {
using namespace ui;
constexpr unsigned Width = 1440;
constexpr unsigned Height = 900;
constexpr int CatalogRows = 7;
constexpr int SearchRows = 5;
constexpr float Base = 248;
constexpr float TableWidth = 840;
constexpr float Right = 1110;
constexpr float RightWidth = 290;
constexpr float SearchTop = 546;
constexpr float CatalogTop = 391;
constexpr float RowHeight = 56;
constexpr float Rail = 216;

enum Structure : unsigned {
    Hash = 1u << 0, Max = 1u << 1, Min = 1u << 2,
    Tree = 1u << 3, Avl = 1u << 4, List = 1u << 5
};
struct StructureInfo {
    unsigned bit;
    const char* title;
    const char* detail;
    const char* cost;
};
const StructureInfo structures[] = {
    {Hash, "Hash table", "Inverted index and stop-word lookup", "Average O(1) key lookup"},
    {Max, "Max-heap", "Ranks results and tag similarity", "O(log n) insert / extract"},
    {Min, "Min-heap", "Time sort and spelling candidates", "O(log n) insert / extract"},
    {Tree, "Binary search tree", "Lists titles and matches prefixes", "O(h + k) prefix traversal"},
    {Avl, "AVL tree", "Balanced time index", "O(log n + k) range query"},
    {List, "Doubly linked list", "Search history and recently viewed IDs", "O(1) back / forward"}
};
const char* screens[] = {"Search", "Library", "Topic map", "Engine lab", "Live maps"};
const char* shortcuts[] = {"F1", "F2", "F3", "F4", "F5"};
const sf::FloatRect hero(Base, 114, 1152, 284);
const sf::FloatRect queryBox(280, 273, 507, 50);
const sf::FloatRect prefixBox(274, 267, 506, 48);
const sf::FloatRect minBox(274, 267, 226, 48);
const sf::FloatRect maxBox(512, 267, 226, 48);
const Button historyBack{{1050, 24, 90, 39}, "< Back"};
const Button historyForward{{1150, 24, 108, 39}, "Forward >"};
const Button reveal{{Right + 18, 706, 254, 44}, "Show answer"};
const Button older{{642, 436, 78, 32}, "< Prev"};
const Button newer{{801, 436, 82, 32}, "Next >"};
const Button searchShortcut{{1268, 24, 132, 39}, "Search  Ctrl+L"};
const Button searchButton{{799, 273, 122, 50}, "Search"};
const Button filterButton{{792, 267, 135, 48}, "Apply filter"};
const Button rangeButton{{750, 267, 150, 48}, "Apply range"};
const Button demoQueries[] = {
    {{334, 342, 150, 30}, "Binary search"},
    {{494, 342, 129, 30}, "AVL rotations"},
    {{633, 342, 114, 30}, "BFS"}
};
const Button suggestionButton{{Base + 16, 478, 808, 31}, ""};
const Button catalogModes[] = {
    {{274, 205, 179, 39}, "Title A-Z"},
    {{464, 205, 178, 39}, "Shortest first"},
    {{653, 205, 178, 39}, "Time range"}
};
const Button viewCatalog{{Right + 18, 728, 254, 44}, "Open library"};
const Button viewRelated{{Right + 18, 768, 254, 44}, "Explore related topics"};
const Button viewLab{{Right + 18, 782, 254, 44}, "Open engine lab"};
const Button previous{{Base + 597, 800, 103, 37}, "Previous"};
const Button next{{Base + 712, 800, 108, 37}, "Next page"};
const Button relatedBrowse{{Base + 45, 363, 160, 43}, "Browse library"};
const Button openCard{{777, 702, 195, 44}, "Open practice card"};
const Button chooseAnother{{1222, 120, 178, 43}, "Back to library"};
const Button back{{Base + 20, 798, 112, 39}, "Back"};
const Button forward{{Base + 143, 798, 113, 39}, "Forward"};
const Button clear{{Base + 425, 798, 131, 39}, "Clear history"};

sf::FloatRect navBox(int i) { return {16, 145.0f + 57 * i, 183, 48}; }
sf::FloatRect itemBox(int i, float top) { return {Base + 13, top + RowHeight * i, 814, RowHeight - 4}; }
sf::FloatRect recBox(int i) { return {1031, 260.0f + 127 * i, 369, 113}; }
sf::FloatRect historyBox(int i) { return {Base + 19, 531.0f + i * 49, 537, 43}; }

const sf::Vector2f graphNodes[] = {{378, 324}, {868, 324}, {378, 566}, {868, 566}};
const sf::Vector2f graphCenter(623, 447);

sf::FloatRect graphBox(int i) {
    return {graphNodes[i].x - 103, graphNodes[i].y - 26, 206, 52};
}

void panel(sf::RenderTarget& area, sf::FloatRect box) {
    rounded(area, {box.left, box.top + 4, box.width, box.height}, sf::Color(228, 234, 229), 16);
    rounded(area, box, paper, 16, border);
}

void divider(sf::RenderTarget& area, float x, float y, float length) {
    rect(area, {x, y, length, 1}, border);
}

void pill(sf::RenderTarget& area, const sf::Font& font, sf::FloatRect box, const char* caption,
          sf::Color fill, sf::Color color, unsigned size = 12) {
    rounded(area, box, fill, box.height / 2);
    centerText(area, font, caption, box, size, color);
}

// Fit a card to the sidebar, wrapping at spaces whenever possible.
void cardText(sf::RenderTarget& area, const sf::Font& font, const char* value, float y) {
    for (unsigned size = 16; size >= 10; --size) {
        char lines[5][112]{};
        const char* start = value;
        int count = 0;
        while (*start && count < 5) {
            char* line = lines[count++];
            int n = 0, split = 0;
            while (start[n]) {
                line[n] = start[n];
                if (width(font, line, size) > 250) break;
                if (start[n++] == ' ') split = n;
            }
            if (start[n] && split) n = split;
            line[n] = 0;
            start += n;
            while (*start == ' ') ++start;
        }
        if (*start) continue;
        for (int i = 0; i < count; ++i)
            text(area, font, lines[i], Right + 18, y + i * 21, size, ink);
        return;
    }
}

sf::Color categoryColor(const char* category) {
    if (std::strcmp(category, "Trees") == 0) return sf::Color(226, 216, 254);
    if (std::strcmp(category, "Searching") == 0) return sf::Color(218, 226, 255);
    if (std::strcmp(category, "Arrays") == 0) return sf::Color(255, 228, 198);
    if (std::strcmp(category, "Linear") == 0) return sf::Color(250, 222, 233);
    if (std::strcmp(category, "Graphs") == 0) return sf::Color(234, 244, 203);
    if (std::strcmp(category, "Sorting") == 0) return sf::Color(212, 241, 226);
    if (std::strcmp(category, "Hashing") == 0) return sf::Color(215, 240, 251);
    return sf::Color(226, 230, 245);
}

void categoryIcon(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect box, const Item& item) {
    rounded(target, box, categoryColor(item.category), box.width / 4);
    const char initial[] = {item.category[0], '\0'};
    centerText(target, font, initial, box, static_cast<unsigned>(box.width * .46f), ink);
}

void tags(sf::RenderTarget& target, const sf::Font& font, const Item& item, float x, float y,
          float maxWidth, int maxLines) {
    const float edge = x + maxWidth;
    float column = x;
    for (int i = 0; i < item.tagCount; ++i) {
        const char* value = item.tags[i].text;
        const float w = std::fmin(width(font, value, 12) + 20, maxWidth);
        if (column + w > edge) {
            if (--maxLines == 0) return;
            y += 29;
            column = x;
        }
        rounded(target, {column, y, w, 23}, blueSoft, 11);
        text(target, font, value, column + 9, y + 3, 12, blue, w - 16);
        column += w + 7;
    }
}

const sf::Color graphLine(105, 161, 158);
const sf::Color mutedGraphLine(63, 105, 111);

// Highlight the comparisons made while finding 6 in a binary search tree.
void searchPath(sf::RenderTarget& target, const sf::Font& font) {
    const sf::Vector2f nodes[] = {{1175, 170}, {1079, 246}, {1271, 246},
                                 {1031, 322}, {1127, 322}, {1223, 322}, {1319, 322}};
    const char* values[] = {"8", "3", "12", "1", "6", "10", "14"};
    for (int i = 1; i < 7; ++i)
        segment(target, nodes[(i - 1) / 2], nodes[i], i == 1 || i == 4 ? lime : graphLine, 2);
    for (int i = 0; i < 7; ++i) {
        const auto n = nodes[i];
        const bool path = i == 0 || i == 1 || i == 4;
        if (i == 4) circle(target, n, 29, sf::Color::Transparent, lime);
        circle(target, n, 22, i == 4 ? lime : navy, path ? lime : graphLine, 2);
        centerText(target, font, values[i], {n.x - 22, n.y - 22, 44, 44}, 17, i == 4 ? navy : darkInk);
    }
    centerText(target, font, "Finding 6 in a binary search tree", {975, 356, 400, 25}, 14, darkMuted);
}
}

int AppGUI::catalogPages() const {
    return catalogResults_.rows.empty() ? 1 : (catalogResults_.rows.size() + CatalogRows - 1) / CatalogRows;
}

void AppGUI::publish(const char* name, const char* subject, unsigned mask, int count, sf::Int64 elapsed) {
    operation_.name = name;
    std::snprintf(operation_.subject, sizeof operation_.subject, "%s", subject);
    operation_.structures = mask;
    operation_.count = count;
    operation_.microseconds = elapsed;
}

void AppGUI::navigate(Screen screen) {
    screen_ = screen;
    if (screen == Maps) { mapInput_.value[0] = 0; refreshMap(); return; }
    focus_ = screen == Discover ? SearchField : NoField;
    query_.selectAll = prefix_.selectAll = minimum_.selectAll = maximum_.selectAll = false;
}

void AppGUI::search(bool record, bool history) {
    sf::Clock clock;
    if (record) {
        bool meaningful = false;
        for (const char* p = query_.value; *p; ++p)
            if (!whitespace(*p)) { meaningful = true; break; }
        record = meaningful;
    }
    selected_ = nullptr;
    recommendations_.clear();
    engine_.smart(query_.value, searchResults_, record);
    searchStart_ = 0;
    applied_ = {};
    std::strcpy(applied_.text, query_.value);
    searched_ = true;
    unsigned mask = Hash;
    if (searchResults_.total) mask |= Max;
    if (searchResults_.suggestion.text[0]) mask |= Min;
    if (record || history) mask |= List;
    publish(history ? "Restore search" : "Rank search results",
            applied_.text[0] ? applied_.text : "Empty query", mask, searchResults_.total,
            clock.getElapsedTime().asMicroseconds());
}

void AppGUI::browse(bool record) {
    sf::Clock clock;
    catalogPage_ = 0;
    invalidRange_ = false;
    unsigned mask = Tree;
    const char* name = "Browse A-Z";
    char subject[QueryCapacity] = "All study cards";
    if (mode_ == Alphabetical) {
        engine_.browse(prefix_.value, catalogResults_);
        if (prefix_.value[0]) std::strcpy(subject, prefix_.value);
    } else if (mode_ == Shortest) {
        engine_.shortest(catalogResults_);
        name = "Sort by duration";
        mask = Min;
    } else {
        int low = 0;
        int high = INT_MAX;
        invalidRange_ = (minimum_.value[0] && !parseMinutes(minimum_.value, low)) ||
                        (maximum_.value[0] && !parseMinutes(maximum_.value, high)) || low > high;
        if (invalidRange_) {
            catalogResults_.clear();
            publish("Validate time bounds", "Time range needs correction", 0, 0,
                    clock.getElapsedTime().asMicroseconds());
            return;
        }
        engine_.timeRange(low, high, catalogResults_);
        name = "Filter by time";
        mask = Avl;
        std::snprintf(subject, sizeof subject, "Min %s  /  Max %s",
                      minimum_.value[0] ? minimum_.value : "any", maximum_.value[0] ? maximum_.value : "any");
    }
    if (record) publish(name, subject, mask, catalogResults_.total, clock.getElapsedTime().asMicroseconds());
}

void AppGUI::rerun(const Query& query, bool record) {
    const bool inspecting = screen_ == Maps;
    if (!inspecting) navigate(Discover);
    query_.selectAll = false;
    std::strcpy(query_.value, query.text);
    search(record, true);
    if (inspecting) {
        mapInput_.value[0] = 0;
        refreshMap();
    }
}

void AppGUI::select(const Item& item) {
    sf::Clock clock;
    revealed_ = false;
    selected_ = &item;
    engine_.recommend(item, recommendations_);
    publish("Rank related topics", item.title, List | Max, recommendations_.total,
            clock.getElapsedTime().asMicroseconds());
}

void AppGUI::click(sf::Vector2f mouse) {
    if (screen_ == Lab) {
        for (int i = 0; i < 6; ++i)
            if (hit({Base + 24 + 185.f*i, 352, 171, 55}, mouse)) {
                mapKind_ = static_cast<MapKind>(i);
                navigate(Maps);
                return;
            }
    }
    Query restored;
    if (hit(historyBack.box, mouse)) {
        if (engine_.back(restored)) rerun(restored, false);
        return;
    }
    if (hit(historyForward.box, mouse)) {
        if (engine_.forward(restored)) rerun(restored, false);
        return;
    }
    if ((screen_ == Discover || screen_ == Catalog) && selected_ && hit(reveal.box, mouse)) {
        revealed_ = !revealed_;
        return;
    }
    if (hit(searchShortcut.box, mouse)) { navigate(Discover); query_.selectAll = true; return; }
    for (int i = 0; i < 5; ++i) {
        if (hit(navBox(i), mouse)) { navigate(static_cast<Screen>(i)); return; }
    }
    query_.selectAll = prefix_.selectAll = minimum_.selectAll = maximum_.selectAll = false;
    focus_ = NoField;
    if (screen_ == Maps) { mapClick(mouse); return; }
    if (screen_ == Discover) {
        if (hit(queryBox, mouse)) { focus_ = SearchField; return; }
        if (hit(searchButton.box, mouse)) { search(); return; }
        for (const auto& example : demoQueries) {
            if (!hit(example.box, mouse)) continue;
            std::strcpy(query_.value, example.label);
            focus_ = SearchField;
            search();
            return;
        }
        if (searchResults_.suggestion.text[0] && hit(suggestionButton.box, mouse)) {
            std::strcpy(query_.value, searchResults_.suggestion.text);
            focus_ = SearchField;
            search();
            return;
        }
        if (!selected_ && hit(viewCatalog.box, mouse)) { navigate(Catalog); return; }
        if (!selected_ && hit(viewLab.box, mouse)) { navigate(Lab); return; }
        if (selected_ && hit(viewRelated.box, mouse)) { navigate(Related); return; }
        const Results& shown = searched_ ? searchResults_ : preview_;
        if (hit(older.box, mouse) && searchStart_ > 0) { searchStart_ -= SearchRows; return; }
        if (hit(newer.box, mouse) && searchStart_ + SearchRows < shown.total) { searchStart_ += SearchRows; return; }
        for (int i = 0; i < SearchRows && searchStart_ + i < shown.rows.size(); ++i)
            if (hit(itemBox(i, SearchTop), mouse)) { select(*shown.rows[searchStart_ + i].item); return; }
    } else if (screen_ == Catalog) {
        for (int i = 0; i < 3; ++i) {
            if (!hit(catalogModes[i].box, mouse)) continue;
            mode_ = static_cast<Mode>(i);
            focus_ = mode_ == Alphabetical ? PrefixField : mode_ == Range ? Minimum : NoField;
            browse();
            return;
        }
        if (mode_ == Alphabetical) {
            if (hit(prefixBox, mouse)) { focus_ = PrefixField; return; }
            if (hit(filterButton.box, mouse)) { browse(); return; }
        } else if (mode_ == Range) {
            if (hit(minBox, mouse)) { focus_ = Minimum; return; }
            if (hit(maxBox, mouse)) { focus_ = Maximum; return; }
            if (hit(rangeButton.box, mouse)) { browse(); return; }
        }
        if (hit(previous.box, mouse) && catalogPage_ > 0) { --catalogPage_; return; }
        if (hit(next.box, mouse) && catalogPage_ + 1 < catalogPages()) { ++catalogPage_; return; }
        if (selected_ && hit(viewRelated.box, mouse)) { navigate(Related); return; }
        for (int i = 0; i < CatalogRows && catalogPage_ * CatalogRows + i < catalogResults_.rows.size(); ++i)
            if (hit(itemBox(i, CatalogTop), mouse)) {
                select(*catalogResults_.rows[catalogPage_ * CatalogRows + i].item);
                return;
            }
    } else if (screen_ == Related) {
        if (selected_ && hit(openCard.box, mouse)) { navigate(Catalog); return; }
        if (hit(chooseAnother.box, mouse) || (!selected_ && hit(relatedBrowse.box, mouse))) {
            navigate(Catalog);
            return;
        }
        for (int i = 0; i < recommendations_.rows.size(); ++i)
            if (hit(recBox(i), mouse) || hit(graphBox(i), mouse)) {
                select(*recommendations_.rows[i].item);
                return;
            }
    } else if (screen_ == Lab) {
        Query query;
        if (hit(back.box, mouse)) {
            if (engine_.back(query)) rerun(query, false);
            return;
        }
        if (hit(forward.box, mouse)) {
            if (engine_.forward(query)) rerun(query, false);
            return;
        }
        if (hit(clear.box, mouse) && engine_.history().tail()) {
            sf::Clock clock;
            engine_.clearHistory();
            publish("Clear search history", "This session", List, 0, clock.getElapsedTime().asMicroseconds());
            return;
        }
        auto* node = engine_.history().tail();
        for (int i = 0; node && i < 5; ++i, node = node->prev) {
            if (!hit(historyBox(i), mouse)) continue;
            const Query copy = node->value;
            rerun(copy, true);
            return;
        }
    }
}

void AppGUI::input(sf::Uint32 code) {
    if (screen_ == Maps && focus_ == MapField) mapInput_.input(code);
    else if (screen_ == Discover && focus_ == SearchField) {
        query_.input(code);
        if (std::strcmp(query_.value, applied_.text) != 0) searchResults_.suggestion = {};
    } else if (screen_ == Catalog) {
        if (focus_ == PrefixField) prefix_.input(code);
        if (focus_ == Minimum) minimum_.input(code);
        if (focus_ == Maximum) maximum_.input(code);
    }
}

void AppGUI::key(const sf::Event::KeyEvent& event) {
    if (event.code >= sf::Keyboard::F1 && event.code <= sf::Keyboard::F5)
        navigate(static_cast<Screen>(event.code - sf::Keyboard::F1));
    if (event.control && event.code == sf::Keyboard::L) {
        navigate(Discover);
        query_.selectAll = true;
    }
    if (event.code == sf::Keyboard::Escape) {
        if (focus_ != NoField) focus_ = NoField;
        else window_.close();
        return;
    }
    if (event.code == sf::Keyboard::Enter) {
        if (screen_ == Maps) runMap();
        if (screen_ == Discover) search();
        if (screen_ == Catalog && mode_ != Shortest) browse();
    }
    if (event.code == sf::Keyboard::Tab && screen_ == Catalog && mode_ == Range)
        focus_ = focus_ == Minimum ? Maximum : Minimum;
    if (event.alt && (event.code == sf::Keyboard::Left || event.code == sf::Keyboard::Right)) {
        Query query;
        const bool found = event.code == sf::Keyboard::Left ? engine_.back(query) : engine_.forward(query);
        if (found) rerun(query, false);
    }
    if (event.control && event.code == sf::Keyboard::A) {
        if (focus_ == MapField) mapInput_.selectAll = true;
        if (focus_ == SearchField) query_.selectAll = true;
        if (focus_ == PrefixField) prefix_.selectAll = true;
        if (focus_ == Minimum) minimum_.selectAll = true;
        if (focus_ == Maximum) maximum_.selectAll = true;
    }
}

void AppGUI::shell(sf::Vector2f mouse) {
    rect(window_, {0, 0, Rail, Height}, navy);
    rounded(window_, {23, 27, 41, 41}, lime, 11);
    centerText(window_, bold_, "G", {23, 27, 41, 41}, 17, navy);
    text(window_, bold_, "Grove", 76, 27, 20, darkInk);
    text(window_, regular_, "DSA study browser", 77, 54, 12, darkMuted);
    rect(window_, {24, 102, 167, 1}, railHover);
    text(window_, bold_, "WORKSPACE", 28, 117, 11, darkMuted);
    for (int i = 0; i < 5; ++i) {
        const auto box = navBox(i);
        const bool active = static_cast<int>(screen_) == i;
        if (active || hit(box, mouse))
            rounded(window_, box, active ? sf::Color(43, 84, 86) : railHover, 9);
        if (active) rounded(window_, {box.left, box.top + 12, 3, 24}, lime, 1);
        text(window_, bold_, screens[i], box.left + 14, box.top + 12, 16, active ? darkInk : darkMuted);
        pill(window_, regular_, {box.left + 148, box.top + 15, 24, 18}, shortcuts[i],
             active ? lime : railHover, active ? navy : darkMuted, 10);
    }
    rounded(window_, {17, 770, 182, 96}, sf::Color(26, 56, 64), 12, sf::Color(59, 86, 95));
    circle(window_, {34, 793}, 4, lime);
    text(window_, bold_, "Local index", 45, 783, 13, darkInk);
    char recordCount[40];
    std::snprintf(recordCount, sizeof recordCount, "%d cards loaded", engine_.size());
    text(window_, regular_, recordCount, 29, 805, 12, darkMuted);
    text(window_, regular_, "C++17  /  SFML desktop", 29, 827, 11, darkMuted);

    rect(window_, {Rail, 0, Width - Rail, 88}, paper);
    divider(window_, Rail, 87, Width - Rail);
    text(window_, bold_, screens[screen_], Base, 25, 27, ink);
    const auto* current = engine_.history().current();
    historyBack.draw(window_, bold_, mouse, Tone::Quiet, current && current->prev);
    historyForward.draw(window_, bold_, mouse, Tone::Quiet, current && current->next);
    searchShortcut.draw(window_, bold_, mouse, Tone::Quiet, true, 12);

    rect(window_, {Rail, 865, Width - Rail, 35}, paper);
    divider(window_, Rail, 865, Width - Rail);
    circle(window_, {Base + 4, 883}, 3.5f, green);
    text(window_, bold_, operation_.name, Base + 15, 872, 13, green, 239);
    text(window_, regular_, operation_.subject, Base + 250, 872, 13, muted, 640);
    if (operation_.microseconds >= 0) {
        char metrics[80];
        std::snprintf(metrics, sizeof metrics, "%d matches   /   %.2f ms", operation_.count,
                      operation_.microseconds / 1000.0);
        text(window_, regular_, metrics, 1400 - width(regular_, metrics, 13), 872, 13, muted);
    }
}

void AppGUI::items(const Results& results, int start, int count, float top, bool ranked, sf::Vector2f mouse) {
    const float labelY = top - 34;
    text(window_, bold_, "TOPIC", Base + 24, labelY, 11, muted);
    text(window_, bold_, "CATEGORY", 652, labelY, 11, muted);
    if (ranked) text(window_, bold_, "SCORE", 885, labelY, 11, muted);
    text(window_, bold_, "TIME", 998, labelY, 11, muted);
    divider(window_, Base + 19, top - 7, 802);
    for (int i = 0; i < count && start + i < results.rows.size(); ++i) {
        const Match& match = results.rows[start + i];
        const Item& item = *match.item;
        const auto box = itemBox(i, top);
        const bool chosen = selected_ == &item;
        if (chosen || hit(box, mouse))
            rounded(window_, box, chosen ? blueSoft : soft, 8, chosen ? sf::Color(145, 202, 179) : border);
        else divider(window_, Base + 21, box.top + box.height, 798);
        categoryIcon(window_, bold_, {box.left + 10, box.top + 8, 35, 35}, item);
        text(window_, bold_, item.title, box.left + 57, box.top + 6, 15, ink, 320);
        char line[32];
        std::snprintf(line, sizeof line, "TOPIC %03d", item.id);
        text(window_, regular_, line, box.left + 57, box.top + 29, 11, muted);
        text(window_, regular_, item.category, 652, box.top + 15, 13, ink, 132);
        if (ranked) {
            std::snprintf(line, sizeof line, "%.1f", match.score);
            pill(window_, bold_, {881, box.top + 13, 54, 25}, line, blueSoft, blue);
        }
        std::snprintf(line, sizeof line, "%d min", item.minutes);
        text(window_, bold_, line, 998, box.top + 15, 14, ink);
    }
}

void AppGUI::inspector(sf::Vector2f mouse, bool catalogScreen) {
    const float top = catalogScreen ? 344 : 422;
    panel(window_, {Right, top, RightWidth, 844 - top});
    text(window_, bold_, "Practice card", Right + 18, top + 18, 21, ink);
    divider(window_, Right + 18, top + 60, 254);
    if (!selected_) {
        text(window_, bold_, "Choose a topic", Right + 18, top + 90, 18, blue);
        cardText(window_, regular_, "Select a row to try a question. Check your answer, then explore a related concept.", top + 128);
        if (!catalogScreen) {
            viewCatalog.draw(window_, bold_, mouse);
            viewLab.draw(window_, bold_, mouse);
        }
        return;
    }
    text(window_, bold_, selected_->title, Right + 18, top + 78, 18, ink, 254);
    if (catalogScreen) tags(window_, regular_, *selected_, Right + 18, top + 114, 254, 2);
    text(window_, bold_, revealed_ ? "ANSWER" : "QUESTION", Right + 18, 546, 12, blue);
    cardText(window_, regular_, revealed_ ? selected_->answer : selected_->question, 572);
    Button toggle = reveal;
    if (revealed_) toggle.label = "Show question";
    toggle.draw(window_, bold_, mouse, Tone::Primary);
    viewRelated.draw(window_, bold_, mouse);
}

void AppGUI::discover(sf::Vector2f mouse, bool cursor) {
    rounded(window_, hero, sf::Color(27, 65, 74), 20);
    text(window_, bold_, "OFFLINE STUDY BROWSER", 280, 138, 12, lime);
    text(window_, bold_, "What will you revise?", 277, 158, 49, darkInk);
    text(window_, regular_, "Search a concept, solve a question and follow the connections.", 280, 230, 17, darkMuted);
    searchPath(window_, bold_);
    query_.draw(window_, regular_, queryBox, "Try a topic or keyword", focus_ == SearchField, cursor, true);
    searchButton.draw(window_, bold_, mouse, Tone::Bright, true, 15);
    text(window_, bold_, "Try:", 280, 347, 13, darkMuted);
    for (const auto& example : demoQueries) example.draw(window_, regular_, mouse, Tone::Dark, true, 12);

    panel(window_, {Base, 422, TableWidth, 422});
    text(window_, bold_, searched_ ? "Search results" : "Start exploring", Base + 19, 436, 24, ink);
    char summary[64];
    const Results& shown = searched_ ? searchResults_ : preview_;
    std::snprintf(summary, sizeof summary, "%d %s", shown.total, searched_ ? "matches" : "study cards");
    pill(window_, bold_, {Base + 674, 439, 146, 25}, summary, blueSoft, blue);
    if (searchResults_.suggestion.text[0]) {
        const auto box = suggestionButton.box;
        rounded(window_, box, hit(box, mouse) ? lime : amber, 7);
        char correction[QueryCapacity + 24];
        std::snprintf(correction, sizeof correction, "Did you mean  %s?", searchResults_.suggestion.text);
        text(window_, bold_, correction, box.left + 12, box.top + 5, 13, amberInk, box.width - 24);
    } else if (searched_) {
        text(window_, regular_, applied_.text[0] ? applied_.text : "Enter a topic or keyword.",
             Base + 23, 474, 15, muted, 770);
    } else {
        text(window_, regular_, "Pick a topic to open its practice card.", Base + 23, 474, 15, muted);
    }
    if (shown.total > SearchRows) {
        older.draw(window_, bold_, mouse, Tone::Quiet, searchStart_ > 0, 13);
        newer.draw(window_, bold_, mouse, Tone::Quiet, searchStart_ + SearchRows < shown.total, 13);
        std::snprintf(summary, sizeof summary, "%d / %d", searchStart_ / SearchRows + 1, (shown.total + SearchRows - 1) / SearchRows);
        centerText(window_, bold_, summary, {720,436,81,32}, 14, blue);
    }
    items(shown, searchStart_, SearchRows, SearchTop, searched_, mouse);
    if (shown.rows.empty())
        text(window_, bold_, "No matching topics", Base + 26, SearchTop + 33, 22, ink);
    inspector(mouse, false);
}

void AppGUI::catalog(sf::Vector2f mouse, bool cursor) {
    text(window_, regular_, "Find a practice card by title or by the time you have available.", Base, 109, 17, muted);
    panel(window_, {Base, 172, 1152, 160});
    text(window_, bold_, "BROWSE MODE", 274, 180, 11, muted);
    for (int i = 0; i < 3; ++i)
        catalogModes[i].draw(window_, bold_, mouse, static_cast<int>(mode_) == i ? Tone::Selected : Tone::Quiet);
    if (mode_ == Alphabetical) {
        prefix_.draw(window_, regular_, prefixBox, "Filter by title prefix", focus_ == PrefixField, cursor);
        filterButton.draw(window_, bold_, mouse, Tone::Primary);
    } else if (mode_ == Range) {
        minimum_.draw(window_, regular_, minBox, "Minimum minutes", focus_ == Minimum, cursor);
        maximum_.draw(window_, regular_, maxBox, "Maximum minutes", focus_ == Maximum, cursor);
        rangeButton.draw(window_, bold_, mouse, Tone::Primary);
        if (invalidRange_)
            text(window_, bold_, "Use whole minutes with minimum <= maximum.", 928, 280, 13, amberInk, 440);
        else
            text(window_, regular_, "Leave a bound blank for an open end.", 928, 280, 13, muted);
    } else {
        pill(window_, bold_, {274, 277, 158, 26}, "Ascending time", blueSoft, blue);
        text(window_, regular_, "Practice cards are ordered by estimated study time.", 448, 278, 14, muted);
    }

    panel(window_, {Base, 344, TableWidth, 500});
    items(catalogResults_, catalogPage_ * CatalogRows, CatalogRows, CatalogTop, false, mouse);
    char page[96];
    if (catalogResults_.rows.empty()) {
        text(window_, bold_, invalidRange_ ? "Check the time bounds" : "No topics match this filter",
             Base + 24, CatalogTop + 37, 21, ink);
        std::snprintf(page, sizeof page, "0 results");
    } else {
        const int first = catalogPage_ * CatalogRows + 1;
        const int last = first + CatalogRows - 1 < catalogResults_.total
            ? first + CatalogRows - 1 : catalogResults_.total;
        std::snprintf(page, sizeof page, "%d-%d of %d topics  /  Page %d of %d", first, last,
                      catalogResults_.total, catalogPage_ + 1, catalogPages());
    }
    text(window_, regular_, page, Base + 21, 808, 13, muted);
    previous.draw(window_, bold_, mouse, Tone::Quiet, catalogPage_ > 0);
    next.draw(window_, bold_, mouse, Tone::Quiet, catalogPage_ + 1 < catalogPages());
    inspector(mouse, true);
}

void AppGUI::related(sf::Vector2f mouse) {
    text(window_, regular_, "Follow shared tags to your next practice card.", Base, 109, 17, muted);
    chooseAnother.draw(window_, bold_, mouse);
    if (!selected_) {
        panel(window_, {Base, 175, 1152, 664});
        rounded(window_, {Base + 45, 226, 60, 60}, blueSoft, 15);
        centerText(window_, bold_, "+", {Base + 45, 226, 60, 60}, 34, blue);
        text(window_, bold_, "Choose a starting topic", Base + 45, 303, 30, ink);
        relatedBrowse.draw(window_, bold_, mouse, Tone::Primary);
        return;
    }
    rounded(window_, {Base, 176, 755, 665}, navy, 18);
    text(window_, bold_, "Similarity map", Base + 24, 191, 26, darkInk);
    text(window_, regular_, "Select a neighbor to recenter the map.", Base + 25, 232, 14, darkMuted);
    for (int x = 0; x < 28; ++x)
        for (int y = 0; y < 15; ++y)
            circle(window_, {271.0f + x * 25, 276.0f + y * 24}, 1, railHover);
    const float radii[] = {70.0f, 120.0f, 168.0f};
    for (float radius : radii)
        circle(window_, graphCenter, radius, sf::Color::Transparent, railHover);
    for (int i = 0; i < recommendations_.rows.size(); ++i) {
        const Match& match = recommendations_.rows[i];
        segment(window_, graphCenter, graphNodes[i], graphLine, 1 + static_cast<float>(match.score) * 3);
        circle(window_, graphNodes[i], 38, sf::Color::Transparent, mutedGraphLine);
    }
    circle(window_, graphCenter, 40, lime);
    char id[24];
    std::snprintf(id, sizeof id, "#%d", selected_->id);
    centerText(window_, bold_, id, {graphCenter.x - 40, graphCenter.y - 40, 80, 80}, 20, navy);
    for (int i = 0; i < recommendations_.rows.size(); ++i) {
        const Match& match = recommendations_.rows[i];
        const auto box = graphBox(i);
        char percent[20];
        std::snprintf(percent, sizeof percent, "%.0f%%", match.score * 100);
        rounded(window_, box, hit(box, mouse) || hit(recBox(i), mouse)
                              ? sf::Color(53, 100, 106) : sf::Color(36, 74, 78), 10, graphLine);
        centerText(window_, bold_, percent, {box.left, box.top, box.width, 29}, 17, darkInk);
        const char* title = match.item->title;
        const float w = std::fmin(188.f, width(regular_, title, 13));
        text(window_, regular_, title, box.left + (box.width - w) / 2, box.top + 26, 13, darkInk, 188);
    }
    rect(window_, {Base + 24, 682, 707, 1}, railHover);
    text(window_, bold_, selected_->title, Base + 25, 708, 23, darkInk, 488);
    openCard.draw(window_, bold_, mouse, Tone::Bright);
    tags(window_, bold_, *selected_, Base + 26, 757, 690, 2);

    text(window_, bold_, "Study next", 1031, 184, 25, ink);
    text(window_, regular_, "Ranked by Jaccard similarity", 1031, 225, 14, muted);
    if (recommendations_.rows.empty())
        text(window_, bold_, "No topics share these tags.", 1031, 279, 16, muted);
    for (int i = 0; i < recommendations_.rows.size(); ++i) {
        const Match& match = recommendations_.rows[i];
        const Item& item = *match.item;
        const auto box = recBox(i);
        panel(window_, box);
        if (hit(box, mouse) || hit(graphBox(i), mouse))
            rounded(window_, box, blueSoft, 16, sf::Color(186, 194, 255));
        categoryIcon(window_, bold_, {box.left + 13, box.top + 16, 38, 38}, item);
        text(window_, bold_, item.title, box.left + 60, box.top + 12, 15, ink, 285);
        char shared[320] = "Shared";
        for (int t = 0; t < item.tagCount; ++t) {
            if (!hasTag(*selected_, item.tags[t].text)) continue;
            const auto used = std::strlen(shared);
            std::snprintf(shared + used, sizeof shared - used, "  %s", item.tags[t].text);
        }
        text(window_, regular_, shared, box.left + 60, box.top + 38, 13, muted, 285);
        char percent[24];
        std::snprintf(percent, sizeof percent, "%.0f%% match", match.score * 100);
        text(window_, bold_, percent, box.left + 16, box.top + 69, 13, blue);
        rounded(window_, {box.left + 117, box.top + 79, 233, 6}, blueSoft, 3);
        rounded(window_, {box.left + 117, box.top + 79, 233 * static_cast<float>(match.score), 6}, blue, 3);
    }
}

void AppGUI::lab(sf::Vector2f mouse) {
    text(window_, regular_, "Inspect the last operation and revisit queries from this session.", Base, 109, 17, muted);
    rounded(window_, {Base, 168, 1152, 274}, sf::Color(27, 65, 74), 17);
    text(window_, bold_, "LATEST OPERATION", Base + 24, 190, 12, lime);
    text(window_, bold_, operation_.name, Base + 23, 209, 35, darkInk, 749);
    text(window_, regular_, operation_.subject, Base + 25, 266, 16, darkMuted, 720);
    char metric[40];
    std::snprintf(metric, sizeof metric, "%d", operation_.count);
    text(window_, bold_, metric, 1110 - width(bold_, metric, 38), 203, 38, darkInk);
    text(window_, regular_, operation_.microseconds < 0 ? "Study cards" : "Matches",
         1110 - width(regular_, operation_.microseconds < 0 ? "Study cards" : "Matches", 13), 260, 13, darkMuted);
    if (operation_.microseconds >= 0)
        std::snprintf(metric, sizeof metric, "%.2f ms", operation_.microseconds / 1000.0);
    else
        std::snprintf(metric, sizeof metric, "--");
    text(window_, bold_, metric, 1367 - width(bold_, metric, 38), 203, 38, darkInk);
    text(window_, regular_, "Engine time", 1367 - width(regular_, "Engine time", 13), 260, 13, darkMuted);
    text(window_, bold_, "DATA STRUCTURES    /    CLICK TO INSPECT", Base + 25, 318, 11, darkMuted);
    for (int i = 0; i < 6; ++i) {
        const bool active = (operation_.structures & structures[i].bit) != 0;
        const sf::FloatRect box(Base + 24 + 185.0f * i, 352, 171, 55);
        rounded(window_, box, active ? lime : hit(box, mouse) ? blue : railHover, 9,
                active ? lime : graphLine);
        centerText(window_, bold_, structures[i].title, box, 13, active ? navy : darkMuted);
    }

    panel(window_, {Base, 463, 576, 381});
    text(window_, bold_, "Search history", Base + 20, 480, 24, ink);
    auto* node = engine_.history().tail();
    const auto* current = engine_.history().current();
    if (!node)
        text(window_, regular_, "Searches you run will appear here.", Base + 20, 540, 15, muted);
    for (int i = 0; node && i < 5; ++i, node = node->prev) {
        const auto box = historyBox(i);
        rounded(window_, box, node == current ? blueSoft : hit(box, mouse) ? soft : paper,
                7, node == current ? sf::Color(186, 194, 255) : border);
        circle(window_, {box.left + 14, box.top + 21}, 3, node == current ? blue : muted);
        text(window_, bold_, node->value.text, box.left + 27, box.top + 9, 14, ink, 425);
        text(window_, regular_, "Rerun >", box.left + 465, box.top + 12, 12, blue);
    }
    back.draw(window_, bold_, mouse, Tone::Quiet, current && current->prev);
    forward.draw(window_, bold_, mouse, Tone::Quiet, current && current->next);
    clear.draw(window_, bold_, mouse, Tone::Quiet, current != nullptr);

    panel(window_, {844, 463, 556, 381});
    text(window_, bold_, "Structure reference", 863, 480, 24, ink);
    for (int i = 0; i < 6; ++i) {
        const auto& structure = structures[i];
        const float y = 531.0f + 48 * i;
        text(window_, bold_, structure.title, 863, y, 14, ink, 324);
        text(window_, regular_, structure.detail, 863, y + 21, 12, muted, 305);
        const float w = width(regular_, structure.cost, 12);
        text(window_, regular_, structure.cost, 1377 - w, y + 8, 12, blue);
        if (i < 5) divider(window_, 863, y + 44, 514);
    }
}

void AppGUI::render() {
    window_.clear(navy);
    rect(window_, {0, 0, Width, Height}, canvas);
    const auto mouse = window_.mapPixelToCoords(sf::Mouse::getPosition(window_));
    const bool cursor = window_.hasFocus() && clock_.getElapsedTime().asMilliseconds() % 1000 < 590;
    shell(mouse);
    switch (screen_) {
    case Discover: discover(mouse, cursor); break;
    case Catalog: catalog(mouse, cursor); break;
    case Related: related(mouse); break;
    case Lab: lab(mouse); break;
    case Maps: maps(mouse, cursor); break;
    }
    window_.display();
}

void AppGUI::resize(unsigned width, unsigned height) {
    if (!width || !height) return;
    const float ratio = static_cast<float>(width) / height;
    const float designRatio = static_cast<float>(Width) / Height;
    sf::View view({0, 0, Width, Height});
    if (ratio > designRatio) {
        const float visible = designRatio / ratio;
        view.setViewport({(1 - visible) / 2, 0, visible, 1});
    } else {
        const float visible = ratio / designRatio;
        view.setViewport({0, (1 - visible) / 2, 1, visible});
    }
    window_.setView(view);
}

int AppGUI::run(const char* regularFont, const char* boldFont) {
    if (!regular_.loadFromFile(regularFont) || !bold_.loadFromFile(boldFont)) {
        std::fprintf(stderr, "Cannot load the UI fonts. See the README for asset paths.\n");
        return 1;
    }
    browse(false);
    engine_.browse("", preview_);
    publish("Index library", "Ready for a search", Hash | Tree | Avl, engine_.size(), -1);
    const auto desktop = sf::VideoMode::getDesktopMode();
    const float scale = std::fmin(1.0f, std::fmin(desktop.width * .94f / Width,
                                                 desktop.height * .88f / Height));
    const unsigned w = static_cast<unsigned>(Width * scale);
    const unsigned h = static_cast<unsigned>(Height * scale);
    window_.create(sf::VideoMode(w, h), "Grove | Live maps + study browser", sf::Style::Default);
    resize(w, h);
    window_.setFramerateLimit(60);
    while (window_.isOpen()) {
        sf::Event event{};
        while (window_.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window_.close();
            else if (event.type == sf::Event::Resized) resize(event.size.width, event.size.height);
            else if (event.type == sf::Event::KeyPressed) key(event.key);
            else if (event.type == sf::Event::TextEntered) input(event.text.unicode);
            else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
                click(window_.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y}));
            if (!window_.isOpen()) break;
        }
        if (window_.isOpen()) render();
    }
    return 0;
}

namespace {
const char* mapNames[] = {"Hash table", "Max-heap", "Min-heap", "Title BST", "AVL tree", "Linked list", "Array"};
const char* hints[] = {"Search words, e.g. graph", "Rank a query, e.g. tree", "Misspell a word, e.g. serch",
                       "Title prefix, e.g. AVL", "Whole minutes, e.g. 4", "Add a search, e.g. stack", "Jump to a card ID"};
const Button runButton{{748,193,128,46},"Run"};
const Button sampleButton{{890,193,170,46},"Try example"};
const Button mapBack{{1100,277,126,37},"Parent"};
const Button mapNext{{1236,277,140,37},"Root"};
const sf::FloatRect commandBox(248,193,486,46);
sf::FloatRect tabBox(int i) { return {248.f + i*166, 117, 156, 47}; }
bool isTree(MapKind k) {
    return k == MapKind::Max || k == MapKind::Min || k == MapKind::Titles || k == MapKind::Times;
}
bool isHeap(MapKind k) { return k == MapKind::Max || k == MapKind::Min; }
sf::FloatRect nodeBox(bool tree, int slot) {
    if (!tree) return {279.f + (slot%3)*374, 360.f + (slot/3)*98, 341, 74};
    const int level = slot == 0 ? 0 : slot < 3 ? 1 : 2;
    const int columns = 1 << level;
    const float x = 264 + (slot - columns + 1.5f) * 1120 / columns;
    return {x-123, 356.f + 155*level, 246, 76};
}
int parentOf(MapKind kind, const StructureMap& map, int index) {
    if (!index) return -1;
    return isHeap(kind) ? (index-1)/2 : map.nodes[index].parent;
}
}

void AppGUI::refreshMap() {
    map_ = &engine_.inspect(mapKind_, scratch_);
    anchor_ = isTree(mapKind_) ? map_->focus : map_->focus / 12 * 12;
    focus_ = MapField;
    mapInput_.selectAll = true;
    for (int& v : visible_) v = -1;
}

void AppGUI::runMap() {
    const char* value = mapInput_.value;
    if (mapKind_ == MapKind::Array || mapKind_ == MapKind::Times) {
        int number = 0;
        if (!parseMinutes(value, number) || number < 1) {
            publish("Use a positive integer", value, 0, 0, -1);
            return;
        }
        if (mapKind_ == MapKind::Array) {
            for (int i = 0; i < engine_.size(); ++i) {
                if (engine_.card(i).id != number) continue;
                refreshMap();
                anchor_ = i / 12 * 12;
                scratch_.nodes[i].highlighted = true;
                publish("Locate card", engine_.card(i).title, 0, 1, -1);
                return;
            }
            publish("Unknown card ID", value, 0, 0, -1);
            return;
        }
        mode_ = Range;
        std::snprintf(minimum_.value, sizeof minimum_.value, "%d", number);
        std::strcpy(maximum_.value, minimum_.value);
        browse();
    } else if (mapKind_ == MapKind::Titles) {
        mode_ = Alphabetical;
        std::strcpy(prefix_.value, value);
        browse();
    } else if (mapKind_ == MapKind::Min && !*value) {
        mode_ = Shortest;
        browse();
    } else {
        std::strcpy(query_.value, value);
        search();
        if (mapKind_ == MapKind::Min && !(operation_.structures & Min))
            publish("No spelling suggestion", "Use a typo like serch or choose Shortest first.", 0, 0, -1);
    }
    refreshMap();
}

void AppGUI::mapClick(sf::Vector2f mouse) {
    const bool tree = isTree(mapKind_);
    for (int i = 0; i < 7; ++i) {
        if (!hit(tabBox(i), mouse)) continue;
        mapKind_ = static_cast<MapKind>(i);
        mapInput_.value[0] = 0;
        refreshMap();
        return;
    }
    if (hit(commandBox, mouse)) { focus_ = MapField; mapInput_.selectAll = true; return; }
    if (hit(runButton.box, mouse)) { runMap(); return; }
    if (hit(sampleButton.box, mouse)) {
        const char* examples[] = {"graph", "binary search", "", "AVL", "4", "stack", "50"};
        std::strcpy(mapInput_.value, examples[static_cast<int>(mapKind_)]);
        runMap();
        return;
    }
    if (hit(mapBack.box, mouse) && anchor_ > 0) {
        anchor_ = tree ? parentOf(mapKind_, *map_, anchor_) : anchor_-12;
    } else if (hit(mapNext.box, mouse)) {
        if (tree) anchor_ = 0;
        else if (anchor_+12 < map_->nodes.size()) anchor_ += 12;
    } else if (tree) {
        for (int i = 1; i < 7; ++i)
            if (visible_[i] >= 0 && hit(nodeBox(true,i),mouse)) { anchor_ = visible_[i]; break; }
    }
}

void AppGUI::maps(sf::Vector2f mouse, bool cursor) {
    const int kind = static_cast<int>(mapKind_);
    const bool tree = isTree(mapKind_);
    for (int i = 0; i < 7; ++i)
        Button{tabBox(i), mapNames[i]}.draw(window_, bold_, mouse, i == kind ? Tone::Selected : Tone::Quiet, true, 15);
    mapInput_.draw(window_, regular_, commandBox, hints[kind], focus_ == MapField, cursor);
    runButton.draw(window_, bold_, mouse, Tone::Primary);
    Button sample = sampleButton;
    if (mapKind_ == MapKind::Min) sample.label = "Shortest first";
    sample.draw(window_, bold_, mouse);
    const auto& nodes = map_->nodes;
    const int count = nodes.size();
    char label[128];
    std::snprintf(label, sizeof label, "%d nodes", count);
    text(window_, bold_, label, 1388-width(bold_,label,20), 202, 20, blue);
    rounded(window_, {Base,258,1152,586}, navy, 18);
    text(window_, bold_, count ? map_->caption : "Run an example to populate this map.", 275,282,17,darkInk,800);
    Button prev = mapBack, nextPage = mapNext;
    if (!tree) { prev.label = "Previous"; nextPage.label = "Next"; }
    prev.draw(window_,bold_,mouse,Tone::Dark,anchor_>0);
    nextPage.draw(window_,bold_,mouse,Tone::Dark,tree ? anchor_>0 : anchor_+12<count);
    if (!count) {
        centerText(window_, bold_, "No nodes to display", {Base,464,1152,61},29,darkInk);
        centerText(window_, regular_, hints[kind], {Base,536,1152,36},18,darkMuted);
        return;
    }
    const int slots = tree ? 7 : 12;
    const MapNode* hover = nullptr;
    for (int i = 0; i < slots; ++i) {
        int index = tree ? anchor_ : anchor_ + i;
        if (tree && i) {
            const int parent = visible_[(i-1)/2];
            if (parent < 0) index = -1;
            else if (isHeap(mapKind_)) index = parent*2 + (i%2 ? 1 : 2);
            else index = i%2 ? nodes[parent].left : nodes[parent].right;
        }
        visible_[i] = index < count ? index : -1;
        if (visible_[i] < 0) continue;
        const auto& n = nodes[index];
        auto box = nodeBox(tree,i);
        if (tree && i) {
            auto up = nodeBox(true,(i-1)/2);
            segment(window_, {up.left+123,up.top+76}, {box.left+123,box.top}, n.highlighted ? lime : graphLine, 2);
        }
        if (!tree && i%3 == 0 && index > 0 && (mapKind_ == MapKind::History ||
            (mapKind_ == MapKind::Hash && n.bucket == nodes[index-1].bucket)))
            centerText(window_,bold_,">",{box.left-25,box.top,24,74},17,lime);
        if (!tree && i%3 && (mapKind_ == MapKind::History ||
            (mapKind_ == MapKind::Hash && n.bucket == nodes[index-1].bucket)))
            centerText(window_,bold_,mapKind_ == MapKind::History ? "<->" : "->",{box.left-33,box.top,33,74},16,lime);
        const bool over = hit(box,mouse);
        if (over) hover = &n;
        const bool bright = n.highlighted || (tree && !i && isHeap(mapKind_));
        rounded(window_,box,bright ? lime : over ? blue : railHover,12,over ? paper : bright ? lime : graphLine);
        text(window_,bold_,n.label.text,box.left+16,box.top+10,17,bright ? navy : darkInk,box.width-32);
        text(window_,regular_,n.detail,box.left+16,box.top+40,14,bright ? navy : darkMuted,box.width-32);
    }
    if (tree) std::snprintf(label,sizeof label,"Click a child to explore its branch.   /   %s", anchor_ ? "Viewing subtree" : "Viewing root");
    else std::snprintf(label,sizeof label,"Page %d of %d   /   Hover over a node to inspect it.",anchor_/12+1,(count+11)/12);
    text(window_,regular_,hover ? hover->label.text : label,277,784,17,darkMuted,1093);
}
