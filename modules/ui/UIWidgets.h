#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstring>

namespace ui {
inline const sf::Color canvas(244, 246, 242);
inline const sf::Color paper(255, 255, 255);
inline const sf::Color soft(243, 248, 245);
inline const sf::Color border(215, 226, 221);
inline const sf::Color ink(25, 44, 48);
inline const sf::Color muted(80, 101, 104);
inline const sf::Color blue(23, 105, 94);
inline const sf::Color blueSoft(222, 242, 233);
inline const sf::Color navy(19, 40, 49);
inline const sf::Color railHover(39, 66, 76);
inline const sf::Color darkInk(250, 251, 255);
inline const sf::Color darkMuted(190, 215, 216);
inline const sf::Color lime(199, 239, 165);
inline const sf::Color green(36, 105, 73);
inline const sf::Color mint(227, 247, 238);
inline const sf::Color amberInk(137, 70, 18);
inline const sf::Color amber(255, 240, 220);

inline bool hit(sf::FloatRect box, sf::Vector2f point) { return box.contains(point.x, point.y); }

inline void rect(sf::RenderTarget& target, sf::FloatRect box, sf::Color fill) {
    sf::RectangleShape shape({box.width, box.height});
    shape.setPosition(box.left, box.top);
    shape.setFillColor(fill);
    target.draw(shape);
}

inline void rounded(sf::RenderTarget& target, sf::FloatRect box, sf::Color fill,
                    float r = 12, sf::Color stroke = sf::Color::Transparent) {
    constexpr int segments = 5;
    constexpr float quarter = 1.570796327f;
    r = std::fmin(r, std::fmin(box.width, box.height) / 2);
    const sf::Vector2f centers[] = {{box.width - r, r}, {box.width - r, box.height - r},
                                   {r, box.height - r}, {r, r}};
    sf::ConvexShape shape(4 * (segments + 1));
    unsigned point = 0;
    for (int corner = 0; corner < 4; ++corner)
        for (int step = 0; step <= segments; ++step) {
            const float a = quarter * (corner - 1 + static_cast<float>(step) / segments);
            shape.setPoint(point++, {centers[corner].x + r * std::cos(a),
                                     centers[corner].y + r * std::sin(a)});
        }
    shape.setPosition(box.left, box.top);
    shape.setFillColor(fill);
    if (stroke.a) {
        shape.setOutlineColor(stroke);
        shape.setOutlineThickness(-1);
    }
    target.draw(shape);
}

inline void circle(sf::RenderTarget& target, sf::Vector2f center, float radius,
                   sf::Color fill, sf::Color stroke = sf::Color::Transparent, float outline = 1) {
    sf::CircleShape shape(radius, 60);
    shape.setOrigin(radius, radius);
    shape.setPosition(center);
    shape.setFillColor(fill);
    if (stroke.a) { shape.setOutlineColor(stroke); shape.setOutlineThickness(-outline); }
    target.draw(shape);
}

inline void segment(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to,
                    sf::Color fill, float width = 1) {
    const float x = to.x - from.x;
    const float y = to.y - from.y;
    sf::RectangleShape shape({std::sqrt(x * x + y * y), width});
    shape.setOrigin(0, width / 2);
    shape.setPosition(from);
    shape.setRotation(std::atan2(y, x) * 57.29577951f);
    shape.setFillColor(fill);
    target.draw(shape);
}

inline void gradient(sf::RenderTarget& target, sf::FloatRect box, sf::Color left, sf::Color right) {
    sf::Vertex quad[] = {
        {{box.left, box.top}, left}, {{box.left + box.width, box.top}, right},
        {{box.left, box.top + box.height}, left}, {{box.left + box.width, box.top + box.height}, right}
    };
    target.draw(quad, 4, sf::TriangleStrip);
}

inline void text(sf::RenderTarget& target, const sf::Font& font, const char* content,
                 float x, float y, unsigned size, sf::Color color, float available = 0) {
    sf::Text label(content, font, size);
    char clipped[320];
    if (available > 0 && label.getLocalBounds().width > available) {
        auto length = std::strlen(content);
        if (length > sizeof clipped - 4) length = sizeof clipped - 4;
        std::memcpy(clipped, content, length);
        for (;;) {
            std::memcpy(clipped + length, "...", 4);
            label.setString(clipped);
            if (label.getLocalBounds().width <= available) break;
            if (length == 0) return;
            --length;
        }
    }
    label.setFillColor(color);
    label.setPosition(x, y);
    target.draw(label);
}

inline float width(const sf::Font& font, const char* label, unsigned size) {
    return sf::Text(label, font, size).findCharacterPos(std::strlen(label)).x;
}

inline void centerText(sf::RenderTarget& target, const sf::Font& font, const char* label,
                       sf::FloatRect box, unsigned size, sf::Color color) {
    sf::Text content(label, font, size);
    const auto bounds = content.getLocalBounds();
    content.setPosition(box.left + (box.width - bounds.width) / 2 - bounds.left,
                        box.top + (box.height - bounds.height) / 2 - bounds.top);
    content.setFillColor(color);
    target.draw(content);
}

enum class Tone { Quiet, Primary, Bright, Dark, Selected };

struct Button {
    sf::FloatRect box;
    const char* label;
    void draw(sf::RenderTarget& target, const sf::Font& font, sf::Vector2f mouse,
              Tone tone = Tone::Quiet, bool enabled = true, unsigned size = 14) const {
        sf::Color fill = paper;
        sf::Color labelColor = ink;
        sf::Color stroke = border;
        if (tone == Tone::Primary) { fill = blue; labelColor = darkInk; stroke = blue; }
        if (tone == Tone::Bright) { fill = lime; labelColor = navy; stroke = lime; }
        if (tone == Tone::Dark) { fill = railHover; labelColor = darkInk; stroke = sf::Color(87, 130, 135); }
        if (tone == Tone::Selected) { fill = blueSoft; labelColor = blue; stroke = sf::Color(151, 203, 182); }
        if (enabled && hit(box, mouse)) {
            if (tone == Tone::Bright) fill = sf::Color(235, 255, 185);
            else if (tone == Tone::Primary) fill = sf::Color(17, 82, 77);
            else if (tone == Tone::Dark) fill = sf::Color(48, 90, 95);
            else { fill = blueSoft; stroke = blue; }
        }
        if (!enabled) { fill = soft; labelColor = muted; stroke = border; }
        rounded(target, box, fill, 9, stroke);
        centerText(target, font, label, box, size, labelColor);
    }
};

template<int Capacity>
struct TextBox {
    char value[Capacity]{};
    bool selectAll = false;

