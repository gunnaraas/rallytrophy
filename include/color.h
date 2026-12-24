// ARGB colour classes (moved from include/unk_481390.h, 2026-12-15, iteration 238; unk_481390.h includes this file where
// they were, so the declarations of its translation units are unchanged).
#ifndef COLOR_H
#define COLOR_H

// An ARGB colour with an (empty) destructor; its unwind entry calls the
// folded empty function at 0x402c90.
class Color {
public:
    Color() {}
    Color(DWORD argb) { value = argb; }
    ~Color() {}
    // 2026-12-24 (iteration 340): Game::ConfirmExit needs these inline sites (its string calls follow from them).
    Color& operator=(DWORD argb) { value = argb; return *this; }
    // 2026-12-24 (iteration 341): user-written copy assignment: RaceSession::RaceLoop copies the fog colour through a reference (schedule).
    Color& operator=(const Color& other) { value = other.value; return *this; }
    // 2026-12-15 (iteration 238): from GlyphColor (the font's colour, include/glyph_font.h): the font's own quads read the colour
    // through it (PrintWide 0x4a97f0 keeps 9 differing bytes with it, 35 with `color.value`).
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
