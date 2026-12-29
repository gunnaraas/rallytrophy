#ifndef MENU_POINT_H
#define MENU_POINT_H
// A 2D point with an empty inline constructor and no destructor: the two in TrackSelectMenu and in CarSelectMenu take an inline site each in its constructor
// (the budget then leaves the first string's _Tidy a call) but have no unwind state in the original. Its real name is not known.
struct MenuPoint {
    MenuPoint() {}
    void Set(float px, float py) { x = px; y = py; }
    float x, y;
};
#endif