    void input(sf::Uint32 code) {
        if (code != 8 && (code < 32 || code > 126)) return;
        if (selectAll) {
            value[0] = '\0';
            selectAll = false;
            if (code == 8) return;
        }
        const auto length = std::strlen(value);
        if (code == 8 && length > 0) value[length - 1] = '\0';
        else if (code != 8 && length < Capacity - 1) {
            value[length] = static_cast<char>(code);
            value[length + 1] = '\0';
        }
    }

    void draw(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect box,
              const char* placeholder, bool focused, bool cursor, bool dark = false) const {
        rounded(target, box, dark ? sf::Color(20, 48, 56) : paper, 10,
                focused ? (dark ? lime : blue) : (dark ? sf::Color(95, 139, 144) : border));
        const char* shown = value;
        while (*shown && width(font, shown, 16) > box.width - 36) ++shown;
        const float fieldWidth = width(font, shown, 16);
        const float top = box.top + (box.height - 24) / 2;
        if (focused && selectAll && *shown)
            rounded(target, {box.left + 12, top, fieldWidth + 5, 24},
                    dark ? railHover : blueSoft, 4);
        text(target, font, *shown ? shown : placeholder, box.left + 15, top, 16,
             *shown ? (dark ? darkInk : ink) : (dark ? darkMuted : muted), box.width - 30);
        if (focused && cursor && !selectAll) {
            const float caret = *shown ? box.left + 16 + fieldWidth : box.left + 8;
            rect(target, {caret, top + 3, 1.5f, 19}, dark ? lime : blue);
        }
    }
};
}
