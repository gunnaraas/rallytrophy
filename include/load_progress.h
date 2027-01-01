// Progress-bar spans of the stage loader: the loading bar value of a phase is `fraction * span + start`.
#ifndef LOAD_PROGRESS_H
#define LOAD_PROGRESS_H

struct LoadSpan {
    float start, span;
    LoadSpan(float s, float p) : start(s), span(p) {}
    ~LoadSpan() {}
};

// The seven spans 0x508460..0x508490 are file-statics of src/stage.cpp.

#endif
