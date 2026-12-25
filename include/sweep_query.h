// Swept-sphere query against the collected collision triangles (0x418b90). Same layout as TriCollector (tri_collector.h).
// Formerly include/unk_418b90.h.
#ifndef SWEEP_QUERY_H
#define SWEEP_QUERY_H
#include <string>
#include <vector>
#include "car_body_contact.h"

// 2026-12-15 (iteration 233): SweepQuery is TriCollector (include/unk_418570.h); Cast 0x418b90 is TriCollector::Cast. Old text:
#if 0
struct SweepQuery {
    std::vector<CTri*> hits;     // 0x00 (pad, first, last, end)
    CTri* head;                  // 0x10
    float Cast(float r, float* org, float* dir, float* outPt, float* outN); // 0x418b90
};
#endif
#endif
