/* The hit rectangles of a menu screen, read from its layout file (data/menu/<name>.ini: <name>_UpperLeft / <name>_LowerRight).
 * Include after rallytrophy.h (Config) and menu_screen.h (UIRect). */
#ifndef HIT_RECTS_H
#define HIT_RECTS_H

// Two statements without braces: the nine functions that use it are exact only without a block around them (its nodes count in the inline budget).
#define ADD_HIT_RECT(rect, list, name) \
    rect = new UIRect(config.GetVector2(name "_UpperLeft"), config.GetVector2(name "_LowerRight")); \
    list.push_back(rect)

#endif
