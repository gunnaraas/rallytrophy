// Stage checkpoint / zone helpers 0x414750-0x414fb0.
// 2026-12-14 (iteration 173): split off unk_414750.cpp: zone/checkpoint helpers 0x414870..0x414fb0 (segment 0x414861..0x416de0).
// 2026-12-15 (iteration 234): the full Stage first (Stage::AddPoint, the TrackOwner view is retired).
#include "stage.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "unk_414750.h"

struct F3 { float x, y, z; };

// FUNCTION: RALLYTROPHY 0x414870
// Nearest-zone scan. Use `continue` exits with the `always` case in an else arm (gives the original's edi/ebx
// registers). Sum each dot product in three statements like d2 (one expression makes VC6 emit the z term first);
// `double best` seeded from DAT_004e13e0.
// History: analysis/history/unk_414750.md
// 2026-12-15 (iteration 234): Stage member (was ZoneStage::FindZone; first / last = Stage::cameraZones).
// 2026-12-15 (iteration 236): the zones are Cameras (ZoneInfo retired): position, local rows, farPlane (the range), flag.
// 2026-12-23 (iteration 319): cameraZones is a std::vector (begin() / end(); was first / last). Previous line: commit 73a3db46.
Camera* Stage::FindCameraZone(const float* p)
{
    Camera* found = 0;
    float best = 1000000.0f;   // 2026-12-24 (iteration 339): was a double. Previous line: commit 49036c08.
    float d2;
    for (Camera** it = cameraZones.begin(); it != cameraZones.end(); ++it) {
        Camera* z = *it;
        F3 d;
        d.x = p[0];
        d.y = p[1];
        d.z = p[2];
        d.x -= z->position.x;
        d.y -= z->position.y;
        d.z -= z->position.z;
        d2 = d.y * d.y;
        d2 += d.z * d.z;
        d2 += d.x * d.x;
        if (d2 < best && d2 < z->farPlane * z->farPlane) {
            if (!z->flag) {
                float t = d.y * z->local.m[9];
                t += d.z * z->local.m[10];
                t += d.x * z->local.m[8];
                if (!(*(unsigned*)&t & 0x80000000)) {
                    float a = d.y * z->local.m[1];
                    a += d.z * z->local.m[2];
                    a += d.x * z->local.m[0];
                    if (fabsf(a) - 3.0f < t) {
                        float b = d.y * z->local.m[5];
                        b += d.z * z->local.m[6];
                        b += d.x * z->local.m[4];
                        if (fabsf(b) - 3.0f < t) {
                            best = d2;
                            found = z;
                        }
                    }
                }
            } else {
                best = d2;
                found = z;
            }
        }
    }
    return found;
}

// Vector with an empty destructor and the out-of-line operator- (0x414330); the live copies give the original its EH frame.
// 2026-12-15 (iteration 230): TrkVec retired; AddPoint uses Vec3 (operator- 0x414330; `Vec3 pos(*(Vec3*)&body->m[12])` copies as ints like the original, the three-float constructor gives fld/fstp: 32 bytes differ). Exact:
#if 0
struct TrkVec { float x, y, z; ~TrkVec() {} TrkVec operator-(const TrkVec& o) const; };
#endif

// fakematch: y*y is computed into its own statement first so VC6 squares the deeper x87 value (y) before z.
static __forceinline double SumSq(double z, double y) { double yy = y * y; return yy + z * z; }

// Appends a track point at the body's current position once it is more than 10 units from the last one.
// FUNCTION: RALLYTROPHY 0x4149d0
// Exact through three fakematch shapes: x*x as a shared double, the float-cast compare (fcomp dword), and SumSq
// computing y*y in its own statement (VC6 otherwise squares the top-of-stack z first). Keeps push_back for the insert.
// 2026-12-09 (iteration 114): ~35 compiles of fakematch-free forms (plain sum compared and sqrt'd, float/double locals, LenSq/Len forceinline helpers, every x/y/z association): all 296-318 bytes vs 324, 116-154 differing; VC6 CSEs the squares, only the xx double temp + SumSq keep the original's partial reuse.
// History: analysis/history/unk_414750.md
// 2026-12-15 (iteration 234): Stage member (was TrackOwner::AddPoint: obj = trackObj, pts = trackPoints).
void Stage::AddPoint()
{
    // 2026-12-23 (iteration 322): Stage::trackPoints is a std::vector<TrackPoint>. Previous lines: commit 0ef44b3d.
    int n = trackPoints.size();
    int i = n - 1;
    TrackObj* o = trackObj;
    TrackBody* body = o->body;
    Vec3 pos(body->m.translation());
    TrackPoint* p = trackPoints.begin();
    Vec3 d = pos - p[i].matrix.Position();
    double xx = d.x * d.x;  // fakematch: double temp keeps x*x live on the x87 stack across the sqrt
    if ((float)(d.z * d.z + d.y * d.y + xx) > 100.0f) {  // fakematch: float cast gives the fcomp dword compare
        TrackPoint tp;
        tp.index = n;
        memcpy(&tp, &o->body->m, 0x40);
        tp.distance = (float)sqrt(xx + SumSq(d.z, d.y)) + trackPoints[i].distance;
        trackPoints.push_back(tp);
    }
}

