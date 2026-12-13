#pragma once
#include "UIWidgets.h"
#include "../engine/SearchEngine.h"

class AppGUI {
    enum Screen { Discover, Catalog, Related, Lab, Maps };
    enum Mode { Alphabetical, Shortest, Range };
    enum Focus { NoField, SearchField, PrefixField, Minimum, Maximum, MapField };

    struct Operation {
        const char* name = "Index catalog";
        char subject[QueryCapacity]{};
        unsigned structures = 0;
        int count = 0;
        sf::Int64 microseconds = -1;
    };

    SearchEngine& engine_;
    sf::Font regular_;
    sf::Font bold_;
    sf::RenderWindow window_;
    sf::Clock clock_;
    Screen screen_ = Discover;
    Mode mode_ = Alphabetical;
    Focus focus_ = SearchField;
    ui::TextBox<QueryCapacity> query_;
    ui::TextBox<QueryCapacity> prefix_;
    ui::TextBox<16> minimum_;
    ui::TextBox<16> maximum_;
    Results searchResults_;
    Results preview_;
    Results catalogResults_;
    Results recommendations_;
    const Item* selected_ = nullptr;
    int searchStart_ = 0;
    MapKind mapKind_ = MapKind::Hash;
    StructureMap scratch_;
    const StructureMap* map_ = nullptr;
    int anchor_ = 0;
    int visible_[12]{};
    ui::TextBox<QueryCapacity> mapInput_;
    void refreshMap();
    void runMap();
    void mapClick(sf::Vector2f mouse);
    void maps(sf::Vector2f mouse, bool cursor);
    int catalogPage_ = 0;
    bool revealed_ = false;
    bool searched_ = false;
    bool invalidRange_ = false;
    Query applied_;
    Operation operation_;

    int catalogPages() const;
    void publish(const char* name, const char* subject, unsigned mask, int count, sf::Int64 elapsed);
    void navigate(Screen screen);
    void search(bool record = true, bool history = false);
    void browse(bool record = true);
    void rerun(const Query& query, bool record);
    void select(const Item& item);
    void click(sf::Vector2f mouse);
    void key(const sf::Event::KeyEvent& event);
    void input(sf::Uint32 code);
    void resize(unsigned width, unsigned height);

    void shell(sf::Vector2f mouse);
    void discover(sf::Vector2f mouse, bool cursor);
    void catalog(sf::Vector2f mouse, bool cursor);
    void related(sf::Vector2f mouse);
    void lab(sf::Vector2f mouse);
    void inspector(sf::Vector2f mouse, bool catalogScreen);
    void items(const Results& results, int start, int count, float top, bool ranked,
               sf::Vector2f mouse);
    void render();

public:
    explicit AppGUI(SearchEngine& engine) : engine_(engine) {}
    int run(const char* regularFont, const char* boldFont);
};
