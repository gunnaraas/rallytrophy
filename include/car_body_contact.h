// Car body vs. triangle-list collision (0x41ca70). Layouts inferred from pseudocode.
// Formerly include/unk_41ca70.h.
#ifndef CAR_BODY_CONTACT_H
#define CAR_BODY_CONTACT_H
#include <string>
#include "race.h"
#include "col_model.h"
#include "view_frustum.h"

// 2026-12-15 (iteration 233): CTri is Tri (include/unk_418570.h, which now has these fields).

// 2026-12-19 (iteration 276): CBox was the ColHolder (include/unk_419f00.h: model = p, mn / mx / ctr / rad = box.a / b / c / d); its only
// user was ColBody (retired below).

// 2026-12-19 (iteration 277): CHit is the CarBody's BodyElem (include/unk_41b9e0.h); its last user, CarBody::CollideWith 0x41d7d0, records
// into elems.

// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h.

// 2026-12-25 (iteration 355): CPlane was the FrustumPlane. Previous lines: commit de751bd2.

// 2026-12-24 (iteration 336): Tri3 is in include/unk_41d7d0.h. Previous lines: commit f36ec135.

extern struct HashMap g_edgePairs;   // edge-pair set (src/car_body.cpp) [0x508510]

// 2026-12-19 (iteration 276): ColBody was a view of the CarBody (include/unk_41b9e0.h): Collide 0x41ca70 is CarBody::Collide (pos =
// position, ax / ay / az = local rows, box = attach, hits = elems, nHits = contactCount).
#endif
