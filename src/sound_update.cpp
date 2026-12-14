// T_56b0b0::Update (0x499f80): Miles Sound System wrapper.
#include "rallytrophy.h"
#include <math.h>
#include "sound_transform.h"

int ComparePriority(const void* a, const void* b); // 0x498360 (sound.cpp), qsort comparator, descending priority

// A point in listener space (no destructor, unlike Vector3, so Update needs no EH frame).
struct Point3 {
    float x, y, z;
};

// Transposes the 3x3 rotation part (defined after Update, not inlined).
// (A function rather than a Matrix member: adding members to Matrix changes
// the setup dialog's codegen in winmain.cpp.)
void __fastcall Transpose3x3(Matrix& matrix);

// Inverts a rotation + translation matrix in place (inlined in Update). Each dot product is summed from the
// z term down (the original's x87 order; one-expression sums are reordered by VC6 whatever their spelling).
static inline void InvertRigid(Matrix& matrix)
{
    float y = matrix.m[1][2] * matrix.m[3][2];
    y += matrix.m[1][1] * matrix.m[3][1];
    y = -(y + matrix.m[1][0] * matrix.m[3][0]);
    float z = matrix.m[2][2] * matrix.m[3][2];
    z += matrix.m[2][1] * matrix.m[3][1];
    z = -(z + matrix.m[2][0] * matrix.m[3][0]);
    float x = matrix.m[0][2] * matrix.m[3][2];
    x += matrix.m[0][1] * matrix.m[3][1];
    x = -(x + matrix.m[0][0] * matrix.m[3][0]);
    matrix.m[3][0] = x;
    matrix.m[3][1] = y;
    matrix.m[3][2] = z;
    Transpose3x3(matrix);
}

// ObjectList::AddTail expanded in place, as Update's original does. Update has no EH frame, and the real
// `new Node` (Node has a dtor, so it needs EH states) is refused for inlining here: a raw operator new plus
// the ctor stores behind the null check gives the same bytes without EH.
static __forceinline void AddTailInline(ObjectList<SoundSource*>& list, SoundSource* item)
{
    ObjectList<SoundSource*>::Node* node;
    if (!list.m_free) {
        node = (ObjectList<SoundSource*>::Node*)operator new(sizeof(*node));
        node = node ? (node->next = node->prev = 0, node->data = 0, node) : 0;
    } else {
        node = list.m_free;
        ObjectList<SoundSource*>::Node* next = node->next;
        list.m_free = next;
        list.m_freeCount -= 1;
    }
    node->data = item;
    node->prev = list.m_tail;
    node->next = 0;
    if (list.m_tail) {
        list.m_tail->next = node;
    } else {
        list.m_head = node;
    }
    list.m_tail = node;
    list.m_count++;
}

