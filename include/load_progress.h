// Progress-bar spans of the stage loader (static initialisers at 0x40c780-0x40c960): the loading bar value of a
// phase is `fraction * span + start`.
#ifndef LOAD_PROGRESS_H
#define LOAD_PROGRESS_H

struct LoadSpan {
    float start, span;
    LoadSpan(float s, float p) : start(s), span(p) {}
    ~LoadSpan() {}
};

extern LoadSpan DAT_00508490, DAT_00508488, DAT_00508480, DAT_00508478, DAT_00508470, DAT_00508468, DAT_00508460;

#endif
