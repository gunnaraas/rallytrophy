#ifndef FONT_PEN_H
#define FONT_PEN_H
// Where the last printed line of a WrappedGlyphFont ended (unscaled x, base y), defined in src/glyph_font.cpp. It must
// stay in a header of its own for the match. Include after race.h or vec2.h. The class name is ours.
struct FontPen {
    static Vec2 end; // 0x579bd0
};
#endif
