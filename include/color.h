// ARGB colour classes.
#ifndef COLOR_H
#define COLOR_H

// An ARGB colour with an (empty) destructor; its unwind entry calls the
// folded empty function at 0x402c90.
class Color {
public:
    Color() {}
    Color(DWORD argb) { value = argb; }
    ~Color() {}
    // Inline: Game::ConfirmExit needs these call sites (its string calls follow from them).
    Color& operator=(DWORD argb) { value = argb; return *this; }
    // User-written copy assignment: RaceSession::RaceLoop copies the fog colour through a reference (schedule).
    Color& operator=(const Color& other) { value = other.value; return *this; }
    // The font's own quads read the colour through it (`color.value` in PrintWide 0x4a97f0 gives other bytes).
    operator unsigned() const { return value; }
    union {
        DWORD value;
        struct {
            BYTE b, g, r, a;
        };
    };
};

// An ARGB colour passed by value without a destructor (no EH state at the
// call, unlike Color).
class ColorArg {
public:
    ColorArg(DWORD argb) { value = argb; }
    ColorArg(const ColorArg& o) { value = o.value; }
    ~ColorArg() {}
    DWORD value;
};

#endif