// NONMATCHING: RALLYTROPHY 0x499f80
// Same control flow and call order (voice-limited branch first, sorted branch second) but the x87 sums of the
// inlined InvertRigid evaluate in a different term order and registers/stack slots drift (1240 vs 1298 bytes).
// 2026-12-06 rung 10 (Sonnet): 1240 -> 1294 bytes, 970 -> 737 differing. The missing bytes were the inline ObjectList::AddTail
// (original expands it with the Node ctor and null check; ours called AddTail out of line): AddTailInline above.
// The cull test in the near loop is `distanceSq > far*far` with the cull branch first, and the gain chain is
// `if (distance > near) { far < distance ? 0 : near/distance } else if (volume != 127)`: both layouts now follow the original.
// Left: the original keeps the sorted-array pointer in ebx while ours hoists the 0x20 of `flags.changed3D |= 1` into ebx
// (the original does mov/or/mov with no hoist; |=, = x|1, struct copy, word copy, pointer all give the same hoist),
// and the x87 order of the two TRANSFORM_POINT/InvertRigid blocks (original keeps x/y/z on the FPU stack for the sqrt).
// 2026-12-08 (iteration 91, ~45 compiles, no gain, stays 1294/737): Update has no m_voices/sample idioms; named locals for baseMin/baseMax/farDistance/priority bias (insdiff 182 -> 150-165 but 1295 bytes and 741+ differing, not kept), z*z+y*y+x*x sum order and a Length(Point3) helper (same/188), C++ transform in the sorted branch (1244 bytes), sorted pointer as index k / global count / local array / moved store (1278-1294; index form drops the ebx hoist but loses 16 bytes), MarkChanged3D helper and SoundFlags copy for the |= 1 (no change), InvertRigid term orders (xyz/yxz same, others 875), view reference locals. The original keeps x/y/z on the FPU stack across the sqrt (fld st(1); fmul st,st(2); fstp st(2)) and stores the distance with fstp+fld; no plain form reproduced that. Follow-up (~50 compiles total): the 150-line form is `float baseMin = source->baseMinDistance;` (declared before or after oldMin) in the sorted branch, 1295 bytes / 744 differing; baseMin is read once (a single-use copy, so steering, not kept); farDistance (2 uses) alone stays 188 lines.
// 2026-12-09 (iteration 106, rung 3, ~90 compiles): 1294/737/93 lines -> 1288/335/87. Levers: the by-value MarkedChanged3D helper
// (mov/or/mov like the original, and no ebx constant hoist, which also freed the frame slot: sub esp 0x2c -> 0x28 now) and the sorted
// array written as `DAT_00569e74[k++] = source` (ebx walks it as in the original). Left: first-block fld hoist before the m_position
// copies, the original's `fld st(1)` squares with y/z kept on the FPU stack across the sqrt, ecx/eax/edx numbering. No gain: sum term
// orders (all 6, x2 parenthesisations), float locals for position/m_position, `127 !=`, helpers for the volume test, matrix/position
// declared outside the loops (+worse), by-reference Mark helpers, bitfield copies. `(volume ^ 127)` removes the hoist too (562/49 lines): steering, not kept.
// original: T_56b0b0::Update
// Per-frame update: master volume, speech queue, listener view matrix, then
// 3D source culling. With more audible sources than 3D voices, sources are
// ranked by distance-based priority and only the best ones get voices.
// 2026-12-05 (asm->inline-helper sweep): both TRANSFORM_POINT sites as X87Xform with direct arguments: 970 -> 974 bytes, insdiff 315 -> 321. Not kept.
// Merge review 2026-12-09: merged the index form only (1278 bytes, 523 differing, insdiff 93 -> 85). NOT merged: the by-value MarkedChanged3D(flags) setter helper (1288, 335 differing, 87 lines; a contrived setter = steering). Lead: the original's separate load/or/store of the changed3D bit, which stops VC6 hoisting 0x20/0x7f into ebx and gives the original's frame (sub esp,0x28).
// 2026-12-09 (iteration 112): include/sound.h declares flags `volatile unsigned` (SOUND_CHANGED_* bits) and playing
// volatile; `source->flags |= SOUND_CHANGED_DISTANCES` is now the original's load/or/store, no 0x20 hoist into ebx:
// 1278 -> 1289 bytes (orig 1298), 523 -> 310 differing, insdiff --norm 85 -> 25 lines. Left: the x87 operand orders of
// the inverse view transform and the distance sum (fld st(1) form), and the baseMin/baseMax copy store order.
// 2026-12-09 (iteration 114, rung 10, Opus, ~105 compiles): 1289 -> 1298 bytes (= size), 310 -> 60 differing, insdiff --norm
// 25 -> 8 lines (raw 107 -> 14). The 9 bytes were the sorted branch's length: the original holds y and z on the x87 stack as
// doubles (NOTES "Normalise tails", ContactList form: fld y; fld z; fld x; fmul x; fld st(1)...; fsqrt; fstp st(2); fstp st(0)),
// so `double y, z` copies; the cast `(float)sqrt(..) + 0.001f` keeps the DWORD constant (`y + 0.001f` loads a QWORD) and
// nearDistance read after the distance gives the original's fstp/fld of distance (before it: fst). InvertRigid: one-expression
// sums are canonicalised by VC6 (all 12 orders/operand spellings of y compile alike); summed from the z term down with +=
// gives the original's column order 2,1,0. Near branch: x,z,y term order in distanceSq (y,z,x emitted), min copy before max
// (VC6 emits max first like the original), position stores in x,y,z order (emitted z,y,x as in the original).
// Left (14 raw lines): fld m[1][2] hoisted above the `this` reload and position copies (original: after the z and y stores),
// and x's first two terms load m[3][c] first in the original (fld m32; fmul m02), ours the row element; the 12 x operand /
// += / x+t spellings, all 6 y/z/x computation orders x 2 store orders, a float* view, Dot3(row, row) helpers (1301 bytes),
// direct m_view code, early row-0 reads and `Matrix&`/`Vector3&` locals do not move either.
// 2026-12-13 (iteration 140, rung 3b, ~110 compiles): stays 1298/60/8 lines. Best steered variant (60 -> 2 differing bytes, insdiff --norm 0 lines; only the first y term's fld/fmul operand order m[3][2]/m[1][2] is swapped): InvertRigid with one-use temps for the translation, `float t2y = m[3][2]` before y (used only in y's first term) and `float t2x = m[3][2], t1x, t0x` before x (x terms as m[0][c] * t_c). Temps in x alone: 52/6 lines; in z or all three or shared at the top: worse (1290 bytes). Unused initialised locals have no effect. Operand swaps, double/const/ref/pointer temps, a temp on the row element m[1][2] (35 bytes, hoist returns), all 6 compute x 6 store orders: no gain. Saved as scratch/v102.cpp in the workspace. Lead: the temps only matter by turning the first fld into a late load; the remaining swap needs the y first term loaded row-first while scheduled late.
// 2026-12-13 (iteration 141, rung 3b, ~115 compiles): stays 1298/60/8 lines. The lead's t2y temp only fixes placement: the original's fld m[1][2] sits exactly where a load that depends on the m[3][2] position store lands (after the z and y stores, before the x store), while ours hoists any m[1][2] load (plain, temp of any type/order, y = m12; y *= m32) to just after the rep movs; a temp operand is always loaded first. Barriers give row-first + late but over-constrain: an inline-result store fence `Translation(m_view)[1] = ...` or a volatile store on y/z (z,y,x source order: 9-12 bytes; the m_position.x load is then held below the fence; saved as scratch/v_fence9.cpp) and an inline-result read `Row(matrix, 1)[2]`/`At()` (fld after all three stores, 22-24 bytes; with t2y 14). Pointer spellings (`float* translation = m_view.m[3]`, `const float* row1`, `float (*m)[4]`) make VC6 drop real dependencies (fld above the stores or the rep movs: miscompile). No change: position store orders (always emitted z,y,x), SetTranslation/position inside InvertRigid (values forwarded, 1285-1289), Matrix& / Matrix* / ViewOf() / (m_view = m_listener) provenance, InvertRigid as a member of a derived struct, float* flat indexing, struct copy of the translation (lea form, 1293), temp reuse (lever t: 2 / 4 bytes), double/float temp pairs (16 combos, 35). Lead: something makes only the m[1][2] load depend on the z (or y) store but not the x store or the m_position loads.
// 2026-12-14 (iteration 157, rung 3b, ~38 compiles): stays 1298/60/8 lines. Rebuilt the 2-byte steered variant (one-use temps t2y/t2x/t1x/t0x in InvertRigid; scratch/v102.cpp in the workspace) and tried to move its last swap (first y term loads m[3][2] before m[1][2]): operand order t2y*m12, const/double/pointer/reference temps (double 52, pointer/ref 44), a row pointer r1[2], second temp for m12 (35, hoist returns), y *= t2y, no-op arithmetic: all 2 bytes or worse. Volatile store barriers on the position stores (any one of x/y/z last or in the middle, 8 combos, with or without px/py/pz locals): 17-37 bytes, they regroup the m_position loads and shift ecx/eax/edx; m12 passed as a parameter loaded from m_listener (35). Not kept.
void T_56b0b0::Update()
{
    if (m_disabled) {
        return;
    }
    if (m_volumeDirty) {
        AIL_set_digital_master_volume(m_driver, m_volume);
    }
    PlayNextSpeech(1);
    m_view = m_listener;
    m_view.m[3][0] = m_position.x;
    m_view.m[3][1] = m_position.y;
    m_view.m[3][2] = m_position.z;
    InvertRigid(m_view);
    while (m_audible.m_head) {
        m_audible.RemoveNode(m_audible.m_head);
    }
    ObjectList<SoundSource*>::Node* node;
    for (node = m_sources3D.m_head; node; node = node->next) {
        SoundSource* source = node->data;
        if (source->state == 1 || source->playing || source->culled) {
            AddTailInline(m_audible, source);
        }
        if (source->state == 2) {
            Stop3D(source);
            source->state = 0;
        }
    }
    if (m_paused) {
        return;
    }
    if (m_audible.m_count <= m_voices3DCount) {
        for (node = m_audible.m_head; node; node = node->next) {
            SoundSource* source = node->data;
            Point3 position;
            const Matrix* matrix = &m_view;
            const Vector3* point = &source->position;
            Point3* result = &position;
            TRANSFORM_POINT();
            float distanceSq = position.x * position.x + position.z * position.z + position.y * position.y;
            if (distanceSq > source->farDistance * source->farDistance) {
                if (!source->culled) {
                    Stop3D(source);
                }
                if (source->loop) {
                    source->culled = 1;
                }
                source->state = 0;
            } else {
                float oldMin = source->minDistance;
                source->minDistance = source->baseMinDistance;
                source->maxDistance = source->baseMaxDistance;
                if (distanceSq < source->nearDistance * source->nearDistance && source->volume != 127) {
                    source->minDistance = (float)sqrt(distanceSq) * source->rolloff + 0.001f;
                }
                if (oldMin != source->minDistance) {
                    source->flags |= SOUND_CHANGED_DISTANCES;
                }
                if (source->state == 1 || source->culled) {
                    Play3D(source);
                    source->state = 0;
                } else {
                    Update3D(source);
                }
            }
        }
    } else {
        DAT_00569e70 = m_audible.m_count;
        int k = 0;
        for (node = m_audible.m_head; node; node = node->next) {
            SoundSource* source = node->data;
            float gain = 1.0f;
            Point3 position;
            const Matrix* matrix = &m_view;
            const Vector3* point = &source->position;
            Point3* result = &position;
            TRANSFORM_POINT();
            float oldMin = source->minDistance;
            source->minDistance = source->baseMinDistance;
            source->maxDistance = source->baseMaxDistance;
            double y = position.y, z = position.z;
            float distance = (float)sqrt(position.x * position.x + z * z + y * y) + 0.001f;
            float nearDistance = source->nearDistance;
            if (distance > nearDistance) {
                if (source->farDistance < distance) {
                    gain = 0.0f;
                } else {
                    gain = nearDistance / distance;
                }
            } else if (source->volume != 127) {
                source->minDistance = distance * source->rolloff + 0.001f;
            }
            if (source->minDistance != oldMin) {
                source->flags |= SOUND_CHANGED_DISTANCES;
            }
            DAT_00569e74[k++] = source;
            source->priority = gain + DAT_00500438[source->priorityClass & 0xf];
        }
        qsort(DAT_00569e74, DAT_00569e70, sizeof(SoundSource*), ComparePriority);
        int i;
        for (i = m_voices3DCount; i < DAT_00569e70; i++) {
            SoundSource* source = DAT_00569e74[i];
            Stop3D(source);
            if (source->loop) {
                source->culled = 1;
            }
        }
        for (i = 0; i < m_voices3DCount; i++) {
            SoundSource* source = DAT_00569e74[i];
            if (source->state == 1 || source->culled) {
                Play3D(source);
                source->state = 0;
            } else {
                Update3D(source);
            }
        }
    }
    m_volumeDirty = 0;
}

// FUNCTION: RALLYTROPHY 0x49b570
// original: FUN_0049b570
void __fastcall Transpose3x3(Matrix& matrix)
{
    float t = matrix.m[0][1];
    matrix.m[0][1] = matrix.m[1][0];
    matrix.m[1][0] = t;
    t = matrix.m[0][2];
    matrix.m[0][2] = matrix.m[2][0];
    matrix.m[2][0] = t;
    t = matrix.m[1][2];
    matrix.m[1][2] = matrix.m[2][1];
    matrix.m[2][1] = t;
}
