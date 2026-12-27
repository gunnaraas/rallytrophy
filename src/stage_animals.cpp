// Stage save block / mode setters (0x416e70..0x416ef0).
// Segment 0x416e61..0x4182d0.
#include "stage.h"
#include <vector>
#include "rallytrophy.h"
#include "stage_base.h"
#include "stage_zone_lookup.h"
#include "debug_log.h"
#include "animal_path.h"
#include <string>
#include "xstring_rep.h"
#include <stdlib.h>
#include <math.h>
#include "race.h"
#include "tri_collector.h"
#include "scene_object.h"
#include "animal_trace.h"
#include "x87_cross.h"
#include "model_file.h"             // ModelFile (Stage::Load)
#include "model_triangle_cache.h"    // MeshNode (the animal's mesh)
#include "car.h"              // Car (the player's car; its body is CarBody)

// FUNCTION: RALLYTROPHY 0x416e70
// Writes the save block: version 0x204, the word at +0x13f0 and the 0x200 bytes at +0x13f8.
void Stage::Save(File* f)
{
    // The size of the block that follows. ReplayRace::Load 0x48f600 reads it as such.
    int size = 0x204;
    f->Write(&size, 4);
    f->Write(&animalLogCount, 4);
    f->Write(animalLog, 0x200);
}

// FUNCTION: RALLYTROPHY 0x416ec0
// Loads the save block (word + 0x80 words) written by S10Stage::Save.
void Stage::LoadSaveBlock(void* data)
{
    int* s = (int*)data;
    animalLogCount = s[0];
    for (int i = 0; i < 0x80; i++) animalLog[i] = s[1 + i];
}

// FUNCTION: RALLYTROPHY 0x416ef0
// Sets the stage mode (+0x13ec); mode 1 also clears +0x13f0, modes 1 and 2 clear +0x13f4.
void Stage::SetReplayMode(int mode)
{
    switch (mode) {
    case 1:
        animalLogCursor = 0;
        animalLogCount = 0;
        break;
    case 2:
        animalLogCursor = 0;
        break;
    }
    replayMode = mode;
}


// Stage animals / props (0x416f30 group). Stage::UpdateAnimal (0x417540) sits between Stage::Reset 0x417430 and NearSphere 0x417e60 in the original.
// 0x417540: per-player update of the roaming animal (picks a path record near the player, walks it, drops a hit sphere).

char g_propStageNumberText[12];  // 0x5084f4: _itoa scratch buffer
extern int g_minSplitTriangles;  // 0x4f6048

static const float kBoundsHeight = 25.0f;   // 0x004e13f4
static const float kGroundProbe = 10.0f;   // 0x004e13f8

static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// The locals of the update have an empty destructor (cleanup states 0-8 in the original), the hit sphere too.

