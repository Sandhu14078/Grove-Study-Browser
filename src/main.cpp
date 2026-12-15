#include <iostream>
#include <fstream>
#include "../modules/ui/AppGUI.h"
using namespace std;

// Use the local font when available, otherwise use the one in data/assets.
const char* chooseFont(const char path[], const char fallback[]) {
    ifstream font(path);
    if (font) return path;
    return fallback;
}

int main() {
    // Large fixed arrays are kept off the small Windows call stack.
    static SearchEngine engine;
    if (!engine.load("data/catalog.csv")) {
        cerr << "Check data/catalog.csv and the catalog limits." << endl;
        return 1;
    }
    static AppGUI app(engine);
    const char* regular = chooseFont("C:/Windows/Fonts/segoeui.ttf", "data/assets/DejaVuSans.ttf");
    const char* bold = chooseFont("C:/Windows/Fonts/seguisb.ttf", "data/assets/DejaVuSans-Bold.ttf");
    return app.run(regular, bold);
}
