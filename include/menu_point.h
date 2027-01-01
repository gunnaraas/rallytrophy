#ifndef MENU_POINT_H
#define MENU_POINT_H
// A 2D point. Its empty inline constructor and missing destructor must stay for the match (TrackSelectMenu and
// CarSelectMenu). Its real name is not known.
// History: analysis/history/headers.md
struct MenuPoint {
    MenuPoint() {}
    void Set(float px, float py) { x = px; y = py; }
    float x, y;
};
#endif
