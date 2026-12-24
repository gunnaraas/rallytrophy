#ifndef FONT_PEN_H
#define FONT_PEN_H
// Where the last printed line of a WrappedGlyphFont ended (unscaled x, base y). Defined in src/unk_4aa430.cpp, read by
// GetDefaultPoint (0x439080). A header of its own: a static member renumbers the _$E symbols of every includer.
// Vec2 must be complete where this is included (unk_481390.h or vec2.h). The class name is ours.
struct FontPen {
    static Vec2 end; // 0x579bd0
};
#endif