// 2026-12-24 (iteration 336): CpStage was the Stage, its CpCell the TimedLists of the grid cell (StageLoader::lists, include/unk_40c280.h). Previous lines: commit f36ec135.

// The checkpoint handed out when there is none: the layout of Checkpoint (include/unk_481390.h) in plain floats. 2026-12-24 (iteration 343): was TrackPoint, whose matrix has a
// constructor and a destructor; a Checkpoint itself (its position is a Vec3) or a TrackPoint gives a constructor call that the original does not have.
struct DefaultCheckpoint {
    float m[12];                          // 0x00 matrix rows
    float pos[3];                         // 0x30
    float m3c;                            // 0x3c
    float distance;                       // 0x40
    int index;                            // 0x44
    DefaultCheckpoint() {}
    ~DefaultCheckpoint() {}
};

// Nearest checkpoint to position among those of its cell, then moved back by flag steps (clamped to the stage).
// FUNCTION: RALLYTROPHY 0x414dc0
// 2026-12-22 (iteration 303): exact, no steering. The count is one local used by the guard and by the clamp: a global register web that is split
// around the loop (first part edi, the clamp reads it from memory again). `best` belongs inside the guard: declared before it, its
// colouring priority is -18 against the count's -16 and the count takes ebp. CpTable::Clamp is gone. Previous lines: commit 416f2662
// History: analysis/history/unk_414870.md
Checkpoint* Stage::NearestCheckpoint(Vec3* position, int flag)
{
    static DefaultCheckpoint def;
    TimedLists* lists = &Cell(&position->x)->lists;   // d holds the checkpoints that pass through the cell
    int count = checkpointCount;
    if (count != 0 && lists->d.size() != 0) {
        Checkpoint* best = 0;
        float bestD2 = 1000000000.0f;
        for (int i = 0; i < (int)lists->d.size(); i++) {
            float q[3] = {position->x, position->y, position->z};
            const float* c = (const float*)&((Checkpoint*)lists->d[i])->position;
            F3 d = {q[0] - c[0], q[1] - c[1], q[2] - c[2]};
            float d2 = d.y * d.y + d.z * d.z + d.x * d.x;
            if (d2 < bestD2) {
                bestD2 = d2;
                best = (Checkpoint*)lists->d[i];
            }
        }
        int idx = best->index - flag;
        if (idx < 0) idx = 0;
        else if (idx >= count) idx = count - 1;
        return &checkpoints[idx];
    }
    def.index = 0; def.distance = 0;
    def.m[3] = 0; def.m[2] = 0; def.m[1] = 0;
    def.m[7] = 0; def.m[6] = 0; def.m[4] = 0;
    def.m[11] = 0; def.m[9] = 0; def.m[8] = 0;
    def.m3c = 1; def.m[10] = 1; def.m[5] = 1; def.m[0] = 1;
    def.pos[0] = 0; def.pos[1] = 5; def.pos[2] = 3;

    return (Checkpoint*)&def;
}

// FUNCTION: RALLYTROPHY 0x414fb0
Checkpoint* Stage::GetCheckpoint(int index)
{
    Checkpoint* r = 0;
    if (index >= 0 && index < checkpointCount) r = &checkpoints[index];
    return r;
}

char g_resetStageNumberText[16];  // 0x5084e4: _itoa scratch buffer
// 2026-12-15 (iteration 234): ResetRec is Stage's StE48 (same empty ctor / dtor, 0x48 bytes); old line:
#if 0
struct ResetRec { char b[0x48]; ResetRec() {} ~ResetRec() {} };   // ctor/dtor are the folded empty 0x402c90
#endif

// FUNCTION: RALLYTROPHY 0x414b20
// 2026-12-15 (iteration 234): Stage member (was StageResetLoader::LoadReset on raw offsets: 8 = name, 4 = stageCount, 0xa08 = arra08,
// 0xa04 = checkpointCount, 0xa00 = unka00, the last record's word at 0x40). The track directory is the StString stand-in of a std::string.
// 2026-12-17 (iteration 262): the `*(std::string*)&name` view stays: Stage::name as a real std::string (include/stage.h) breaks
// Stage::~Stage 0x40ebc0 (2001 B / 237 differing, orig 1975: the member's destructor expands differently) in src/unk_40c790.cpp.
void Stage::LoadReset()
{
    std::string path = name + "data/reset";   // 2026-12-23 (iteration 322): Stage::name is a std::string. Previous line: commit 0ef44b3d.
    char* num = g_resetStageNumberText;
    _itoa(stageNumber, num, 10);
    path += num;
    path += ".bin";
    if (!File::Exists(path.c_str())) return;
    File f;
    f.Open(path.c_str(), 0x81);
    int count;
    f.Read(&count, 4);
    Checkpoint* recs = new Checkpoint[count];
    checkpoints = recs;
    for (int i = 0; i < count; i++) f.Read(&recs[i], 0x48);
    f.Close();
    checkpointCount = count;
    if (0 < count) trackLength = recs[count - 1].distance;
}