/* FUNCTION: RALLYTROPHY 0x416f30 */
// Exact on real std::strings, with the log call of the 1.00 build, the middle point in Vec3 operators and props.push_back (the out-of-line insert 0x417ee0).
// Loads data/stage<N>.apf props, then models/animal_run.bmf.
void Stage::Load()
{
    animalMesh = 0;
    if (!g_race.networkGame && !g_race.arcadeMode && g_options.wildlifeEnabled) {
        std::string path = name;
        path += "data/stage";
        path += _itoa(stageNumber, g_propStageNumberText, 10);
        path += ".apf";
        if (!File::Exists(path.c_str()))
            return;
        {
            File f(path.c_str(), 0x81);
            int magic, ver;
            f.Read(&magic, 4);
            f.Read(&ver, 4);
            if (magic == 0x2122 && ver == 100) {
                int count;
                f.Read(&count, 4);
                for (int i = 0; i < count; i++) {
                    AnimalPath prop;                       // two 12-byte reads: segment start and end
                    f.Read(&prop, 0xc);
                    f.Read(&prop.b, 0xc);
                    Vec3 mid = prop.a;
                    mid += prop.b;
                    mid *= 0.5f;
                    ResetPoint* cp = NearestResetPoint(&mid, 0);
                    if (cp) {
                        float dx = prop.b.x - prop.a.x;
                        float dz = prop.b.z - prop.a.z;
                        prop.resetPoint = cp->index;
                        prop.available = 1;
                        dx = (float)sqrt(dz * dz + dx * dx);
                        prop.length = dx;
                        animalPaths.push_back(prop);
                    } else {
                        DEBUG_LOG("cannot find nearest resetpoint for animal path %i", i);
                    }
                }
            }
            f.Close();
            std::string model = name;
            model += "models/animal_run.bmf";
            std::string tex = name;
            tex += "textures/";
            ModelFile m(model.c_str(), tex.c_str(), &texCache, &stageMaterials, 0);
            MeshSet* a = new MeshSet;
            animalMesh = a;
            a->Load(&m);
            for (int k = 0; k < (int)m.objects.size(); k++) {
                delete m.objects[k];
            }
            a->loop = 1;
            // Through MeshSet::GetOwner, as Car does.
            a->GetOwner()->lightMask = 0x7f;
            MeshNode* mesh = a->GetOwner()->meshes.At(0);
            for (unsigned i = 0; i < mesh->chunks.size(); i++)
                mesh->chunks[i]->material->materialSources |= 4;
        }
    }
}


// Zeroes a vector.
static inline void Clear(Vec3& v)
{
    v.x = v.y = v.z = 0.0f;
}

// FUNCTION: RALLYTROPHY 0x417430
// The 0x1378 centre is written through a Vec3 view (cx/cy/cz are adjacent floats) so the cy store schedules before
// the ptrs load.
// History: analysis/history/stage_animals.md
void Stage::Reset()
{
    animalRecord = -1;
    animalTime = 0;
    animalActive = 0;
    Clear(animalPosition);
    animalDistance = 0;
    // Through the collector's Reserve: reserve() one inline level down leaves its size() a call, as in the original.
    groundTrace.Reserve(256);
    animalLogCursor = 0;
    for (unsigned i = 0; i < animalPaths.size(); i++)
        animalPaths[i].available = 1;
}

