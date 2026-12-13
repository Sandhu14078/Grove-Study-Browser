#include "../modules/ui/AppGUI.h"
#include <cstdio>

// Use installed Windows fonts without redistributing system files.
const char* defaultFont(const char* systemPath, const char* fallback) {
    if (auto* file = std::fopen(systemPath, "rb")) {
        std::fclose(file);
        return systemPath;
    }
    return fallback;
}

int main(int argc, char** argv) {
    if (argc > 4) {
        std::fprintf(stderr, "Usage: %s [catalog.csv [regular-font.ttf [bold-font.ttf]]]\n", argv[0]);
        return 1;
    }
    const char* catalog = argc > 1 ? argv[1] : "data/catalog.csv";
    const char* regular = argc > 2 ? argv[2] : defaultFont("C:/Windows/Fonts/segoeui.ttf", "data/assets/DejaVuSans.ttf");
    const char* bold = argc > 3 ? argv[3] : defaultFont("C:/Windows/Fonts/seguisb.ttf", "data/assets/DejaVuSans-Bold.ttf");
    SearchEngine engine;
    char error[256];
    if (!engine.load(catalog, error)) {
        std::fprintf(stderr, "%s\n", error);
        return 1;
    }
    AppGUI app(engine);
    return app.run(regular, bold);
}
