// Progress-bar spans of the stage loader (static initialisers at 0x40c780-0x40c960): the loading bar value of a
// phase is `fraction * span + start`.
#ifndef LOAD_PROGRESS_H
#define LOAD_PROGRESS_H

struct LoadSpan {
    float start, span;
    LoadSpan(float s, float p) : start(s), span(p) {}
    ~LoadSpan() {}
};

// The seven spans 0x508460..0x508490 are file-statics of src/stage.cpp.

#endif