// FUNCTION: RALLYTROPHY 0x417540
// The up axis is a Vec3 temporary: with a named local the scheduler gets three more possible-alias edges, and local30 would not be loaded first. The zero
// of animalDir.y stands after animalPhase (see the line).
// The roaming animal: picks the path record nearest to a car that comes close (or the replay's record), walks the animal along it and scares it off.
// History: analysis/history/stage_animals.md
void Stage::UpdateAnimal(Player* player, int time, int dt)
{
    Car* car = player->car;
    unsigned int idx = 0xffffffff;
    AnimalPath* r;
    float rate;
    float f4;
    float f5;

    if (animalRecord == -1) {
        unsigned int i = 0;
        int local30 = 0;
        if (GetReplayMode() == 2) {
            if (animalLogCount <= 0) goto tail;
            if (!(animalLogCursor < animalLogCount)) animalLogCursor = 0;
            int k = animalLogCursor;
            int tk = animalLog[2 * k + 1];
            if (time + dt <= tk) goto tail;
            idx = animalLog[2 * k];
            AnimalPath& p = animalPaths[idx];
            if (p.available == 0) goto tail;
            local30 = (time - tk) + dt;
            animalLogCursor = k + 1;
        } else {
            CarBody* body = car->body;
            Vec3 pp;
            pp.x = body->position.x; pp.y = body->position.y; pp.z = body->position.z;
            float r2 = scene.animalActivateDistance * scene.animalActivateDistance;
            float best = r2; best *= 10.0f;
            float dd = scene.animalActivateDistance - scene.animalScareDistance;
            float inner = dd * dd;
            for (; i < animalPaths.size(); i++) {
                // The record reference is taken before the flag test (the original reads the flag, then forms &p).
                AnimalPath& p = animalPaths[i];
                if (p.available != 0) {
                    Vec3 q;
                    q.x = p.a.x; q.y = p.a.y; q.z = p.a.z;
                    float dx = q.x - pp.x;
                    float dz = q.z - pp.z;
                    float d = dz * dz + dx * dx;
                    if (d < r2 && d > inner && d < best) {
                        idx = i;
                        best = d;
                    }
                }
            }
        }        if (idx != 0xffffffff) {
            r = &animalPaths[idx];
            r->available = 0;
            if (GetReplayMode() != 2) {
                int lim = RoundF(scene.animalPropability * 1023.0f);
                if ((rand() & 0x3ff) > lim) goto tail;
            }
            animalTime = local30;
            animalPosition = r->a;
            // The binary does NOT flatten the direction: y is overwritten by the two lines below and ends as r->b.y - r->a.y. (The same store placed after
            // animalPhase = 0 would give the original's store order, because /Oa lets the `-=` overtake it, but then reads as y = 0.)
            animalDir = r->b;
            animalDir -= r->a;
            animalDistance = 0.0f;
            animalPhase = 0.0f;
            // Reads as "flatten the direction", probably the author's line, but the binary does NOT do it: /Oa lets the y of `animalDir -= r->a`
            // above be stored after this zero (fsub at 0x417775, zero at 0x41777e, fstp at 0x417787), so y ends as r->b.y - r->a.y.
            animalDir.y = 0.0f;
            animalRecord = idx;
            animalActive = 1;
            animalDir *= 1.0f / animalDir.Length();
            // The up axis is a temporary: a named local can be reached through r for VC6, so its three stores hold back the load of r->a.x.
            X87Cross(&animalSide.x, &((const Vec3&)Vec3(0.0f, 1.0f, 0.0f)).x, &animalDir.x);
            if (GetReplayMode() == 1) {
                int n = animalLogCount;
                animalLog[2 * n] = idx;
                animalLog[2 * n + 1] = time;
                animalLogCount = n + 1;
            }
        }
    }
tail:
    int cur = animalRecord;
    if (-1 < cur && animalActive != 0) {
        CarBody* b2 = car->body;
        Vec3 dv(b2->position);
        rate = scene.animalSpeed[0];
        dv -= animalPosition;
        f4 = dv.x * dv.x;
        f4 = dv.z * dv.z + f4;
        f4 = dv.y * dv.y + f4;
        f4 = (float)sqrt(f4);
        if (f4 < scene.animalScareDistance + scene.animalScareDistance) {
            if (f4 <= scene.animalScareDistance) {
                rate = scene.animalSpeed[1];
            } else {
                f4 = (f4 - scene.animalScareDistance) / scene.animalScareDistance;
                rate = (1.0f - f4) * scene.animalSpeed[1];
                rate += f4 * scene.animalSpeed[0];
            }
        }
        // The original divides (the constant has its own place in .rdata, 0x4e1400: VC6 names an unrounded reciprocal differently).
        f5 = (float)dt / 1000.0f;
        // The record is taken before the time step (the original's ebx / edi use).
        r = &animalPaths[cur];
        animalTime = animalTime + dt;
        animalPhase += (f5 * scene.animalAnimationSpeed * rate) / scene.animalSpeed[0];
        animalPhase -= floorf(animalPhase);
        f5 = f5 * rate + animalDistance;
        animalDistance = f5;
        if (r->length < f5) {
            animalActive = 0;
            animalRecord = -1;
            return;
        }
        f5 = f5 / r->length;
        animalPosition = r->b;
        animalPosition -= r->a;
        animalPosition *= f5;
        animalPosition += r->a;

        Vec3 lo;
        Vec3 hi;
        lo = animalPosition;
        hi = animalPosition;
        lo.x -= 3.0f;
        lo.y -= kBoundsHeight + kBoundsHeight;
        lo.z -= 3.0f;
        hi.x += 3.0f;
        hi.y += kBoundsHeight + kBoundsHeight;
        hi.z += 3.0f;
        SceneSphere sph;
        sph.center.x = animalPosition.x;
        sph.center.y = animalPosition.y;
        sph.center.z = animalPosition.z;
        sph.radius = kBoundsHeight + kBoundsHeight;
        TriCollector* trace = &groundTrace;
        trace->hits.clear();
        trace->limit = 0xf;
        groundTrace.SetSphere(&sph);
        trace->mn = lo;
        trace->mx = hi;
        CollectInSphere(trace, &sph);

        ModelObject* obj = animalMesh->owner;   // the animal's model part
        Vec3 a;
        Vec3 b;
        a = animalPosition;
        b = animalPosition;
        a.y += kGroundProbe;
        b.y += kGroundProbe;
        a += animalDir * obj->ownBounds.max.z;
        b += animalDir * obj->ownBounds.min.z;
        Vec3 frontNormal;
        Vec3 backNormal;
        Vec3 ray(0.0f, kGroundProbe * -2.0f, 0.0f); // -2.0f is the pooled literal DAT_004e13fc
        float h1 = trace->Cast(0.1f, &a, &ray, &frontNormal, 0);
        float h2 = trace->Cast(0.1f, &b, &ray, &backNormal, 0);
        animalMesh->Interp(animalPhase);

        if (h1 < 1.0f && h2 < 1.0f) {
            obj->local.Row(2) = frontNormal;
            obj->local.Row(2) -= backNormal;
            obj->local.Row(2) *= 1.0f / obj->local.Row(2).Length();
            obj->local.Row(0) = animalSide;
            X87Cross(&obj->local.Row(1).x, &obj->local.Row(2).x, &obj->local.Row(0).x);
            obj->position = animalPosition;
            obj->position.y = (frontNormal.y + backNormal.y) * 0.5f;
            return;
        }
        obj->local.Row(2) = animalDir;
        obj->local.Row(0) = animalSide;
        X87Cross(&obj->local.Row(1).x, &obj->local.Row(2).x, &obj->local.Row(0).x);
        obj->position = animalPosition;
    }
}


