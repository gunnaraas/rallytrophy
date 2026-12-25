// The colours of the menu and standings texts (src/menu_screen.cpp). Static members of one class: their guard bits share
// two bytes (0x508be4), and every unit that includes this header counts ten more generated `_$E` / `_$S` names.
#ifndef TEXT_COLORS_H
#define TEXT_COLORS_H

#include "color.h"

class TextColors {
public:
    static Color selected;             // 0x508c0c: the selected menu entry
    static Color unavailable;          // 0x508c08: a menu entry that cannot be chosen
    static Color item;                 // 0x508c04: the other menu entries
    static Color unk508c00;            // 0x508c00: never read
    static Color title;                // 0x508bfc: menu titles
    static Color splitAhead;           // 0x508bf8: a negative split difference
    static Color splitBehind;          // 0x508bf4: a positive split difference
    static Color localPlayer;          // 0x508bf0: standings, the local player
    static Color notStarted;           // 0x508bec: standings, a player who has not started
    static Color leader;               // 0x508be8: standings, the leader
};

#endif
