// ARGB color classes.
#ifndef COLOR_H
#define COLOR_H

// An ARGB color. The empty destructor must stay for the match.
class Color {
public:
    Color() {}
    Color(unsigned long argb) { value = argb; }
    ~Color() {}
    // Must stay inline for the match (Game::ConfirmExit).
    Color& operator=(unsigned long argb) { value = argb; return *this; }
    // The user-written copy assignment must stay for the match (RaceSession::RaceLoop).
    Color& operator=(const Color& other) { value = other.value; return *this; }
    // The quads of the font read the color through this; it must stay for the match (PrintWide 0x4a97f0).
    operator unsigned() const { return value; }
    union {
        unsigned long value;
        struct {
            unsigned char b, g, r, a;
        };
    };
};

// An ARGB color passed by value without a destructor, unlike Color.
class ColorArg {
public:
    ColorArg(unsigned long argb) { value = argb; }
    ColorArg(const ColorArg& o) { value = o.value; }
    ~ColorArg() {}
    unsigned long value;
};

#endif