// PE transcription preserves the original stack-spilled vector components and x87 evaluation order.
// FUNCTION: RALLYTROPHY 0x417e60
// ScenePoint declared then assigned, `d -= centre`; the named `float sq = d.SquaredLength();` keeps the dead dz
// store.
// History: analysis/history/stage_animals.md
int Stage::NearSphere(const float* p, float r)
{
    int hit = 0;
    if (animalRecord != -1) {
        Vec3 d;
        d = *(const Vec3*)p;
        d -= animalPosition;
        float sq = d.SquaredLength();
        if (sq <= r * r)
            hit = 1;
    }
    return hit;
}

// FUNCTION: RALLYTROPHY 0x417ee0
// Exact: StageProp's points are PropPoint (ScenePoint + a __forceinline operator=), so the inlined
// StageProp::operator= copies a/b singly instead of calling ScenePoint::operator= twice per site. The call
// pattern and all 818 bytes then match; the dtor call resolves to the folded empty function 0x402c90.
// fakematch: the __forceinline PropPoint::operator= (plain ScenePoint::operator= is not inlined at that depth).
// SYMBOL: ?insert@?$vector@UAnimalPath@@V?$allocator@UAnimalPath@@@std@@@std@@QAEXPAUAnimalPath@@IABU3@@Z
// History: analysis/history/stage_animals.md



// FUNCTION: RALLYTROPHY 0x418220
// SYMBOL: ?_Construct@std@@YAXPAUAnimalPath@@ABU2@@Z
// Placement copy through the implicit copy constructor (real template instance, or hand copy under `if (dst)`).
// History: analysis/history/stage_animals.md

// FUNCTION: RALLYTROPHY 0x418270
// SYMBOL: ??4AnimalPath@@QAEAAU0@ABU0@@Z
// StageProp's implicit operator= (ScenePoint::operator= inlined, then the length/checkpoint/flag tail).
// History: analysis/history/stage_animals.md
