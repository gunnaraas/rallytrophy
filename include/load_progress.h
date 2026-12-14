// Progress-bar spans of the stage loader (static initialisers at 0x40c780-0x40c960): the loading bar value of a
// phase is `fraction * span + start`.
#ifndef LOAD_PROGRESS_H
#define LOAD_PROGRESS_H

struct LoadSpan {
    float start, span;
    LoadSpan(float s, float p) : start(s), span(p) {}
    ~LoadSpan() {}
};

// The seven spans DAT_00508460..DAT_00508490 are file-statics of src/unk_40c280.cpp (2026-12-14 TU audit: referenced only
// from 0x40c792..0x40e4b7 and 0x40f390's loops).

#endif
