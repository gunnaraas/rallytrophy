// The hit rectangles of a menu screen, read from its layout file (data/menu/<name>.ini: <name>_UpperLeft /
// <name>_LowerRight). Include after rallytrophy.h (Config) and menu_screen.h (UIRect).
#ifndef HIT_RECTS_H
#define HIT_RECTS_H

// The macro must stay two statements without a block around them, for the match.
#define ADD_HIT_RECT(rect, list, name) \
    rect = new UIRect(config.GetVector2(name "_UpperLeft"), config.GetVector2(name "_LowerRight")); \
    list.push_back(rect)

#endif
