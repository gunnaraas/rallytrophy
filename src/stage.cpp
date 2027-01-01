#define STAGE_FULL_LAYOUT   // stage.h defines it too; the TU needs it before race.h
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "stage_cell.h"
#include "load_progress.h"
// Stage scene mesh scans and the object grid (0x40eb80-0x4110c0).
#include <windows.h>
#include "float_to_int.h"
// The classes from here on are outside the precompiled part: StageScene::~StageScene 0x40eb80 stands behind the first
// function that needs it, as in the original, not behind the ctype guard.
#pragma hdrstop
#include "stage_scene.h"
#include "scene_object.h"
// Stage::Stage (0x40c9b0): loads a stage - track/stage config, the stage model (objects, lights,
// splits, checkpoints, signs), sky/sun, collision model, grid, AI path.
#include <new>
#include <vector>
#include <stdexcept>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "stage.h"
#include "col_model.h"                 // ColHolder / ColModel (the collision blocks)
#include "model_triangle_cache.h"
#include "sprite_list.h"
#include "x87_cross.h"
// Stage::~Stage (0x40ebc0): releases all owned sub-objects. Layout: include/stage.h.
// Stage grid cell population (0x40f390).
#include "pace_note_queue.h"
#include "x87_xform.h"
// Stage::LoadEffect (0x410720): picks the river/waterfall/water effect for a mesh by the effect kind or the name of its material.
#include "car_particles.h"
#include "tex_scroller.h"
#include "water_animator.h"
#include "snow_fall.h"
// Race scene setup (0x4137c0). Map: analysis/range-409690.md.
#include "sky.h"
#include <memory>
#include "rain_effect.h"
#include "car.h"
#include "menu_screen.h"
#include "slot_menu.h"
#include "save_game.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "game.h"
#include "city_light.h"
#include "model_file.h"
#include "light.h"
#include "fpu_control.h"
#include "game_options.h"
#include "stage_base.h"
#include "debug_log.h"
// The Stage module (0x40c280..0x411110) is one translation unit: its pieces (0x40c830.., 0x40eb80, 0x410380..0x4110c0) surround
// Stage::Stage, Stage::~Stage, Stage::FillCells and Stage::LoadEffect in address order, and the loading-bar LoadSpan globals
// 0x508460..0x508494 (dynamically initialised by the _$E stubs 0x40c790..0x40c990, 7 objects) are read only from Stage::Stage and
// Stage::Build: file statics. The Stage body 0x40c790..0x4110c0 has no ctype<wchar_t>::id initialiser pair.


#include "config_type.h"

// Length of a vector. __forceinline: its two uses then take nothing from the inliner's budget in Stage::Stage.
// fakematch: 2026-12-25 (iteration 363, untagged until now): the helper is ours; as plain inline 606 bytes of Stage::Stage differ, with Vec3::Length() 622. Not needed once small Vec3 members are __forceinline (history file, 0x40c9b0).
static __forceinline float Length3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return (float)sqrt(a * a + b * b + c * c);
}

// fakematch: 2026-12-25 (iteration 363, untagged until now): the helper is ours; `starts[0] = Vec3(..)` and so on give 8690 bytes in Stage::Stage instead of 8656. Not needed once small Vec3 members are __forceinline (history file, 0x40c9b0).
static inline void SetStart(Vec3& s, float x, float y, float z)
{
    s.x = x;
    s.y = y;
    s.z = z;
}

// Place of the loading bar at the fraction t (0..1) of a phase.
static inline float SpanAt(const LoadSpan& phase, float t) { return t * phase.span + phase.start; }

static const float kCellMargin = 15.0f;   // 0x004e13b4

// Defined behind LoadConfig, in the order of the original's data.
extern ConfigKey g_waterfallKeys[4];   // 0x4f3b50
extern ConfigKey g_riverKeys[2];       // 0x4f3b70
extern ConfigKey g_lakeKeys[4];        // 0x4f3b80
extern char g_waterLoopPath[];         // 0x4f3ba0

// Compiler-generated $E initialisers and atexit registrations of these globals.
static LoadSpan g_loadSpanObjects(0.0f, 0.05f);  // 0x508490
static LoadSpan g_loadSpanBlocks(0.05f, 0.05f);  // 0x508488

// Keys of the flare ini (0x4f3000, 51 entries).
ConfigKey FlareKeys[51] = {
    { "GlowMap", CONFIG_STRING },
    { "GlowSize", CONFIG_FLOAT },
    { "NumberOfRings", CONFIG_INT },
    { "Ring00Map", CONFIG_STRING },
    { "Ring00SizeSharpness", CONFIG_VECTOR2 },
    { "Ring00ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring01Map", CONFIG_STRING },
    { "Ring01SizeSharpness", CONFIG_VECTOR2 },
    { "Ring01ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring02Map", CONFIG_STRING },
    { "Ring02SizeSharpness", CONFIG_VECTOR2 },
    { "Ring02ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring03Map", CONFIG_STRING },
    { "Ring03SizeSharpness", CONFIG_VECTOR2 },
    { "Ring03ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring04Map", CONFIG_STRING },
    { "Ring04SizeSharpness", CONFIG_VECTOR2 },
    { "Ring04ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring05Map", CONFIG_STRING },
    { "Ring05SizeSharpness", CONFIG_VECTOR2 },
    { "Ring05ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring06Map", CONFIG_STRING },
    { "Ring06SizeSharpness", CONFIG_VECTOR2 },
    { "Ring06ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring07Map", CONFIG_STRING },
    { "Ring07SizeSharpness", CONFIG_VECTOR2 },
    { "Ring07ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring08Map", CONFIG_STRING },
    { "Ring08SizeSharpness", CONFIG_VECTOR2 },
    { "Ring08ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring09Map", CONFIG_STRING },
    { "Ring09SizeSharpness", CONFIG_VECTOR2 },
    { "Ring09ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring10Map", CONFIG_STRING },
    { "Ring10SizeSharpness", CONFIG_VECTOR2 },
    { "Ring10ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring11Map", CONFIG_STRING },
    { "Ring11SizeSharpness", CONFIG_VECTOR2 },
    { "Ring11ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring12Map", CONFIG_STRING },
    { "Ring12SizeSharpness", CONFIG_VECTOR2 },
    { "Ring12ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring13Map", CONFIG_STRING },
    { "Ring13SizeSharpness", CONFIG_VECTOR2 },
    { "Ring13ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring14Map", CONFIG_STRING },
    { "Ring14SizeSharpness", CONFIG_VECTOR2 },
    { "Ring14ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring15Map", CONFIG_STRING },
    { "Ring15SizeSharpness", CONFIG_VECTOR2 },
    { "Ring15ScaleLocRot", CONFIG_VECTOR3 },
};

// fakematch: 2026-12-25 (iteration 363, untagged until now): integer copies of three floats; `sunPosition = p->position` gives 6251 differing bytes in Stage::Stage, plain inline 412. Not needed once small Vec3 members are __forceinline (history file, 0x40c9b0).
static __forceinline int& Bits(float& f) { return *(int*)&f; }   // the int bit pattern of a float member (the original copies them with integer moves)

// FUNCTION: RALLYTROPHY 0x40c790
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x40c7b0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x40c7e0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x40c800
// SYMBOL: _$E25


// Compiler-generated $E initialisers and atexit registrations of the loading-bar spans.
static LoadSpan g_loadSpanColBlocks(0.1f, 0.1f);  // 0x508480
static LoadSpan g_loadSpanColModels(0.2f, 0.3f);  // 0x508478
static LoadSpan g_loadSpanColParts(0.5f, 0.3f);  // 0x508470
static LoadSpan g_loadSpanGridObjects(0.8f, 0.1f);  // 0x508468
static LoadSpan g_loadSpanNodes(0.9f, 0.1f);  // 0x508460
char g_stageNumberText[32];  // 0x508440: _itoa scratch buffer

// FUNCTION: RALLYTROPHY 0x40c830
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x40c850
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x40c880
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x40c8a0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x40c8d0
// SYMBOL: _$E38

// FUNCTION: RALLYTROPHY 0x40c8f0
// SYMBOL: _$E40

// FUNCTION: RALLYTROPHY 0x40c920
// SYMBOL: _$E43

// FUNCTION: RALLYTROPHY 0x40c940
// SYMBOL: _$E45

// FUNCTION: RALLYTROPHY 0x40c970
// SYMBOL: _$E48

// FUNCTION: RALLYTROPHY 0x40c990
// SYMBOL: _$E50

// FUNCTION: RALLYTROPHY 0x40c9b0
// Loads a stage: the track, object and collision models, the grid, start positions, signs and checkpoints, sprites, environment and AI path.
// a: rally (track number), b: stage number, c: the LoadScreen* as an int, d != 0: loads the path of the AI drivers too.
// Exact (8656 bytes). What makes it match, each computed from a trace:
// - texCache.enableAlpha = 1 through a reference (SetEnableAlpha): the scheduler then ranks the member stores before it above `push a` of _itoa(a, ...);
// - sunPosition through SetStart, as the seven start positions;
// - the light's rows: m[8], m[10], then m[4..6], by element (five Row() sites less);
// - Length3 forced inline: 128 nodes less from the budget. The total before `ai += "data/stage"` is then 28471 (it has to be in
//   (28463, 28499] with the three appends expanding max_size), root's share 67 (below 69), and the total before the last c_str 34972 (in (34964, 35000]).
// The `node` local in the loop over blockObjs is part of it.
// History: analysis/history/stage.md
Stage::Stage(int a, int b, int c, int d)
{
    char num[6];
    int i;
    unsigned int n;

    // Members with constructors are built by the compiler (see stage.h); only the plain fields are set up here.
    texCache.SetDetail(g_detail.track > 2 ? 2 : g_detail.track);

    loadingLabel = (LoadScreen*)c;
    positionalSounds = 0; positionalSoundCount = 0;
    waterfallLoaded = 0; waterfallTex[0] = 0; waterfallTex[1] = 0; river1Loaded = 0; river1Tex[0] = 0;
    river1Tex[1] = 0; river2Loaded = 0; river2Tex[0] = 0; river2Tex[1] = 0; lakeLoaded = 0;
    animalMesh = 0; replayMode = 0; animalLogCount = 0; trackLength = 0;
    texCache.SetEnableAlpha(1);
    trackNumber = a;
    stageNumber = b;

    // track directory: data/tracks/track<a>/ (the original pushes the first argument here)
    _itoa(a, g_stageNumberText, 10);
    std::string& root = name;
    root = "data/tracks/track";
    root += g_stageNumberText;
    root += "/";
    unsigned short fpcw = GetFpuControlWord();

    // stage config: <root>data/stage<N>.txt
    std::string cfg(root);
    cfg += "data/stage";
    cfg += _itoa(stageNumber, g_stageNumberText, 10);
    cfg += ".txt";
    LoadConfig(cfg.c_str());

    viewRadius = g_renderOptions.drawDistance * 1.42f; // the pooled literal at 0x4e13cc
    // start grid positions (7 starts)
    SetStart(starts[0], 0.0f, 5.0f, 3.0f);
    SetStart(starts[1], 1.5f, 5.0f, 3.0f);
    SetStart(starts[2], -1.5f, 5.0f, 1.0f);
    SetStart(starts[3], 1.5f, 5.0f, -1.0f);
    SetStart(starts[4], -1.5f, 5.0f, -3.0f);
    SetStart(starts[5], 1.5f, 5.0f, -5.0f);
    SetStart(starts[6], -1.5f, 5.0f, -7.0f);
    trackRecording = 0; resetPointCount = 0; resetPoints = 0; splitsPerLap = 0;
    sky = 0; weatherEffect = 0; particleSprites[0] = 0; particleSprites[1] = 0;
    skyObject = 0; carEnvTex = 0; SetStart(sunPosition, 0.0f, 1000.0f, 0.0f); gridCells = 0;

    // loading screen caption: "<name> - <text> <n>\n<text137>"
    std::string line;                                     // function-scope strings: destroyed at the end
    std::string text;
    NetRace* net = g_race.netRace;
    int race = net->m_rally;
    text += GetText(race + 0xb4);
    text += " - ";
    if (g_race.arcadeMode == 0) {
        text += GetText(0x1a);
        text += " ";
        int stageNumber = net->m_stageNumber;
        _itoa(stageNumber, num, 10);
        text += num;
    } else {
        text += GetText(0x2a);
        text += " ";
        text += GetText(0x1b);
        text += " ";
        int stageNumber = net->m_stageNumber;
        _itoa(stageNumber - g_game->trackSelect.rally[race - 1].firstArcade, num, 10);
        text += num;
    }
    text += "\n";
    line = text;
    line += GetText(0x137);
    loadingLabel->SetText(line.c_str());

    // model file names
    std::string stageModel(root);
    stageModel += "models/stage";
    stageModel += _itoa(stageNumber, g_stageNumberText, 10);
    stageModel += ".bmf";
    std::string texDir(root);
    texDir += "textures/";

    ModelFile mf1(stageModel.c_str(), texDir.c_str(), &texCache, &stageMaterials, 0);

    std::string skyModel(root);
    skyModel += "models/stage";
    skyModel += _itoa(stageNumber, g_stageNumberText, 10);
    skyModel += "sky.bmf";
    ModelFile mf2(skyModel.c_str(), texDir.c_str(), &texCache, &skyMaterials, 0);

    // sky / sun from the sky model
    for (int obj = 0; obj < (int)mf2.objects.size(); obj++) {
        SceneNode* p = mf2.objects[obj];
        if (stricmp(p->name.c_str(), "sky") == 0) {
            skyObject = p;
            (p)->lightMask = 0;
        } else {
            if (stricmp(p->name.c_str(), "sun") == 0) {
                Bits(sunPosition.x) = Bits(p->position.x);
                Bits(sunPosition.y) = Bits(p->position.y);
                Bits(sunPosition.z) = Bits(p->position.z);
            }
            if (p)
                delete p;
        }
    }
    for (SpriteList::Node* node = skyMaterials.m_head; node; ) {       // materials list of the sky model
        Sprite* m = node->data;
        node = node->next;
        m->materialSources = 0xf;
        m->unk14 = 0;
    }

    // stage objects (model 1, list at +0x48)
    for (i = 0; i < (int)mf1.objects.size(); i++) {
        SceneNode* node = mf1.objects[i];
        SceneNode* p = node;                       // the copy that the lists take by reference (lives in memory)
        if (node->type == 2) {
            if (((Light*)node)->kind == 1) {
                node->lightMask = 126;
                Light* light = (Light*)p;
                light->color.x = scene.lightColor.x;
                light->color.y = scene.lightColor.y;
                light->color.z = scene.lightColor.z;
                if (sunPosition.SquaredLength() > 0.1f) {
                    float nx = -sunPosition.x;
                    float nz = -sunPosition.z;
                    float len = (float)sqrt(nx * nx + nz * nz);
                    if (len > 1e-5f) {
                        float dx = nx / len;
                        float dz = nz / len;
                        // The row's y in a local and the row read by element: each saves an inline call site (the constructor's inline total
                        // was 35002 of 35000 before the last c_str()).
                        float k = 1.0f - light->local.m[9] * light->local.m[9];
                        if (k <= 0.0f)
                            k = 0.0f;
                        float s = (float)sqrt(k);
                        // Single elements through m[], the direction before the up row, as in the exact suspension function 0x45ad40.
                        light->local.m[8] = s * dx;
                        light->local.m[10] = s * dz;
                        light->local.m[4] = 0.0f;
                        light->local.m[5] = 1.0f;
                        light->local.m[6] = 0.0f;
                        X87Cross(&light->local.Row(0).x, &light->local.Row(1).x, &light->local.Row(2).x);
                        // The row named once, for the inline budget.
                        Vec3& right = light->local.Row(0);
                        right *= 1.0f / Length3(right);
                        X87Cross(&light->local.Row(1).x, &light->local.Row(2).x, &light->local.Row(0).x);
                        Vec3& up = light->local.Row(1);
                        up *= 1.0f / Length3(up);
                    }
                }
            } else if (((Light*)node)->kind == 2 && node->parent != 0) {
                CityLight* light = new CityLight(node, &texCache, &cityGlowSprite, &cityFlareSprite);
                node->Detach();
                preloadObjs.push_back(light);
                sceneObjs.push_back(light);
            }
        } else {
            node->lightMask = 1;
            if (p->type == 1) {
                ((ModelObject*)p)->TintVertices(&scene.meshTint.x);
                if ((p->flags & 0x80) != 0) {
                    MeshNode* mesh = ((ModelObject*)p)->meshes.At(0);
                    for (unsigned int k = 0; k < mesh->chunks.size(); k++) {
                        Sprite* e = mesh->chunks[k]->material;
                        e->diffuse[0] = 0.25f;
                        e->diffuse[1] = 0.25f;
                        e->diffuse[2] = 0.25f;
                    }
                }
            }
        }
        sceneObjs.push_back(p);
        loadingLabel->Draw(SpanAt(g_loadSpanObjects, (float)(i + 1) / (float)(int)mf1.objects.size()));
    }

    // model 1 list at +0x38
    for (i = 0; i < (int)mf1.blocks.size(); i++) {
        ModelObject* t = mf1.blocks[i];
        blockObjs.push_back(t);
        blockObjs[i]->TintVertices(&scene.meshTint.x);
        blockObjs[i]->SetBaked(1);
        blockObjs[i]->RebuildTriangleCache();
        blockObjs[i]->lightMask = 1;
        loadingLabel->Draw(SpanAt(g_loadSpanBlocks, (float)(i + 1) / (float)(int)mf1.blocks.size()));
    }

    // model 1 parts (+0x28): splits, starts, signs, checkpoints, plain objects
    int lodMask = (g_detail.track > 2) ? 0 : 0x40;
    for (i = 0; i < (int)mf1.parts.size(); ) {
        SceneNode* node = mf1.parts[i];
        SceneNode* p = node;
        if (node->type == 3) {
            Camera* part = (Camera*)p;
            cameraZones.push_back(part);
            if (strnicmp(p->name.c_str(), "z", 1) == 0)
                part->autoFov = 1;
        } else if (node->type == 2) {
            // the == 1 block sits out of line after the loop (VC6: if (!x) A else B)
            // (written == 1 first; its push is cross-jumped into the plain-object push below)
            if (((Light*)node)->kind == 1) {
                preloadObjs.push_back(p);
            } else if (((Light*)node)->kind == 2) {
                CityLight* light = new CityLight(node, &texCache, &cityGlowSprite, &cityFlareSprite);
                preloadObjs.push_back(light);
                sceneObjs.push_back(light);
                i++;
                continue;
            }
        } else if (strnicmp(p->name.c_str(), "split", 5) == 0) {
            AddSplit((PlaceObj*)p);
        } else {
            int kind = p->name.length();   // "start" is 5 characters long
            if ((kind == 5 || kind == 7) && strnicmp(p->name.c_str(), "start", 5) == 0) {
                AddStart((PlaceObj*)p);
                i++;
                continue;
            }
            if (strnicmp(p->name.c_str(), "sign_", 5) == 0) {
                StageSign* s = new StageSign;
                s->pos = p->position;
                memcpy(&s->mat, &p->local, 0x40);
                Vec3 ext; ext.x = 250.0f; ext.y = 200.0f; ext.z = 250.0f;
                Vec3 c(p->ownBounds.center);
                c.y = p->ownBounds.min.y * 0.2f + p->ownBounds.max.y * 0.8f;
                s->body = new CarBody((const ModelObject*)p, 150.0f, &ext, &p->ownBounds.center);
                s->body->SetSignCollision((ModelObject*)p);
                s->body->position = p->position;
                s->drag = 1.45f;
                s->Reset();
                signs.push_back(s);
            } else if (strnicmp(p->name.c_str(), "checkpoint", 10) == 0) {
                StageSign* s = new StageSign;
                s->pos = p->position;
                memcpy(&s->mat, &p->local, 0x40);
                Vec3 ext; ext.x = 100.0f; ext.y = 100.0f; ext.z = 100.0f;
                s->body = new CarBody((const ModelObject*)p, 25.0f, &ext, &p->ownBounds.center);
                s->body->SetCheckpointCollision((ModelObject*)p);
                s->body->position = p->position;
                s->drag = 1.45f;
                s->Reset();
                signs.push_back(s);
            } else {
                if ((p->flags & lodMask) == 0)
                    preloadObjs.push_back(p);
            }
        }
        i++;
    }

    // grid from the model bounds
    gridMin = mf1.trackMin;
    gridMax = mf1.trackMax;
    cellSize = mf1.trackCellSize;
    gridCols = FloatToInt((gridMax.x - gridMin.x) / cellSize.x + 0.5f);
    gridRows = FloatToInt((gridMax.z - gridMin.z) / cellSize.z + 0.5f);
    gridMax.x = (float)gridCols * cellSize.x + gridMin.x;
    gridMax.z = (float)gridRows * cellSize.z + gridMin.z;
    gridSize = gridMax - gridMin;
    int cells = gridRows * gridCols;
    gridCells = new StageCell[cells];
    {
        Vec3 c(gridMin);
        c.x = cellSize.x * 0.5f + c.x;
        float z = cellSize.z * 0.5f + c.z;
        for (int r = 0; r < gridRows; r++) {
            float x = c.x;
            for (int cc = 0; cc < gridCols; cc++) {
                StageCell* cell = &gridCells[r * gridCols + cc];
                cell->x = x;
                cell->y = 0.0f;
                cell->z = z;
                x += cellSize.x;
            }
            z += cellSize.z;
        }
    }
    for (n = 0; n < blockObjs.size(); n++) {
        StageDerived* e = new StageDerived(blockObjs[n]);
        gridEntries.push_back(e);
        // Through the accessor (name ours): an inlined accessor leaves the value of its own that a one-use local would give.
        StageCell* cell = Cell(&e->GetNode()->ownBounds.center.x);
        cell->nodes.push_back(e);
    }

    // collision model (c.bmf)
    std::string colModel(root);
    colModel += "models/stage";
    colModel += _itoa(stageNumber, g_stageNumberText, 10);
    colModel += "c.bmf";
    ModelFile mf3(colModel.c_str(), texDir.c_str(), 0, &colMaterials, 0);

    for (i = 0; i < (int)mf3.objects.size(); i++) {
        SceneNode* node = mf3.objects[i];
        colObjects.push_back(node);
    }
    for (i = 0; i < (int)mf3.blocks.size(); i++) {
        ModelObject* block = mf3.blocks[i];
        colBlocks.push_back(block);
        colBlocks[i]->SetBaked(1);
        loadingLabel->Draw(SpanAt(g_loadSpanColBlocks, (float)(i + 1) / (float)(int)mf3.blocks.size()));
    }
    for (n = 0; n < colBlocks.size(); n++) {
        ModelObject* o = colBlocks[n];
        ColHolder* m = new ColHolder(o, 0); // the cell/collision lists hold the model pointer itself
        m->Update();
        m->model->BuildTree(16);
        colModels.push_back(m);
        StageCell* cell = Cell(&o->ownBounds.center.x);
        cell->colModels.push_back(m);
        if (o)
            delete o;
        loadingLabel->Draw(SpanAt(g_loadSpanColModels, (float)((int)(n + 1)) / (float)colBlocks.size()));
    }
    for (i = 0; i < (int)mf3.parts.size(); i++) {
        ModelObject* p = mf3.parts[i];
        if (p->type == 1) {
            MeshNode* mesh = ((ModelObject*)p)->meshes.At(0);
            if (mesh->vertexCount == 0) {
                DebugLogStub("FATAL ERROR: collision mesh %s has no vertices.", p->name.c_str());
                // The ThrowInfo behind every throw here names .?AVruntime_error@std@@.
                throw std::runtime_error(std::string("collision mesh %s has no vertices", p->name.c_str()));
            }
            if (mesh->triangleCount == 0) {
                DebugLogStub("FATAL ERROR: collision mesh %s has no triangles.", p->name.c_str());
                throw std::runtime_error(std::string("collision mesh %s has no triangles", p->name.c_str()));
            }
            (p)->SetBaked(1);
            ColHolder* m = new ColHolder((ModelObject*)p, 0);
            m->Update();
            m->model->BuildTree(16);
            if (m->model->valid == 0)
                DebugLogStub("ERROR: collision mesh %s has degenerate triangles.", p->name.c_str());
            StageCell* cell = Cell(&p->ownBounds.center.x);
            cell->colModels.push_back(m);
            colModels.push_back(m);
        }
        if (p)
            delete p;
        loadingLabel->Draw(SpanAt(g_loadSpanColParts, (float)(i + 1) / (float)(int)mf3.parts.size()));
    }

    LoadReset();
    LoadSoundFiles();
    Build();
    FillCells();
    ScanEffects();
    LoadSounds();
    modelCache.Preload(*(std::vector<ModelObject*>*)&preloadObjs);
    for (n = 0; n < blockObjs.size(); n++)
        modelCache.AddObject(blockObjs[n]);
    modelCache.AddObject((ModelObject*)skyObject);
    SetFpuControlWord(fpcw);
    InitEnvironment(texDir);
    aiPath = new AiPath;
    if (d != 0) {
        std::string ai(root);
        ai += "data/stage";
        ai += _itoa(stageNumber, g_stageNumberText, 10);
        ai += ".ai";
        aiPath->Load(ai.c_str());
    }
    LoadAnimal();
    ResetAnimal();

}


// FUNCTION: RALLYTROPHY 0x40eb80
// SYMBOL: ??1StageScene@@QAE@XZ
// Out-of-line copy of the inline StageScene destructor (the unwind thunks of Stage's constructor and destructor call
// it); the ten empty-destructor members reproduce the original unwind state 9 for the member at 0x7c.

// FUNCTION: RALLYTROPHY 0x4143e0
// SYMBOL: ??1?$vector@UTrackPoint@@V?$allocator@UTrackPoint@@@std@@@std@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x414420
// SYMBOL: ??1?$vector@UAnimalPath@@V?$allocator@UAnimalPath@@@std@@@std@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x414460
// SYMBOL: ?size@?$vector@PAUResetPoint@@V?$allocator@PAUResetPoint@@@std@@@std@@QBEIXZ

// FUNCTION: RALLYTROPHY 0x40ebc0
// The body deletes the owned objects in the original's order; the member destruction that follows is generated
// from the layout in stage.h (states 41..0, StageScene's destructor inlined with states 42-51).
Stage::~Stage()
{
    delete[] gridCells;
    unsigned int i;
    for (i = 0; i < sceneObjs.size(); i++) {
        delete sceneObjs[i];
    }
    for (i = 0; i < blockObjs.size(); i++) {
        delete blockObjs[i];
    }
    for (i = 0; i < gridEntries.size(); i++) {
        delete gridEntries[i];
    }
    for (i = 0; i < objectEntries.size(); i++) {
        delete objectEntries[i];
    }
    for (i = 0; i < colModels.size(); i++) {
        delete colModels[i];
    }
    for (i = 0; i < signs.size(); i++) {
        delete signs[i];
    }
    delete animalMesh;
    delete skyObject;
    delete sky;
    delete weatherEffect;
    stageMaterials.DeleteAll();
    colMaterials.DeleteAll();
    skyMaterials.DeleteAll();
    delete particleSprites[1];
    delete particleSprites[0];
    delete[] resetPoints;
    delete aiPath;
    if (ambientTrack) {
        // Through the accessor GetSample (include/sound.h): with it no helper is needed for the events below either.
        g_soundSystem->ReleaseSample(ambientTrack->GetSample());
    }
    delete ambientTrack;
    for (int k = 0; k < ambientCount; k++) {
        g_soundSystem->ReleaseSample(ambient[k].eventSample);
    }
    delete[] ambient;
    delete[] paceNotes;
    delete[] positionalSounds;
}


// FUNCTION: RALLYTROPHY 0x40f390
// Enters the things of each cell into the lists of all cells within their reach: objects draw radius + own radius, collision models 15 m +
// radius, reset points 100 m, pace notes 25 m; lights go into every cell.
// History: analysis/history/stage.md
void Stage::FillCells()
{
    float invW = 1.0f / cellSize.x;
    float margin = kCellMargin;
    int gy = 0, gx;
    float invH = 1.0f / cellSize.z;
    float s = cellSize.z * cellSize.z + cellSize.x * cellSize.x;
    float diag = (float)sqrt(s);
    for (; gy < gridRows; gy++) {
        for (gx = 0; gx < gridCols; gx++) {
            StageCell* cell = &gridCells[gridCols * gy + gx];
            unsigned int i;
            for (i = 0; i < cell->nodes.size(); i++) {
                SceneNode* obj = cell->nodes[i]->node;
                float r = viewRadius + obj->ownBounds.radius;
                int nx = FloatToInt((r + diag) * invW) + 1;
                int ny = FloatToInt((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++) {
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->ownBounds.center.x;
                        float dy = c->z; dy -= obj->ownBounds.center.z;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < lim)
                            c->lists.InsertBlock((int)cell->nodes[i], (float)sqrt(d2) - obj->ownBounds.radius);
                    }
                }
            }
            for (i = 0; i < cell->refs.size(); i++) {
                SceneNode* obj = cell->refs[i]->node;
                if (obj->type != 2) {
                    float r = viewRadius + obj->ownBounds.radius;
                    int nx = FloatToInt((r + diag) * invW) + 1;
                    int ny = FloatToInt((r + diag) * invH) + 1;
                    int x0 = gx - nx, x1 = nx + gx;
                    int y0 = gy - ny, y1 = gy + ny;
                    if (x0 < 0) x0 = 0;
                    if (x1 > gridCols) x1 = gridCols;
                    if (y0 < 0) y0 = 0;
                    if (y1 > gridRows) y1 = gridRows;
                    float lim = diag * 0.5f + r;
                    lim = lim * lim;
                    Vec3 p;
                    X87XformT(&p.x, &obj->ownBounds.center.x, obj->local.m, &obj->position.x);
                    int y, x;
                    for (y = y0; y < y1; y++) {
                        for (x = x0; x < x1; x++) {
                            StageCell* c = &gridCells[gridCols * y + x];
                            float dx = c->x - p.x;
                            float dy = c->z - p.z;
                            float d2 = dx * dx + dy * dy;
                            if (d2 < lim)
                                c->lists.InsertObject((int)cell->refs[i], (float)sqrt(d2) - obj->ownBounds.radius);
                        }
                    }
                } else {
                    for (int k = 0; k < gridRows * gridCols; k++)
                        gridCells[k].lists.InsertObject((int)cell->refs[i], 0.0f);
                }
            }
            for (i = 0; i < cell->colModels.size(); i++) {
                ColHolder* obj = cell->colModels[i];
                float r = margin + obj->box.radius;
                int nx = FloatToInt((r + diag) * invW) + 1;
                int ny = FloatToInt((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->box.center.x;
                        float dy = c->z; dy -= obj->box.center.z;
                        if (dx * dx + dy * dy < lim)
                            c->lists.AddColModel((int)obj);
                    }
            }
            for (i = 0; i < cell->resetPoints.size(); i++) {
                float rd = diag;
                ResetPoint* obj = cell->resetPoints[i];
                rd += 100.0f;
                int nx = FloatToInt(rd * invW) + 1;
                int ny = FloatToInt(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + 100.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->position.x;
                        float dy = c->z; dy -= obj->position.z;
                        if (dx * dx + dy * dy < lim)
                            c->lists.AddResetPoint((int)obj);
                    }
            }
            for (i = 0; i < cell->paceNotes.size(); i++) {
                float rd = diag;
                PaceNote* obj = cell->paceNotes[i];
                rd += 25.0f;
                int nx = FloatToInt(rd * invW) + 1;
                int ny = FloatToInt(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + 25.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->position.x;
                        float dy = c->z; dy -= obj->position.z;
                        if (dx * dx + dy * dy < lim)
                            c->lists.AddPaceNote((int)obj);
                    }
            }
        }
    }
}
// Stage object-grid build (0x40fcc0).


// FUNCTION: RALLYTROPHY 0x40fcc0
// Puts the objects into their cells: an object that touches the first node of its cell is attached to that node, any other gets an entry of its
// own. Then the reset points and the pace notes are put into their cells.
// One counter for all four loops, SpanAt() as in Stage::Stage for the bar, and the two progress values that the 1.00 build still
// uses (see the fakematch line). Traced: the `paceNotes` read of loop 4 needs a number 0 mod 4 and that of loop 3 must not be 0 mod 4;
// the inline sites settle that together with the budget.
// History: analysis/history/stage.md
void Stage::Build()
{
    // fakematch: 2026-12-23 (iteration 324): `total` and `first` are unused here. The 1.00 build (0x40e4b0) computes both at these two places
    // and draws one bar over both loops: (i + 1) / total, then (i + 1 + first) / total. 1.01 has a phase per loop; without the leftovers the
    // inline budget is larger and one size() that the original calls is expanded in the last push_back.
    int total = preloadObjs.size() + gridEntries.size();
    int i;
    for (i = 0; i < preloadObjs.size(); i++) {
        SceneNode* o = preloadObjs[i];
        unsigned int fl = o->flags;
        if ((fl & 0x10) == 0) {
            if (o->type != 2 && o->type != 5)
                o->SetBaked(1);
            if (o->type == 1)
                ((ModelObject*)o)->RebuildTriangleCache();
        }
        Vec3 p;
        X87XformT(&p.x, &o->ownBounds.center.x, o->local.m, &o->position.x);
        StageCell* cell = Cell(&p.x);
        int attached = 0;
        if ((fl & 0x20) == 0 && o->type != 2 && !cell->nodes.empty()) {
            SceneNode* f = cell->nodes.front()->node;
            Vec3 d;
            X87XformT(&d.x, &f->ownBounds.center.x, f->local.m, &f->position.x);
            d.x -= p.x;
            d.y -= p.y;
            d.z -= p.z;
            float len = d.x * d.x + d.y * d.y + d.z * d.z;
            float rr = f->ownBounds.radius + o->ownBounds.radius;
            float r2 = rr * rr;
            if (len < r2) {
                o->AttachTo(f);
                attached = 1;
            }
        }
        if (!attached) {
            StageBase* made = new StageBase(o);
            cell->refs.push_back(made);
            objectEntries.push_back(made);
        }
        loadingLabel->Draw(SpanAt(g_loadSpanGridObjects, (float)(i + 1) / (float)preloadObjs.size()));
    }
    float first = preloadObjs.size();
    for (i = 0; i < gridEntries.size(); i++) {
        gridEntries[i]->node->UpdateBounds();
        loadingLabel->Draw(SpanAt(g_loadSpanNodes, (float)(i + 1) / (float)gridEntries.size()));
    }
    for (i = 0; i < resetPointCount; i++) {
        ResetPoint* rec = &resetPoints[i];
        Cell(&rec->position.x)->resetPoints.push_back(rec);
    }
    for (i = 0; i < paceNoteCount; i++) {
        PaceNote* rec = &paceNotes[i];
        Cell(&rec->position.x)->paceNotes.push_back(rec);
    }
}


// FUNCTION: RALLYTROPHY 0x410380
// Loads the effects of every mesh holder (blockObjs, then the type-1 holders of sceneObjs).
// Holding sceneObjs[i] in a reference keeps the original's dead lea.
// History: analysis/history/unk_40c830.md
void Stage::ScanEffects()
{
    unsigned int i, j;
    MeshNode* mesh;
    for (i = 0; i < blockObjs.size(); i++) {
        mesh = blockObjs[i]->meshes.At(0);
        if (mesh) {
            for (j = 0; j < mesh->chunks.size(); j++)
                LoadEffect(mesh->chunks[j]);
        }
    }
    for (i = 0; i < sceneObjs.size(); i++) {
        SceneNode*& h = sceneObjs[i];
        if (h->type == 1) {
            mesh = ((ModelObject*)sceneObjs[i])->meshes.At(0);
            if (mesh) {
                for (j = 0; j < mesh->chunks.size(); j++)
                    LoadEffect(mesh->chunks[j]);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4104c0
// SYMBOL: _$E61

// FUNCTION: RALLYTROPHY 0x4104f0
// SYMBOL: _$E64

// FUNCTION: RALLYTROPHY 0x410580
// SYMBOL: _$E76

// FUNCTION: RALLYTROPHY 0x4105b0
// SYMBOL: _$E79

// FUNCTION: RALLYTROPHY 0x410640
// SYMBOL: _$E91

// FUNCTION: RALLYTROPHY 0x410670
// SYMBOL: _$E94

// FUNCTION: RALLYTROPHY 0x410700
// SYMBOL: _$E106
// These eleven own the eleven empty initialisers (0x5083e8..0x50843f holds exactly eleven objects). Order: with a precompiled header
// the compiler lays .bss out from the last to the first.
Vec2 g_waterfallScale1;  // 0x508438
Vec2 g_waterfallScale2;  // 0x508430
Vec2 g_waterfallSpeed1;  // 0x508428
Vec2 g_waterfallSpeed2;  // 0x508420
Vec2 g_river1Scale;  // 0x508418
Vec2 g_river1Speed;  // 0x508410
Vec2 g_river2Scale;  // 0x508408
Vec2 g_river2Speed;  // 0x508400
Vec2 g_waterScale;  // 0x5083f8
Vec2 g_waterSpeed1;  // 0x5083f0
Vec2 g_waterSpeed2;  // 0x5083e8
float g_waterAnimationRate;  // 0x5083e0

// FUNCTION: RALLYTROPHY 0x410470
// SYMBOL: _$E54

// FUNCTION: RALLYTROPHY 0x410480
// SYMBOL: _$E56

// FUNCTION: RALLYTROPHY 0x4104b0
// SYMBOL: _$E59

// FUNCTION: RALLYTROPHY 0x410500
// SYMBOL: _$E66

// FUNCTION: RALLYTROPHY 0x410530
// SYMBOL: _$E69

// FUNCTION: RALLYTROPHY 0x410540
// SYMBOL: _$E71

// FUNCTION: RALLYTROPHY 0x410570
// SYMBOL: _$E74

// FUNCTION: RALLYTROPHY 0x4105c0
// SYMBOL: _$E81

// FUNCTION: RALLYTROPHY 0x4105f0
// SYMBOL: _$E84

// FUNCTION: RALLYTROPHY 0x410600
// SYMBOL: _$E86

// FUNCTION: RALLYTROPHY 0x410630
// SYMBOL: _$E89

// FUNCTION: RALLYTROPHY 0x410680
// SYMBOL: _$E96

// FUNCTION: RALLYTROPHY 0x4106b0
// SYMBOL: _$E99

// FUNCTION: RALLYTROPHY 0x4106c0
// SYMBOL: _$E101

// FUNCTION: RALLYTROPHY 0x4106f0
// SYMBOL: _$E104

// FUNCTION: RALLYTROPHY 0x410720
// Gives a mesh of moving water its animator and effect: kinds 2 and 3 are waterfalls, 4 and 5 rivers, 6 a lake or the sea.
// The material names waterfall_1, waterfall_2 and water set the kind too.
// The name tests read the material through the mesh (`mesh->material->name`) and the local `m` is taken after them. That load
// stands in front of `kind == 2` while VC6 threads jumps (c2 0x10708fa7: only a target block whose first instruction is the compare is threaded) and is dropped later as
// a repeated load; so the arms jump to the join. Each branch stores its own animator into mesh->animator (no shared STORE label), one order of the material fields in all four
// branches (effect last, as for the lake), lakeLoaded set before the strlen.
// History: analysis/history/stage.md
void Stage::LoadEffect(MeshChunk* mesh)
{
    Stage& st = *this;
    int kind = mesh->material->effectKind;
    if (stricmp("waterfall_1", mesh->material->name.c_str()) == 0) kind = 2;
    else if (stricmp("waterfall_2", mesh->material->name.c_str()) == 0) kind = 3;
    else if (stricmp("water", mesh->material->name.c_str()) == 0) kind = 6;

    Sprite* m = mesh->material;

    if (kind == 2 || kind == 3) {
        if (st.waterfallLoaded == 0) {
            st.waterfallTex[0] = texCache.Load("data/global/effects/waterfall_1.tga", 0x40);
            st.waterfallTex[1] = texCache.Load("data/global/effects/waterfall_2.tga", 0x40);
            st.waterfallLoaded = 1;
            Config cfg;
            cfg.Define(g_waterfallKeys, 4);
            cfg.Load("data/global/effects/waterfall.ini", true, false, 0);
            { const Vec2& v = cfg.GetVector2("Fx1UVScale"); g_waterfallScale1.x = v.x; g_waterfallScale1.y = v.y; }
            { const Vec2& v = cfg.GetVector2("Fx2UVScale"); g_waterfallScale2.x = v.x; g_waterfallScale2.y = v.y; }
            { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_waterfallSpeed1.x = v.x; g_waterfallSpeed1.y = v.y; }
            { const Vec2& v = cfg.GetVector2("Fx2UVSpeed"); g_waterfallSpeed2.x = v.x; g_waterfallSpeed2.y = v.y; }
        }
        m->materialSources = 0xf;
        Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
        m->flags = 2;
        m->srcBlend = 5;
        m->destBlend = 6;
        m->alphaOp = 4;
        m->zBias = 0;
        Sprite::SetColor(m->diffuse, 0.0f, 0.0f, 0.0f, 0.5f);
        m->effect = 0xf;
        m->texture = st.waterfallTex[0];
        m->texture2 = st.waterfallTex[1];
        float sx, sy, vx, vy;
        if (kind == 2) {
            sx = g_waterfallScale1.x; sy = g_waterfallScale1.y;
            vx = g_waterfallSpeed1.x; vy = g_waterfallSpeed1.y;
        } else {
            sx = g_waterfallScale2.x; sy = g_waterfallScale2.y;
            vx = g_waterfallSpeed2.x; vy = g_waterfallSpeed2.y;
        }
        mesh->animator = new TexScroller(mesh, sx, sy, vx, vy);
    } else {
        if (kind == 4) {
            if (st.river1Loaded == 0) {
                st.river1Tex[0] = texCache.Load("data/global/effects/river1_1.tga", 0x40);
                st.river1Tex[1] = texCache.Load("data/global/effects/river1_2.tga", 0x40);
                st.river1Loaded = 1;
                Config cfg;
                cfg.Define(g_riverKeys, 2);
                cfg.Load("data/global/effects/river1.ini", true, false, 0);
                { const Vec2& v = cfg.GetVector2("Fx1UVScale"); g_river1Scale.x = v.x; g_river1Scale.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_river1Speed.x = v.x; g_river1Speed.y = v.y; }
            }
            m->materialSources = 0xf;
            Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            m->flags = 2;
            m->srcBlend = 5;
            m->destBlend = 6;
            m->alphaOp = 4;
            m->zBias = 0;
            Sprite::SetColor(m->diffuse, 0.0f, 0.0f, 0.0f, 0.5f);
            m->effect = 0xf;
            m->texture = st.river1Tex[0];
            m->texture2 = st.river1Tex[1];
            float sx, sy, vx, vy;
            sx = g_river1Scale.x; sy = g_river1Scale.y; vx = g_river1Speed.x; vy = g_river1Speed.y;
            mesh->animator = new TexScroller(mesh, sx, sy, vx, vy);
        } else if (kind == 5) {
            if (st.river2Loaded == 0) {
                st.river2Tex[0] = texCache.Load("data/global/effects/river2_1.tga", 0x40);
                st.river2Tex[1] = texCache.Load("data/global/effects/river2_2.tga", 0x40);
                st.river2Loaded = 1;
                Config cfg;
                cfg.Define(g_riverKeys, 2);
                cfg.Load("data/global/effects/river2.ini", true, false, 0);
                { const Vec2& v = cfg.GetVector2("Fx1UVScale"); g_river2Scale.x = v.x; g_river2Scale.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_river2Speed.x = v.x; g_river2Speed.y = v.y; }
            }
            m->materialSources = 0xf;
            Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            m->flags = 2;
            m->srcBlend = 5;
            m->destBlend = 6;
            m->alphaOp = 4;
            m->zBias = 0;
            Sprite::SetColor(m->diffuse, 0.0f, 0.0f, 0.0f, 0.5f);
            m->effect = 0xf;
            m->texture = st.river2Tex[0];
            m->texture2 = st.river2Tex[1];
            float sx, sy, vx, vy;
            sx = g_river2Scale.x; sy = g_river2Scale.y; vx = g_river2Speed.x; vy = g_river2Speed.y;
            mesh->animator = new TexScroller(mesh, sx, sy, vx, vy);
        } else if (kind == 6) {
            if (st.lakeLoaded == 0) {
                DEBUG_LOG("loading lake textures");
                st.lakeLoaded = 1;
                int len = strlen(g_waterLoopPath);
                Texture** slot = st.lakeFrames;
                for (int i = 0; i < 0x20; i++) {
                    int lo = i % 10;
                    g_waterLoopPath[len - 6] = (char)(i / 10) + '0';
                    g_waterLoopPath[len - 5] = (char)lo + '0';
                    slot[i] = texCache.Load(g_waterLoopPath, 0x40);
                }
                st.lakeTex = st.lakeFrames[0];
                Config cfg;
                cfg.Define(g_lakeKeys, 4);
                cfg.Load("data/global/effects/lake.ini", true, false, 0);
                { const Vec2& v = cfg.GetVector2("FxUVScale"); g_waterScale.x = v.x; g_waterScale.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_waterSpeed1.x = v.x; g_waterSpeed1.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx2UVSpeed"); g_waterSpeed2.x = v.x; g_waterSpeed2.y = v.y; }
                g_waterAnimationRate = cfg.GetFloat("FxAnimSpeed");
            }
            m->materialSources = 0xf;
            Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            m->flags = 2;
            m->srcBlend = 5;
            m->destBlend = 6;
            m->alphaOp = 4;
            m->zBias = 0;
            Sprite::SetColor(m->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
            m->effect = 0x18;
            m->texture2 = st.lakeTex;
            mesh->animator = new WaterAnimator(mesh, this, g_waterAnimationRate,
                                          (Vec2*)&g_waterScale, (Vec2*)&g_waterSpeed1, (Vec2*)&g_waterSpeed2);
        }
    }
}


// FUNCTION: RALLYTROPHY 0x410f70
// Adds the nodes of the cell's lists and the bodies of all signs to `out`.
// History: analysis/history/unk_40c830.md
void Stage::CollectRoots(StageCell* cell, DrawContext* out)
{
    cell->lists.Collect(out);
    for (unsigned int i = 0; i < signs.size(); i++) {
        CarBody* handle = signs[i]->body;
        if (handle != 0)
            out->roots.Add(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x411080
// The grid cell under pos.
StageCell* Stage::Cell(float* pos)
{
    int x, z;
    CellCoords(pos, &x, &z);
    return gridCells + z * gridCols + x;
}



// FUNCTION: RALLYTROPHY 0x4110c0
// Column and row of the grid cell under pos, clamped to the grid.
void Stage::CellCoords(float* pos, int* x, int* z)
{
    int cx = FloatToInt((pos[0] - gridMin.x) / cellSize.x - 0.5f);
    int cz = FloatToInt((pos[2] - gridMin.z) / cellSize.z - 0.5f);
    if (cx < 0)
        cx = 0;
    else if (cx >= gridCols)
        cx = gridCols - 1;
    if (cz < 0)
        cz = 0;
    else if (cz >= gridRows)
        cz = gridRows - 1;
    *x = cx;
    *z = cz;
}


// A sprite colour with alpha stored first. All other colours go through Sprite::SetColor (r, g, b, a).
// fakematch: 2026-12-23 (iteration 330): one use (the skid colour). The order alpha, r, g, b is the original's there.
static __forceinline void SetTint(float* c, float r, float g, float b, float a) { c[3] = a; c[0] = r; c[1] = g; c[2] = b; }


// FUNCTION: RALLYTROPHY 0x414550
// SYMBOL: ?replace@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PAD0PBD1@Z
// string::replace(iterator, iterator, const char*, const char*), the instance Stage::InitEnvironment (above) calls.

// Empty or one-line members the linker folded with an identical function of another class.

// FUNCTION: RALLYTROPHY 0x4144e0
// SYMBOL: ?DeleteNode@?$List@PAVSprite@@@@QAEXPAUNode@1@@Z

// From here on also the same object of the original (no ctype guard between them).

// Race scene small methods (0x411170-0x411520).
#pragma intrinsic(memcpy)


// FUNCTION: RALLYTROPHY 0x411170
void Stage::CollectVisible(Camera* view, DrawContext* context)
{
    CollectRoots(Cell(&view->position.x), context);
    if (animalActive != 0)
        context->roots.Add(animalMesh->owner);
    if (trackRecording != 0)
        AddPoint();
}
// FUNCTION: RALLYTROPHY 0x411260
// Puts every sign back to its place and resets the animal.
// History: analysis/history/unk_411170.md
void Stage::ResetSignsAndAnimal()
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->Reset();
    ResetAnimal();
}

// FUNCTION: RALLYTROPHY 0x4112a0
// History: analysis/history/unk_411170.md
void Stage::SetRace(RaceMode* race)
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->SetRace(race, this);
}

// FUNCTION: RALLYTROPHY 0x4112e0
// One step of `a` ms for every sign.
// History: analysis/history/unk_411170.md
void Stage::StepSigns(int a)
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->Step(a);
}

// FUNCTION: RALLYTROPHY 0x411320
// a is the RenderDevice* passed as an int.
void Stage::ReloadModels(int a)
{
    modelCache.Upload((RenderDevice*)a);
    texCache.Upload((RenderDevice*)a);
}

// FUNCTION: RALLYTROPHY 0x411350
void Stage::RenderSky(RenderDevice* device, Camera* view)
{
    skyObject->position.x = view->position.x;
    skyObject->position.y = view->position.y;
    skyObject->position.z = view->position.z;
    float saved = view->farPlane;
    view->farPlane = 3000.0f;
    device->SetPerspective(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    SceneNode* obj = skyObject;
    device->SetRenderState(RS_DEPTH_WRITE, 0);
    device->SetDepthFunc(DEPTH_ALWAYS);
    obj->UpdateWorldTransforms(0);
    obj->Render(device, view);
    if (sky != 0)
        sky->Render(device, view);
    device->Flush(3);
    view->farPlane = saved;
    device->SetPerspective(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    device->SetRenderState(RS_DEPTH_WRITE, 1);
    device->SetDepthFunc(DEPTH_LESS_EQUAL);
}

// FUNCTION: RALLYTROPHY 0x411460
void Stage::UpdateWeather(RenderDevice* device, Camera* view, DrawContext* context, float dt)
{
    if (weatherEffect != 0)
        weatherEffect->Update(device, view, (int)context, (int)this, dt);
}

// FUNCTION: RALLYTROPHY 0x411490
void Stage::UpdateSky(RenderDevice* device, Camera* view, DrawContext* context, float dt)
{
    if (sky != 0)
        sky->Update(device, view, context, dt);
}

// FUNCTION: RALLYTROPHY 0x4114c0
// History: analysis/history/unk_411170.md
void Stage::CollectNearSphere(TriCollector* out, SceneSphere* sphere)
{
    NearbyLists& lists = Cell(&sphere->center.x)->lists;
    for (int i = 0; i < (int)lists.colModels.size(); i++) {
        ColHolder* holder = (ColHolder*)lists.colModels[i];
        if (sphere->Contains(holder->box.center, holder->box.radius)) {
            ColModel* mesh = holder->model;
            out->Gather(mesh);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x411520
// History: analysis/history/unk_411170.md
void Stage::CollectInSphere(TriCollector* out, SceneSphere* sph)
{
    NearbyLists& lists = Cell(&sph->center.x)->lists;
    for (int i = 0; i < (int)lists.colModels.size(); i++) {
        ColHolder* holder = (ColHolder*)lists.colModels[i];
        Vec3 d;
        d = sph->center;
        d -= holder->box.center;
        float dist2 = d.x * d.x + d.z * d.z;
        float r = sph->radius;
        r += holder->box.radius;
        if (dist2 <= r * r) {
            ColModel* mesh = holder->model;
            out->Gather(mesh);
        }
    }
}

// Stage config parser (0x411600): reads the stage ini into the Stage object, then data/stagetimes<N>.ini.

enum { STAGE_INI_KEY_COUNT = 0x11d, STAGE_TIMES_KEY_COUNT = 0x1a,   // entries of the two tables
       SPLIT_KEY_DIGIT = 8, FTC_SPLIT_KEY_DIGIT = 11 };              // place of the digit in "CPUSplit0" and "CPUFTCSplit0"
extern ConfigKey g_stageIniKeys[];     // 0x11d keys [0x4f3198]
extern ConfigKey g_stageTimesKeys[];     // 0x1a keys [0x4f3a80]
extern char g_cpuSplitKey[];          // "CPUSplit0": the digit at [8] is patched in the loop [0x4f3bd8]
extern char g_cpuFtcSplitKey[];          // "CPUFTCSplit0": digit at [11] [0x4f3bc8]

// Stores four floats into a colour.
// fakematch: 2026-12-25 (iteration 363, untagged until now): the helper is ours and used by LoadConfig only; four plain stores give 82 differing bytes, plain inline 1242.
static __forceinline void Set4(float* d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }

// Road surfaces, by the letter and digit of their keys in the stage ini.
enum StageSurface {
    SURFACE_R0, SURFACE_R1, SURFACE_R2, SURFACE_R3, SURFACE_R4,
    SURFACE_T0, SURFACE_T1, SURFACE_T2, SURFACE_T3, SURFACE_T4, SURFACE_T5, SURFACE_T6, SURFACE_T7, SURFACE_T8, SURFACE_T9,
    SURFACE_S0, SURFACE_S1, SURFACE_S2, SURFACE_S3, SURFACE_S4,
    SURFACE_COUNT
};
// FUNCTION: RALLYTROPHY 0x411600
// Reads the stage ini and data/stagetimes<N>.ini. Colours are scaled by 1/255 (not those of fog and splashes), split times from seconds to ms
// (the comment times stay in seconds); time trial and network games take the
// times of the intermediate level. The split times are indexed off this, buf is char[8], v is declared once per branch.
// Symbol-count tie: c2 keeps the constant webs (here nearly all of them string literals) in 64 buckets keyed by symbol number
// mod 64 (0x10727f41), and the bucket order decides which of t.n / t.p of each appended string gets its register first. The original
// sits on a tie: p first in "data/stagetimes" and buf but n first in ".ini". Three equal expansions with different results mean the
//    original sat on the same tie, so no spelling of the append can fix it: a form with a fixed order would treat all three alike.
// So any change of the number of symbols in front can bring it back; this body is exact at first-literal residues 24, 35 and 40.
// History: analysis/history/unk_411170.md
// All six gap products are the plain `v.x * gap * 1000.0f`. Which operand is loaded first follows from the inline budget: the
// function has 7437 nodes with the plain products and needs 7455 to 7582.
// fakematch: 2026-12-25 (iteration 357): the braced case and if blocks and the loop variable per loop were chosen because they supply those nodes
// (`time *= gap` did before); the trace shows that nodes are missing, not that they come from here.
void Stage::LoadConfig(const char* path)
{
    Vec3 fog;
    Config cfg;
    cfg.Define(g_stageIniKeys, STAGE_INI_KEY_COUNT);
    cfg.Load(path, true, false, 0);
    const Vec2& animalSpeed = cfg.GetVector2("AnimalSpeed");
    scene.animalSpeed[0] = animalSpeed.x;
    scene.animalSpeed[1] = animalSpeed.y;
    scene.animalAnimationSpeed = cfg.GetFloat("AnimalAnimationSpeed");
    scene.animalActivateDistance = cfg.GetFloat("AnimalActivateDistance");
    scene.animalScareDistance = cfg.GetFloat("AnimalScareDistance");
    scene.animalPropability = cfg.GetFloat("AnimalPropability");
    scene.weatherEffect = cfg.GetInt("WeatherEffect");
    scene.fogMode = cfg.GetInt("FogMode");
    const Vec2& fogRange = cfg.GetVector2("FogRange");
    scene.fog.x = fogRange.x;
    scene.fog.y = fogRange.y;
    scene.fog.z = cfg.GetFloat("FogDensity");
    fog = cfg.GetVector3("FogColor");
    scene.fogColor.a = 0;
    scene.fogColor.r = (char)FloatToInt(fog.x);
    scene.fogColor.g = (char)FloatToInt(fog.y);
    scene.fogColor.b = (char)FloatToInt(fog.z);
    scene.driveLightIntensity = cfg.GetFloat("DriveLightIntensity");
    scene.skidMarkColor = cfg.GetVector3("SkidMarkColor");
    scene.skidMarkColor *= 0.003921569f;
    scene.ambientColor = cfg.GetVector3("AmbientColor");
    scene.ambientColor *= 0.003921569f;
    scene.meshTint = cfg.GetVector3("SunColorStatic");
    scene.lightColor = cfg.GetVector3("SunColorDynamic");
    scene.meshTint *= 0.003921569f;
    scene.lightColor *= 0.003921569f;
    const Vec2& shadowRange = cfg.GetVector2("ShadowRange");
    scene.shadowRange.x = shadowRange.x;
    scene.shadowRange.y = shadowRange.y;
    const Vec2& shadowScale = cfg.GetVector2("ShadowScale");
    scene.shadowScale.x = shadowScale.x;
    scene.shadowScale.y = shadowScale.y;
    ConfigVector4 col;
    col = cfg.GetVector4("ParticleColor");
    Set4(scene.particleColor.v, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    col = cfg.GetVector4("InteriorWindowColor");
    Set4(scene.interiorWindowColor.v, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    scene.lensFlare = cfg.GetInt("LensFlare");
    scene.lensFlareSettings = cfg.GetString("LensFlareSettings");
    scene.flareAlphaScale = cfg.GetFloat("FlareAlphaScale");
    splashColor[0] = cfg.GetVector4("SplashColor1");
    splashColor[1] = cfg.GetVector4("SplashColor2");
    splashColor[2] = cfg.GetVector4("SplashColor3");
    splashColor[3] = cfg.GetVector4("SplashColor4");
    splashRate[0] = cfg.GetFloat("SplashRate1");
    splashRate[1] = cfg.GetFloat("SplashRate2");
    splashRate[2] = cfg.GetFloat("SplashRate3");
    splashRate[3] = cfg.GetFloat("SplashRate4");
    scene.dynamics[SURFACE_R0] = cfg.GetInt("R0Dynamics");
    scene.dynamics[SURFACE_R1] = cfg.GetInt("R1Dynamics");
    scene.dynamics[SURFACE_R2] = cfg.GetInt("R2Dynamics");
    scene.dynamics[SURFACE_R3] = cfg.GetInt("R3Dynamics");
    scene.dynamics[SURFACE_R4] = cfg.GetInt("R4Dynamics");
    scene.dynamics[SURFACE_T0] = cfg.GetInt("T0Dynamics");
    scene.dynamics[SURFACE_T1] = cfg.GetInt("T1Dynamics");
    scene.dynamics[SURFACE_T2] = cfg.GetInt("T2Dynamics");
    scene.dynamics[SURFACE_T3] = cfg.GetInt("T3Dynamics");
    scene.dynamics[SURFACE_T4] = cfg.GetInt("T4Dynamics");
    scene.dynamics[SURFACE_T5] = cfg.GetInt("T5Dynamics");
    scene.dynamics[SURFACE_T6] = cfg.GetInt("T6Dynamics");
    scene.dynamics[SURFACE_T7] = cfg.GetInt("T7Dynamics");
    scene.dynamics[SURFACE_T8] = cfg.GetInt("T8Dynamics");
    scene.dynamics[SURFACE_T9] = cfg.GetInt("T9Dynamics");
    scene.dynamics[SURFACE_S0] = cfg.GetInt("S0Dynamics");
    scene.dynamics[SURFACE_S1] = cfg.GetInt("S1Dynamics");
    scene.dynamics[SURFACE_S2] = cfg.GetInt("S2Dynamics");
    scene.dynamics[SURFACE_S3] = cfg.GetInt("S3Dynamics");
    scene.dynamics[SURFACE_S4] = cfg.GetInt("S4Dynamics");
    scene.elasticity[SURFACE_R0] = cfg.GetFloat("R0Elasticity");
    scene.elasticity[SURFACE_R1] = cfg.GetFloat("R1Elasticity");
    scene.elasticity[SURFACE_R2] = cfg.GetFloat("R2Elasticity");
    scene.elasticity[SURFACE_R3] = cfg.GetFloat("R3Elasticity");
    scene.elasticity[SURFACE_R4] = cfg.GetFloat("R4Elasticity");
    scene.elasticity[SURFACE_T0] = cfg.GetFloat("T0Elasticity");
    scene.elasticity[SURFACE_T1] = cfg.GetFloat("T1Elasticity");
    scene.elasticity[SURFACE_T2] = cfg.GetFloat("T2Elasticity");
    scene.elasticity[SURFACE_T3] = cfg.GetFloat("T3Elasticity");
    scene.elasticity[SURFACE_T4] = cfg.GetFloat("T4Elasticity");
    scene.elasticity[SURFACE_T5] = cfg.GetFloat("T5Elasticity");
    scene.elasticity[SURFACE_T6] = cfg.GetFloat("T6Elasticity");
    scene.elasticity[SURFACE_T7] = cfg.GetFloat("T7Elasticity");
    scene.elasticity[SURFACE_T8] = cfg.GetFloat("T8Elasticity");
    scene.elasticity[SURFACE_T9] = cfg.GetFloat("T9Elasticity");
    scene.elasticity[SURFACE_S0] = cfg.GetFloat("S0Elasticity");
    scene.elasticity[SURFACE_S1] = cfg.GetFloat("S1Elasticity");
    scene.elasticity[SURFACE_S2] = cfg.GetFloat("S2Elasticity");
    scene.elasticity[SURFACE_S3] = cfg.GetFloat("S3Elasticity");
    scene.elasticity[SURFACE_S4] = cfg.GetFloat("S4Elasticity");
    bodyFriction[SURFACE_R0] = cfg.GetFloat("R0BodyFriction");
    bodyFriction[SURFACE_R1] = cfg.GetFloat("R1BodyFriction");
    bodyFriction[SURFACE_R2] = cfg.GetFloat("R2BodyFriction");
    bodyFriction[SURFACE_R3] = cfg.GetFloat("R3BodyFriction");
    bodyFriction[SURFACE_R4] = cfg.GetFloat("R4BodyFriction");
    bodyFriction[SURFACE_T0] = cfg.GetFloat("T0BodyFriction");
    bodyFriction[SURFACE_T1] = cfg.GetFloat("T1BodyFriction");
    bodyFriction[SURFACE_T2] = cfg.GetFloat("T2BodyFriction");
    bodyFriction[SURFACE_T3] = cfg.GetFloat("T3BodyFriction");
    bodyFriction[SURFACE_T4] = cfg.GetFloat("T4BodyFriction");
    bodyFriction[SURFACE_T5] = cfg.GetFloat("T5BodyFriction");
    bodyFriction[SURFACE_T6] = cfg.GetFloat("T6BodyFriction");
    bodyFriction[SURFACE_T7] = cfg.GetFloat("T7BodyFriction");
    bodyFriction[SURFACE_T8] = cfg.GetFloat("T8BodyFriction");
    bodyFriction[SURFACE_T9] = cfg.GetFloat("T9BodyFriction");
    bodyFriction[SURFACE_S0] = cfg.GetFloat("S0BodyFriction");
    bodyFriction[SURFACE_S1] = cfg.GetFloat("S1BodyFriction");
    bodyFriction[SURFACE_S2] = cfg.GetFloat("S2BodyFriction");
    bodyFriction[SURFACE_S3] = cfg.GetFloat("S3BodyFriction");
    bodyFriction[SURFACE_S4] = cfg.GetFloat("S4BodyFriction");
    roughness[SURFACE_R0] = cfg.GetFloat("R0Roughness");
    roughness[SURFACE_R1] = cfg.GetFloat("R1Roughness");
    roughness[SURFACE_R2] = cfg.GetFloat("R2Roughness");
    roughness[SURFACE_R3] = cfg.GetFloat("R3Roughness");
    roughness[SURFACE_R4] = cfg.GetFloat("R4Roughness");
    roughness[SURFACE_T0] = cfg.GetFloat("T0Roughness");
    roughness[SURFACE_T1] = cfg.GetFloat("T1Roughness");
    roughness[SURFACE_T2] = cfg.GetFloat("T2Roughness");
    roughness[SURFACE_T3] = cfg.GetFloat("T3Roughness");
    roughness[SURFACE_T4] = cfg.GetFloat("T4Roughness");
    roughness[SURFACE_T5] = cfg.GetFloat("T5Roughness");
    roughness[SURFACE_T6] = cfg.GetFloat("T6Roughness");
    roughness[SURFACE_T7] = cfg.GetFloat("T7Roughness");
    roughness[SURFACE_T8] = cfg.GetFloat("T8Roughness");
    roughness[SURFACE_T9] = cfg.GetFloat("T9Roughness");
    roughness[SURFACE_S0] = cfg.GetFloat("S0Roughness");
    roughness[SURFACE_S1] = cfg.GetFloat("S1Roughness");
    roughness[SURFACE_S2] = cfg.GetFloat("S2Roughness");
    roughness[SURFACE_S3] = cfg.GetFloat("S3Roughness");
    roughness[SURFACE_S4] = cfg.GetFloat("S4Roughness");
    sparks[SURFACE_R0] = cfg.GetInt("R0Sparks");
    sparks[SURFACE_R1] = cfg.GetInt("R1Sparks");
    sparks[SURFACE_R2] = cfg.GetInt("R2Sparks");
    sparks[SURFACE_R3] = cfg.GetInt("R3Sparks");
    sparks[SURFACE_R4] = cfg.GetInt("R4Sparks");
    sparks[SURFACE_T0] = cfg.GetInt("T0Sparks");
    sparks[SURFACE_T1] = cfg.GetInt("T1Sparks");
    sparks[SURFACE_T2] = cfg.GetInt("T2Sparks");
    sparks[SURFACE_T3] = cfg.GetInt("T3Sparks");
    sparks[SURFACE_T4] = cfg.GetInt("T4Sparks");
    sparks[SURFACE_T5] = cfg.GetInt("T5Sparks");
    sparks[SURFACE_T6] = cfg.GetInt("T6Sparks");
    sparks[SURFACE_T7] = cfg.GetInt("T7Sparks");
    sparks[SURFACE_T8] = cfg.GetInt("T8Sparks");
    sparks[SURFACE_T9] = cfg.GetInt("T9Sparks");
    sparks[SURFACE_S0] = cfg.GetInt("S0Sparks");
    sparks[SURFACE_S1] = cfg.GetInt("S1Sparks");
    sparks[SURFACE_S2] = cfg.GetInt("S2Sparks");
    sparks[SURFACE_S3] = cfg.GetInt("S3Sparks");
    sparks[SURFACE_S4] = cfg.GetInt("S4Sparks");
    splash[SURFACE_R0] = cfg.GetInt("R0Splash");
    splash[SURFACE_R1] = cfg.GetInt("R1Splash");
    splash[SURFACE_R2] = cfg.GetInt("R2Splash");
    splash[SURFACE_R3] = cfg.GetInt("R3Splash");
    splash[SURFACE_R4] = cfg.GetInt("R4Splash");
    splash[SURFACE_T0] = cfg.GetInt("T0Splash");
    splash[SURFACE_T1] = cfg.GetInt("T1Splash");
    splash[SURFACE_T2] = cfg.GetInt("T2Splash");
    splash[SURFACE_T3] = cfg.GetInt("T3Splash");
    splash[SURFACE_T4] = cfg.GetInt("T4Splash");
    splash[SURFACE_T5] = cfg.GetInt("T5Splash");
    splash[SURFACE_T6] = cfg.GetInt("T6Splash");
    splash[SURFACE_T7] = cfg.GetInt("T7Splash");
    splash[SURFACE_T8] = cfg.GetInt("T8Splash");
    splash[SURFACE_T9] = cfg.GetInt("T9Splash");
    splash[SURFACE_S0] = cfg.GetInt("S0Splash");
    splash[SURFACE_S1] = cfg.GetInt("S1Splash");
    splash[SURFACE_S2] = cfg.GetInt("S2Splash");
    splash[SURFACE_S3] = cfg.GetInt("S3Splash");
    splash[SURFACE_S4] = cfg.GetInt("S4Splash");
    skidmark[SURFACE_R0] = cfg.GetInt("R0Skidmark");
    skidmark[SURFACE_R1] = cfg.GetInt("R1Skidmark");
    skidmark[SURFACE_R2] = cfg.GetInt("R2Skidmark");
    skidmark[SURFACE_R3] = cfg.GetInt("R3Skidmark");
    skidmark[SURFACE_R4] = cfg.GetInt("R4Skidmark");
    skidmark[SURFACE_T0] = cfg.GetInt("T0Skidmark");
    skidmark[SURFACE_T1] = cfg.GetInt("T1Skidmark");
    skidmark[SURFACE_T2] = cfg.GetInt("T2Skidmark");
    skidmark[SURFACE_T3] = cfg.GetInt("T3Skidmark");
    skidmark[SURFACE_T4] = cfg.GetInt("T4Skidmark");
    skidmark[SURFACE_T5] = cfg.GetInt("T5Skidmark");
    skidmark[SURFACE_T6] = cfg.GetInt("T6Skidmark");
    skidmark[SURFACE_T7] = cfg.GetInt("T7Skidmark");
    skidmark[SURFACE_T8] = cfg.GetInt("T8Skidmark");
    skidmark[SURFACE_T9] = cfg.GetInt("T9Skidmark");
    skidmark[SURFACE_S0] = cfg.GetInt("S0Skidmark");
    skidmark[SURFACE_S1] = cfg.GetInt("S1Skidmark");
    skidmark[SURFACE_S2] = cfg.GetInt("S2Skidmark");
    skidmark[SURFACE_S3] = cfg.GetInt("S3Skidmark");
    skidmark[SURFACE_S4] = cfg.GetInt("S4Skidmark");
    effect1[SURFACE_R0] = cfg.GetInt("R0Effect1");
    effect1[SURFACE_R1] = cfg.GetInt("R1Effect1");
    effect1[SURFACE_R2] = cfg.GetInt("R2Effect1");
    effect1[SURFACE_R3] = cfg.GetInt("R3Effect1");
    effect1[SURFACE_R4] = cfg.GetInt("R4Effect1");
    effect1[SURFACE_T0] = cfg.GetInt("T0Effect1");
    effect1[SURFACE_T1] = cfg.GetInt("T1Effect1");
    effect1[SURFACE_T2] = cfg.GetInt("T2Effect1");
    effect1[SURFACE_T3] = cfg.GetInt("T3Effect1");
    effect1[SURFACE_T4] = cfg.GetInt("T4Effect1");
    effect1[SURFACE_T5] = cfg.GetInt("T5Effect1");
    effect1[SURFACE_T6] = cfg.GetInt("T6Effect1");
    effect1[SURFACE_T7] = cfg.GetInt("T7Effect1");
    effect1[SURFACE_T8] = cfg.GetInt("T8Effect1");
    effect1[SURFACE_T9] = cfg.GetInt("T9Effect1");
    effect1[SURFACE_S0] = cfg.GetInt("S0Effect1");
    effect1[SURFACE_S1] = cfg.GetInt("S1Effect1");
    effect1[SURFACE_S2] = cfg.GetInt("S2Effect1");
    effect1[SURFACE_S3] = cfg.GetInt("S3Effect1");
    effect1[SURFACE_S4] = cfg.GetInt("S4Effect1");
    effect2[SURFACE_R0] = cfg.GetInt("R0Effect2");
    effect2[SURFACE_R1] = cfg.GetInt("R1Effect2");
    effect2[SURFACE_R2] = cfg.GetInt("R2Effect2");
    effect2[SURFACE_R3] = cfg.GetInt("R3Effect2");
    effect2[SURFACE_R4] = cfg.GetInt("R4Effect2");
    effect2[SURFACE_T0] = cfg.GetInt("T0Effect2");
    effect2[SURFACE_T1] = cfg.GetInt("T1Effect2");
    effect2[SURFACE_T2] = cfg.GetInt("T2Effect2");
    effect2[SURFACE_T3] = cfg.GetInt("T3Effect2");
    effect2[SURFACE_T4] = cfg.GetInt("T4Effect2");
    effect2[SURFACE_T5] = cfg.GetInt("T5Effect2");
    effect2[SURFACE_T6] = cfg.GetInt("T6Effect2");
    effect2[SURFACE_T7] = cfg.GetInt("T7Effect2");
    effect2[SURFACE_T8] = cfg.GetInt("T8Effect2");
    effect2[SURFACE_T9] = cfg.GetInt("T9Effect2");
    effect2[SURFACE_S0] = cfg.GetInt("S0Effect2");
    effect2[SURFACE_S1] = cfg.GetInt("S1Effect2");
    effect2[SURFACE_S2] = cfg.GetInt("S2Effect2");
    effect2[SURFACE_S3] = cfg.GetInt("S3Effect2");
    effect2[SURFACE_S4] = cfg.GetInt("S4Effect2");
    reset[SURFACE_R0] = cfg.GetInt("R0Reset");
    reset[SURFACE_R1] = cfg.GetInt("R1Reset");
    reset[SURFACE_R2] = cfg.GetInt("R2Reset");
    reset[SURFACE_R3] = cfg.GetInt("R3Reset");
    reset[SURFACE_R4] = cfg.GetInt("R4Reset");
    reset[SURFACE_T0] = cfg.GetInt("T0Reset");
    reset[SURFACE_T1] = cfg.GetInt("T1Reset");
    reset[SURFACE_T2] = cfg.GetInt("T2Reset");
    reset[SURFACE_T3] = cfg.GetInt("T3Reset");
    reset[SURFACE_T4] = cfg.GetInt("T4Reset");
    reset[SURFACE_T5] = cfg.GetInt("T5Reset");
    reset[SURFACE_T6] = cfg.GetInt("T6Reset");
    reset[SURFACE_T7] = cfg.GetInt("T7Reset");
    reset[SURFACE_T8] = cfg.GetInt("T8Reset");
    reset[SURFACE_T9] = cfg.GetInt("T9Reset");
    reset[SURFACE_S0] = cfg.GetInt("S0Reset");
    reset[SURFACE_S1] = cfg.GetInt("S1Reset");
    reset[SURFACE_S2] = cfg.GetInt("S2Reset");
    reset[SURFACE_S3] = cfg.GetInt("S3Reset");
    reset[SURFACE_S4] = cfg.GetInt("S4Reset");
    CopyVector(forceRange[SURFACE_R0], cfg.GetVector2("R0ForceRange"));
    CopyVector(forceRange[SURFACE_R1], cfg.GetVector2("R1ForceRange"));
    CopyVector(forceRange[SURFACE_R2], cfg.GetVector2("R2ForceRange"));
    CopyVector(forceRange[SURFACE_R3], cfg.GetVector2("R3ForceRange"));
    CopyVector(forceRange[SURFACE_R4], cfg.GetVector2("R4ForceRange"));
    CopyVector(forceRange[SURFACE_T0], cfg.GetVector2("T0ForceRange"));
    CopyVector(forceRange[SURFACE_T1], cfg.GetVector2("T1ForceRange"));
    CopyVector(forceRange[SURFACE_T2], cfg.GetVector2("T2ForceRange"));
    CopyVector(forceRange[SURFACE_T3], cfg.GetVector2("T3ForceRange"));
    CopyVector(forceRange[SURFACE_T4], cfg.GetVector2("T4ForceRange"));
    CopyVector(forceRange[SURFACE_T5], cfg.GetVector2("T5ForceRange"));
    CopyVector(forceRange[SURFACE_T6], cfg.GetVector2("T6ForceRange"));
    CopyVector(forceRange[SURFACE_T7], cfg.GetVector2("T7ForceRange"));
    CopyVector(forceRange[SURFACE_T8], cfg.GetVector2("T8ForceRange"));
    CopyVector(forceRange[SURFACE_T9], cfg.GetVector2("T9ForceRange"));
    CopyVector(forceRange[SURFACE_S0], cfg.GetVector2("S0ForceRange"));
    CopyVector(forceRange[SURFACE_S1], cfg.GetVector2("S1ForceRange"));
    CopyVector(forceRange[SURFACE_S2], cfg.GetVector2("S2ForceRange"));
    CopyVector(forceRange[SURFACE_S3], cfg.GetVector2("S3ForceRange"));
    CopyVector(forceRange[SURFACE_S4], cfg.GetVector2("S4ForceRange"));
    surfaceSounds[SURFACE_R0] = cfg.GetString("R0Sound");
    surfaceSounds[SURFACE_R1] = cfg.GetString("R1Sound");
    surfaceSounds[SURFACE_R2] = cfg.GetString("R2Sound");
    surfaceSounds[SURFACE_R3] = cfg.GetString("R3Sound");
    surfaceSounds[SURFACE_R4] = cfg.GetString("R4Sound");
    surfaceSounds[SURFACE_T0] = cfg.GetString("T0Sound");
    surfaceSounds[SURFACE_T1] = cfg.GetString("T1Sound");
    surfaceSounds[SURFACE_T2] = cfg.GetString("T2Sound");
    surfaceSounds[SURFACE_T3] = cfg.GetString("T3Sound");
    surfaceSounds[SURFACE_T4] = cfg.GetString("T4Sound");
    surfaceSounds[SURFACE_T5] = cfg.GetString("T5Sound");
    surfaceSounds[SURFACE_T6] = cfg.GetString("T6Sound");
    surfaceSounds[SURFACE_T7] = cfg.GetString("T7Sound");
    surfaceSounds[SURFACE_T8] = cfg.GetString("T8Sound");
    surfaceSounds[SURFACE_T9] = cfg.GetString("T9Sound");
    cfg.Close();
    char buf[8];
    itoa(stageNumber, buf, 10);
    std::string timesPath(name);
    timesPath += "data/stagetimes";
    timesPath += buf;
    timesPath += ".ini";
    cfg.Define(g_stageTimesKeys, STAGE_TIMES_KEY_COUNT);
    cfg.Load(timesPath.c_str(), true, false, 0);
    int level = g_options.difficulty;
    if (g_race.gameMode == MODE_TIME_TRIAL || g_race.networkGame != 0) {
        level = DIFFICULTY_INTERMEDIATE;
    }
    if (g_race.ftcRace) {
        switch (level) {
        case DIFFICULTY_NOVICE: commentTimes = cfg.GetVector3("CommentTimesFTCNovice"); break;
        case DIFFICULTY_EXPERT: commentTimes = cfg.GetVector3("CommentTimesFTCExpert"); break;
        default: commentTimes = cfg.GetVector3("CommentTimesFTCIntermediate"); break;
        }
        Vec3 v;
        for (int i = 0; i < 10; i++) {
            g_cpuFtcSplitKey[FTC_SPLIT_KEY_DIGIT] = (char)(i + '0');
            // The patched name itself (0x4f3bc8, below 0x4f3bd8): a literal "CPUFTCSplit0" / "CPUSplit0" here would read split 0 ten
            // times in the linked program; match.py and reloccheck.py cannot see it, the text is the same.
            v = cfg.GetVector3(g_cpuFtcSplitKey);
            switch (level) {
            case DIFFICULTY_NOVICE: {
                aiBaseTimes[i] = FloatToInt(v.x * 1000.0f);
                aiTimeSpread[i] = FloatToInt(v.x * g_cpuGapsNovice * 1000.0f);
                break;
            }
            case DIFFICULTY_EXPERT: {
                aiBaseTimes[i] = FloatToInt(v.z * 1000.0f);
                aiTimeSpread[i] = FloatToInt(v.z * g_cpuGapsExpert * 1000.0f);
                break;
            }
            default: {
                aiBaseTimes[i] = FloatToInt(v.y * 1000.0f);
                aiTimeSpread[i] = FloatToInt(v.y * g_cpuGapsIntermediate * 1000.0f);
                break;
            }
            }
        }
    } else {
        switch (level) {
        case DIFFICULTY_NOVICE: commentTimes = cfg.GetVector3("CommentTimesNovice"); break;
        case DIFFICULTY_EXPERT: commentTimes = cfg.GetVector3("CommentTimesExpert"); break;
        default: commentTimes = cfg.GetVector3("CommentTimesIntermediate"); break;
        }
        Vec3 v;
        for (int i = 0; i < 10; i++) {
            g_cpuSplitKey[SPLIT_KEY_DIGIT] = (char)(i + '0');
            v = cfg.GetVector3(g_cpuSplitKey);
            switch (level) {
            case DIFFICULTY_NOVICE: {
                aiBaseTimes[i] = FloatToInt(v.x * 1000.0f);
                aiTimeSpread[i] = FloatToInt(v.x * g_cpuGapsNovice * 1000.0f);
                break;
            }
            case DIFFICULTY_EXPERT: {
                aiBaseTimes[i] = FloatToInt(v.z * 1000.0f);
                aiTimeSpread[i] = FloatToInt(v.z * g_cpuGapsExpert * 1000.0f);
                break;
            }
            default: {
                aiBaseTimes[i] = FloatToInt(v.y * 1000.0f);
                aiTimeSpread[i] = FloatToInt(v.y * g_cpuGapsIntermediate * 1000.0f);
                break;
            }
            }
        }
    }
    cfg.Close();
}

// The digits of the ring keys. 0x4e13b8 lies in .rdata among this file's float constants, while the string literals (also the other files' "0123456789") lie in .data.
static const char kDigits[] = "0123456789";

// FUNCTION: RALLYTROPHY 0x4137c0
// Loads what surrounds the track: the sun with its lens flare, the weather effect, the skid mark, car environment and particle textures,
// and sets up the two sprites of the city lights.
// What makes it match: the local `cache` of the flare block. It changes the order in which registers are given out, down to those of 0xb and 1 in the last two sprites.
// Inline budget: 1893 to 1925 nodes give the calls of 1.01. The 1.00 build passes two arguments fewer to Config::Load (4 nodes) and has two more calls, so it allows 1896 at most. The body has 1895.
// History: analysis/history/stage.md
void Stage::InitEnvironment(const std::string& dir)
{
    if (scene.lensFlare) {
        char mapKey[10] = "Ring00Map";
        char sizeKey[20] = "Ring00SizeSharpness";
        char locKey[18] = "Ring00ScaleLocRot";
        std::string path;
        path = "data/global/flares/" + scene.lensFlareSettings;
        Config config;
        config.Define(FlareKeys, 0x33);
        if (!config.Load(path.c_str(), true, false, 0)) {
            throw std::runtime_error(std::string("Invalid storage file: ") + path.c_str());
        }
        this->sky = new Sky;
        this->sky->direction = sunPosition;
        // fakematch: 2027-01-01: the local was found by its effect on the registers; the 1.00 build is exact with it too, but nothing else shows that it was there.
        TextureCacheState* cache = &texCache;
        int rings = config.GetInt("NumberOfRings");
        path = "data/global/flares/";
        std::string layer(path);
        const char* glowMap = config.GetString("GlowMap");
        layer += glowMap;
        float glowSize = config.GetFloat("GlowSize");
        this->sky->SetGlow(layer.c_str(), cache, glowSize);
        for (int i = 0; i < rings; i++) {
            char tens = kDigits[i / 10];
            char ones = kDigits[i % 10];
            mapKey[4] = tens;
            mapKey[5] = ones;
            sizeKey[4] = tens;
            sizeKey[5] = ones;
            locKey[4] = tens;
            locKey[5] = ones;
            layer = path;
            const char* map = config.GetString(mapKey);
            layer += map;
            Vec2 size = config.GetVector2(sizeKey);
            Vec3 loc = config.GetVector3(locKey);
            this->sky->AddRing(layer.c_str(), cache, size.x, size.y, loc.x, loc.y, loc.z);
        }
    }
    if (scene.weatherEffect) switch (scene.weatherEffect) {
    case WEATHER_RAIN:
        weatherEffect = new RainEffect(&texCache, 0x400, 0x200);
        break;
    case WEATHER_SNOW:
        weatherEffect = new SnowFall(&texCache, 0x1000);
        break;
    }
    std::string skid;
    skid = dir + "SkidMark1.tga";
    skidSprites[0].texture = texCache.Load(skid.c_str(), 0x40);
    skidSprites[0].alphaOp = 4;
    skidSprites[0].materialSources = 0xd;
    skidSprites[0].flags = 2;
    skidSprites[0].srcBlend = 5;
    skidSprites[0].destBlend = 6;
    SetTint(skidSprites[0].emissive, scene.skidMarkColor.x, scene.skidMarkColor.y, scene.skidMarkColor.z, 0);
    Sprite::SetColor(skidSprites[0].ambient, 0, 0, 0, 0);
    Sprite::SetColor(skidSprites[0].specular, 0, 0, 0, 0);
    Sprite::SetColor(skidSprites[0].diffuse, 0, 0, 0, 1.0f);
    skidSprites[0].zBias = 0xf;

    std::string env;
    env = dir + "CarBodyEnv";
    // num stands at function scope: the original's frame has a 4-byte slot of its own for it.
    char num[4];
    _itoa(stageNumber, num, 10);
    env += num;
    env += ".tga";
    carEnvTex = texCache.Load(env.c_str(), 0x40);
    env = name;
    env += "textures/particles.tga";
    SceneColor rc = scene.particleColor;
    // The two particle sprites of the cars, with one texture: 0 sparks (additive), 1 dust, spray, tyre smoke and exhaust.
    particleSprites[0] = new Sprite;
    particleSprites[0]->texture = texCache.Load(env.c_str(), 0x40);
    particleSprites[0]->materialSources = 0xd;
    particleSprites[0]->flags = 2;
    particleSprites[0]->srcBlend = 5;
    particleSprites[0]->destBlend = 2;
    Sprite::SetColor(particleSprites[0]->emissive, rc.v[0], rc.v[1], rc.v[2], 0);
    Sprite::SetColor(particleSprites[0]->ambient, 0, 0, 0, 0);
    particleSprites[0]->alphaOp = 4;
    particleSprites[1] = new Sprite;
    particleSprites[1]->texture = particleSprites[0]->texture;
    particleSprites[1]->materialSources = 0xd;
    particleSprites[1]->flags = 2;
    particleSprites[1]->srcBlend = 5;
    particleSprites[1]->destBlend = 6;
    Sprite::SetColor(particleSprites[1]->emissive, rc.v[0], rc.v[1], rc.v[2], 0);
    Sprite::SetColor(particleSprites[1]->ambient, 0, 0, 0, 0);
    particleSprites[1]->alphaOp = 4;
    Sprite::SetColor(cityGlowSprite.emissive, 0, 0, 0, 0);
    cityGlowSprite.srcBlend = 2;
    cityGlowSprite.destBlend = 2;
    cityGlowSprite.materialSources = 0xb;
    cityGlowSprite.surfaceId = -1;
    Sprite::SetColor(cityGlowSprite.ambient, 0, 0, 0, 0);
    cityGlowSprite.flags = 2;
    cityGlowSprite.fogColorMode = 1;
    Sprite::SetColor(cityFlareSprite.emissive, 0, 0, 0, 0);
    cityFlareSprite.srcBlend = 2;
    cityFlareSprite.destBlend = 2;
    cityFlareSprite.materialSources = 0xb;
    cityFlareSprite.surfaceId = -1;
    Sprite::SetColor(cityFlareSprite.ambient, 0, 0, 0, 0);
    cityFlareSprite.flags = 2;
    cityFlareSprite.fogColorMode = 1;
}

// The key tables of LoadConfig (0x4f3198, 0x4f3a80). The keys <surface>Damage are defined but never read.
ConfigKey g_stageIniKeys[285] = {   // 0x4f3198
    { "AnimalSpeed", CONFIG_VECTOR2 },
    { "AnimalAnimationSpeed", CONFIG_FLOAT },
    { "AnimalPropability", CONFIG_FLOAT },
    { "AnimalActivateDistance", CONFIG_FLOAT },
    { "AnimalScareDistance", CONFIG_FLOAT },
    { "FlareAlphaScale", CONFIG_FLOAT },
    { "LensFlare", CONFIG_INT },
    { "LensFlareSettings", CONFIG_STRING },
    { "WeatherEffect", CONFIG_INT },
    { "FogMode", CONFIG_INT },
    { "FogColor", CONFIG_VECTOR3 },
    { "FogRange", CONFIG_VECTOR2 },
    { "FogDensity", CONFIG_FLOAT },
    { "DriveLightIntensity", CONFIG_FLOAT },
    { "AmbientColor", CONFIG_VECTOR3 },
    { "SunColorStatic", CONFIG_VECTOR3 },
    { "SunColorDynamic", CONFIG_VECTOR3 },
    { "ShadowRange", CONFIG_VECTOR2 },
    { "ShadowScale", CONFIG_VECTOR2 },
    { "ParticleColor", CONFIG_VECTOR4 },
    { "SkidMarkColor", CONFIG_VECTOR3 },
    { "InteriorWindowColor", CONFIG_VECTOR4 },
    { "SplashRate1", CONFIG_FLOAT },
    { "SplashRate2", CONFIG_FLOAT },
    { "SplashRate3", CONFIG_FLOAT },
    { "SplashRate4", CONFIG_FLOAT },
    { "SplashColor1", CONFIG_VECTOR4 },
    { "SplashColor2", CONFIG_VECTOR4 },
    { "SplashColor3", CONFIG_VECTOR4 },
    { "SplashColor4", CONFIG_VECTOR4 },
    { "R0Dynamics", CONFIG_INT },
    { "R0Elasticity", CONFIG_FLOAT },
    { "R0BodyFriction", CONFIG_FLOAT },
    { "R0Roughness", CONFIG_FLOAT },
    { "R0Sparks", CONFIG_INT },
    { "R0Splash", CONFIG_INT },
    { "R0Skidmark", CONFIG_INT },
    { "R0Effect1", CONFIG_INT },
    { "R0Effect2", CONFIG_INT },
    { "R0Damage", CONFIG_FLOAT },
    { "R0Reset", CONFIG_INT },
    { "R0ForceRange", CONFIG_VECTOR2 },
    { "R1Dynamics", CONFIG_INT },
    { "R1Elasticity", CONFIG_FLOAT },
    { "R1BodyFriction", CONFIG_FLOAT },
    { "R1Roughness", CONFIG_FLOAT },
    { "R1Sparks", CONFIG_INT },
    { "R1Splash", CONFIG_INT },
    { "R1Skidmark", CONFIG_INT },
    { "R1Effect1", CONFIG_INT },
    { "R1Effect2", CONFIG_INT },
    { "R1Damage", CONFIG_FLOAT },
    { "R1Reset", CONFIG_INT },
    { "R1ForceRange", CONFIG_VECTOR2 },
    { "R2Dynamics", CONFIG_INT },
    { "R2Elasticity", CONFIG_FLOAT },
    { "R2BodyFriction", CONFIG_FLOAT },
    { "R2Roughness", CONFIG_FLOAT },
    { "R2Sparks", CONFIG_INT },
    { "R2Splash", CONFIG_INT },
    { "R2Skidmark", CONFIG_INT },
    { "R2Effect1", CONFIG_INT },
    { "R2Effect2", CONFIG_INT },
    { "R2Damage", CONFIG_FLOAT },
    { "R2Reset", CONFIG_INT },
    { "R2ForceRange", CONFIG_VECTOR2 },
    { "R3Dynamics", CONFIG_INT },
    { "R3Elasticity", CONFIG_FLOAT },
    { "R3BodyFriction", CONFIG_FLOAT },
    { "R3Roughness", CONFIG_FLOAT },
    { "R3Sparks", CONFIG_INT },
    { "R3Splash", CONFIG_INT },
    { "R3Skidmark", CONFIG_INT },
    { "R3Effect1", CONFIG_INT },
    { "R3Effect2", CONFIG_INT },
    { "R3Damage", CONFIG_FLOAT },
    { "R3Reset", CONFIG_INT },
    { "R3ForceRange", CONFIG_VECTOR2 },
    { "R4Dynamics", CONFIG_INT },
    { "R4Elasticity", CONFIG_FLOAT },
    { "R4BodyFriction", CONFIG_FLOAT },
    { "R4Roughness", CONFIG_FLOAT },
    { "R4Sparks", CONFIG_INT },
    { "R4Splash", CONFIG_INT },
    { "R4Skidmark", CONFIG_INT },
    { "R4Effect1", CONFIG_INT },
    { "R4Effect2", CONFIG_INT },
    { "R4Damage", CONFIG_FLOAT },
    { "R4Reset", CONFIG_INT },
    { "R4ForceRange", CONFIG_VECTOR2 },
    { "T0Dynamics", CONFIG_INT },
    { "T0Elasticity", CONFIG_FLOAT },
    { "T0BodyFriction", CONFIG_FLOAT },
    { "T0Roughness", CONFIG_FLOAT },
    { "T0Sparks", CONFIG_INT },
    { "T0Splash", CONFIG_INT },
    { "T0Skidmark", CONFIG_INT },
    { "T0Effect1", CONFIG_INT },
    { "T0Effect2", CONFIG_INT },
    { "T0Damage", CONFIG_FLOAT },
    { "T0Reset", CONFIG_INT },
    { "T0ForceRange", CONFIG_VECTOR2 },
    { "T1Dynamics", CONFIG_INT },
    { "T1Elasticity", CONFIG_FLOAT },
    { "T1BodyFriction", CONFIG_FLOAT },
    { "T1Roughness", CONFIG_FLOAT },
    { "T1Sparks", CONFIG_INT },
    { "T1Splash", CONFIG_INT },
    { "T1Skidmark", CONFIG_INT },
    { "T1Effect1", CONFIG_INT },
    { "T1Effect2", CONFIG_INT },
    { "T1Damage", CONFIG_FLOAT },
    { "T1Reset", CONFIG_INT },
    { "T1ForceRange", CONFIG_VECTOR2 },
    { "T2Dynamics", CONFIG_INT },
    { "T2Elasticity", CONFIG_FLOAT },
    { "T2BodyFriction", CONFIG_FLOAT },
    { "T2Roughness", CONFIG_FLOAT },
    { "T2Sparks", CONFIG_INT },
    { "T2Splash", CONFIG_INT },
    { "T2Skidmark", CONFIG_INT },
    { "T2Effect1", CONFIG_INT },
    { "T2Effect2", CONFIG_INT },
    { "T2Damage", CONFIG_FLOAT },
    { "T2Reset", CONFIG_INT },
    { "T2ForceRange", CONFIG_VECTOR2 },
    { "T3Dynamics", CONFIG_INT },
    { "T3Elasticity", CONFIG_FLOAT },
    { "T3BodyFriction", CONFIG_FLOAT },
    { "T3Roughness", CONFIG_FLOAT },
    { "T3Sparks", CONFIG_INT },
    { "T3Splash", CONFIG_INT },
    { "T3Skidmark", CONFIG_INT },
    { "T3Effect1", CONFIG_INT },
    { "T3Effect2", CONFIG_INT },
    { "T3Damage", CONFIG_FLOAT },
    { "T3Reset", CONFIG_INT },
    { "T3ForceRange", CONFIG_VECTOR2 },
    { "T4Dynamics", CONFIG_INT },
    { "T4Elasticity", CONFIG_FLOAT },
    { "T4BodyFriction", CONFIG_FLOAT },
    { "T4Roughness", CONFIG_FLOAT },
    { "T4Sparks", CONFIG_INT },
    { "T4Splash", CONFIG_INT },
    { "T4Skidmark", CONFIG_INT },
    { "T4Effect1", CONFIG_INT },
    { "T4Effect2", CONFIG_INT },
    { "T4Damage", CONFIG_FLOAT },
    { "T4Reset", CONFIG_INT },
    { "T4ForceRange", CONFIG_VECTOR2 },
    { "T5Dynamics", CONFIG_INT },
    { "T5Elasticity", CONFIG_FLOAT },
    { "T5BodyFriction", CONFIG_FLOAT },
    { "T5Roughness", CONFIG_FLOAT },
    { "T5Sparks", CONFIG_INT },
    { "T5Splash", CONFIG_INT },
    { "T5Skidmark", CONFIG_INT },
    { "T5Effect1", CONFIG_INT },
    { "T5Effect2", CONFIG_INT },
    { "T5Damage", CONFIG_FLOAT },
    { "T5Reset", CONFIG_INT },
    { "T5ForceRange", CONFIG_VECTOR2 },
    { "T6Dynamics", CONFIG_INT },
    { "T6Elasticity", CONFIG_FLOAT },
    { "T6BodyFriction", CONFIG_FLOAT },
    { "T6Roughness", CONFIG_FLOAT },
    { "T6Sparks", CONFIG_INT },
    { "T6Splash", CONFIG_INT },
    { "T6Skidmark", CONFIG_INT },
    { "T6Effect1", CONFIG_INT },
    { "T6Effect2", CONFIG_INT },
    { "T6Damage", CONFIG_FLOAT },
    { "T6Reset", CONFIG_INT },
    { "T6ForceRange", CONFIG_VECTOR2 },
    { "T7Dynamics", CONFIG_INT },
    { "T7Elasticity", CONFIG_FLOAT },
    { "T7BodyFriction", CONFIG_FLOAT },
    { "T7Roughness", CONFIG_FLOAT },
    { "T7Sparks", CONFIG_INT },
    { "T7Splash", CONFIG_INT },
    { "T7Skidmark", CONFIG_INT },
    { "T7Effect1", CONFIG_INT },
    { "T7Effect2", CONFIG_INT },
    { "T7Damage", CONFIG_FLOAT },
    { "T7Reset", CONFIG_INT },
    { "T7ForceRange", CONFIG_VECTOR2 },
    { "T8Dynamics", CONFIG_INT },
    { "T8Elasticity", CONFIG_FLOAT },
    { "T8BodyFriction", CONFIG_FLOAT },
    { "T8Roughness", CONFIG_FLOAT },
    { "T8Sparks", CONFIG_INT },
    { "T8Splash", CONFIG_INT },
    { "T8Skidmark", CONFIG_INT },
    { "T8Effect1", CONFIG_INT },
    { "T8Effect2", CONFIG_INT },
    { "T8Damage", CONFIG_FLOAT },
    { "T8Reset", CONFIG_INT },
    { "T8ForceRange", CONFIG_VECTOR2 },
    { "T9Dynamics", CONFIG_INT },
    { "T9Elasticity", CONFIG_FLOAT },
    { "T9BodyFriction", CONFIG_FLOAT },
    { "T9Roughness", CONFIG_FLOAT },
    { "T9Sparks", CONFIG_INT },
    { "T9Splash", CONFIG_INT },
    { "T9Skidmark", CONFIG_INT },
    { "T9Effect1", CONFIG_INT },
    { "T9Effect2", CONFIG_INT },
    { "T9Damage", CONFIG_FLOAT },
    { "T9Reset", CONFIG_INT },
    { "T9ForceRange", CONFIG_VECTOR2 },
    { "S0Dynamics", CONFIG_INT },
    { "S0Elasticity", CONFIG_FLOAT },
    { "S0BodyFriction", CONFIG_FLOAT },
    { "S0Roughness", CONFIG_FLOAT },
    { "S0Sparks", CONFIG_INT },
    { "S0Splash", CONFIG_INT },
    { "S0Skidmark", CONFIG_INT },
    { "S0Effect1", CONFIG_INT },
    { "S0Effect2", CONFIG_INT },
    { "S0Damage", CONFIG_FLOAT },
    { "S0Reset", CONFIG_INT },
    { "S0ForceRange", CONFIG_VECTOR2 },
    { "S1Dynamics", CONFIG_INT },
    { "S1Elasticity", CONFIG_FLOAT },
    { "S1BodyFriction", CONFIG_FLOAT },
    { "S1Roughness", CONFIG_FLOAT },
    { "S1Sparks", CONFIG_INT },
    { "S1Splash", CONFIG_INT },
    { "S1Skidmark", CONFIG_INT },
    { "S1Effect1", CONFIG_INT },
    { "S1Effect2", CONFIG_INT },
    { "S1Damage", CONFIG_FLOAT },
    { "S1Reset", CONFIG_INT },
    { "S1ForceRange", CONFIG_VECTOR2 },
    { "S2Dynamics", CONFIG_INT },
    { "S2Elasticity", CONFIG_FLOAT },
    { "S2BodyFriction", CONFIG_FLOAT },
    { "S2Roughness", CONFIG_FLOAT },
    { "S2Sparks", CONFIG_INT },
    { "S2Splash", CONFIG_INT },
    { "S2Skidmark", CONFIG_INT },
    { "S2Effect1", CONFIG_INT },
    { "S2Effect2", CONFIG_INT },
    { "S2Damage", CONFIG_FLOAT },
    { "S2Reset", CONFIG_INT },
    { "S2ForceRange", CONFIG_VECTOR2 },
    { "S3Dynamics", CONFIG_INT },
    { "S3Elasticity", CONFIG_FLOAT },
    { "S3BodyFriction", CONFIG_FLOAT },
    { "S3Roughness", CONFIG_FLOAT },
    { "S3Sparks", CONFIG_INT },
    { "S3Splash", CONFIG_INT },
    { "S3Skidmark", CONFIG_INT },
    { "S3Effect1", CONFIG_INT },
    { "S3Effect2", CONFIG_INT },
    { "S3Damage", CONFIG_FLOAT },
    { "S3Reset", CONFIG_INT },
    { "S3ForceRange", CONFIG_VECTOR2 },
    { "S4Dynamics", CONFIG_INT },
    { "S4Elasticity", CONFIG_FLOAT },
    { "S4BodyFriction", CONFIG_FLOAT },
    { "S4Roughness", CONFIG_FLOAT },
    { "S4Sparks", CONFIG_INT },
    { "S4Splash", CONFIG_INT },
    { "S4Skidmark", CONFIG_INT },
    { "S4Effect1", CONFIG_INT },
    { "S4Effect2", CONFIG_INT },
    { "S4Damage", CONFIG_FLOAT },
    { "S4Reset", CONFIG_INT },
    { "S4ForceRange", CONFIG_VECTOR2 },
    { "R0Sound", CONFIG_STRING },
    { "R1Sound", CONFIG_STRING },
    { "R2Sound", CONFIG_STRING },
    { "R3Sound", CONFIG_STRING },
    { "R4Sound", CONFIG_STRING },
    { "T0Sound", CONFIG_STRING },
    { "T1Sound", CONFIG_STRING },
    { "T2Sound", CONFIG_STRING },
    { "T3Sound", CONFIG_STRING },
    { "T4Sound", CONFIG_STRING },
    { "T5Sound", CONFIG_STRING },
    { "T6Sound", CONFIG_STRING },
    { "T7Sound", CONFIG_STRING },
    { "T8Sound", CONFIG_STRING },
    { "T9Sound", CONFIG_STRING },
};
ConfigKey g_stageTimesKeys[26] = {   // 0x4f3a80
    { "CommentTimesNovice", CONFIG_VECTOR3 },
    { "CommentTimesIntermediate", CONFIG_VECTOR3 },
    { "CommentTimesExpert", CONFIG_VECTOR3 },
    { "CommentTimesFTCNovice", CONFIG_VECTOR3 },
    { "CommentTimesFTCIntermediate", CONFIG_VECTOR3 },
    { "CommentTimesFTCExpert", CONFIG_VECTOR3 },
    { "CPUSplit0", CONFIG_VECTOR3 },
    { "CPUSplit1", CONFIG_VECTOR3 },
    { "CPUSplit2", CONFIG_VECTOR3 },
    { "CPUSplit3", CONFIG_VECTOR3 },
    { "CPUSplit4", CONFIG_VECTOR3 },
    { "CPUSplit5", CONFIG_VECTOR3 },
    { "CPUSplit6", CONFIG_VECTOR3 },
    { "CPUSplit7", CONFIG_VECTOR3 },
    { "CPUSplit8", CONFIG_VECTOR3 },
    { "CPUSplit9", CONFIG_VECTOR3 },
    { "CPUFTCSplit0", CONFIG_VECTOR3 },
    { "CPUFTCSplit1", CONFIG_VECTOR3 },
    { "CPUFTCSplit2", CONFIG_VECTOR3 },
    { "CPUFTCSplit3", CONFIG_VECTOR3 },
    { "CPUFTCSplit4", CONFIG_VECTOR3 },
    { "CPUFTCSplit5", CONFIG_VECTOR3 },
    { "CPUFTCSplit6", CONFIG_VECTOR3 },
    { "CPUFTCSplit7", CONFIG_VECTOR3 },
    { "CPUFTCSplit8", CONFIG_VECTOR3 },
    { "CPUFTCSplit9", CONFIG_VECTOR3 },
};
ConfigKey g_waterfallKeys[4] = {   // 0x4f3b50
    { "Fx1UVScale", CONFIG_VECTOR2 },
    { "Fx1UVSpeed", CONFIG_VECTOR2 },
    { "Fx2UVScale", CONFIG_VECTOR2 },
    { "Fx2UVSpeed", CONFIG_VECTOR2 },
};
ConfigKey g_riverKeys[2] = {   // 0x4f3b70
    { "Fx1UVScale", CONFIG_VECTOR2 },
    { "Fx1UVSpeed", CONFIG_VECTOR2 },
};
ConfigKey g_lakeKeys[4] = {   // 0x4f3b80
    { "FxAnimSpeed", CONFIG_FLOAT },
    { "FxUVScale", CONFIG_VECTOR2 },
    { "Fx1UVSpeed", CONFIG_VECTOR2 },
    { "Fx2UVSpeed", CONFIG_VECTOR2 },
};
char g_waterLoopPath[] = "data/global/effects/water_loop1000.tga";  // 0x4f3ba0: the last two digits are patched in place
// The two key names whose digit LoadConfig patches follow the tables in the original.
char g_cpuFtcSplitKey[] = "CPUFTCSplit0";   // 0x4f3bc8
char g_cpuSplitKey[] = "CPUSplit0";         // 0x4f3bd8

// From here on also the same object of the original (no ctype guard between them).

// FUNCTION: RALLYTROPHY 0x414330
// SYMBOL: ??GScenePoint@@QBE?AU0@ABU0@@Z
// SYMBOL: ??GVec3@@QBE?AV0@ABV0@@Z
// Vec3::operator- (twin of operator+ at 0x419f00): the dead zero store is VC6's return-value flag for an
// object with a dtor.
// History: analysis/history/unk_414330.md
Vec3 Vec3::operator-(const Vec3& other) const
{
    return Vec3(x - other.x, y - other.y, z - other.z);
}

// FUNCTION: RALLYTROPHY 0x414360
Sprite* Stage::WeatherMaterial()
{
    Sprite* material = 0;
    WeatherEffect* weather = weatherEffect;
    if (weather) {
        material = weather->material;
    }
    return material;
}

// FUNCTION: RALLYTROPHY 0x414370
// 1 when a sphere of radius `extra` at p touches this sphere; the squares are compared as integer bit patterns.
int SceneSphere::Contains(const Vec3& p, float extra) const
{
    float rr = extra + radius;
    float rr2 = rr * rr;
    Vec3 d(center);
    d -= p;
    float d2 = d.SquaredLength();
    return *(int*)&d2 <= *(int*)&rr2;
}

// 0x4143e0, 0x414420 and 0x414460 are vector members emitted by this file (their markers are above).

// FUNCTION: RALLYTROPHY 0x414480
// SYMBOL: ?_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ
// std::string::_Nullstr(), emitted by this file; its static is the zero byte at 0x4e1344.

// From here on also the same object of the original (no ctype guard between them).
// Stage checkpoint / zone helpers 0x414750-0x414fb0.

// FUNCTION: RALLYTROPHY 0x4147a0
// SYMBOL: ??_GTrackPoint@@QAEPAXI@Z
// TrackPoint's (and AnimalPath's) deleting destructor, which this file emits.

// FUNCTION: RALLYTROPHY 0x414750
// SYMBOL: ?_Freeze@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
// std::string::_Freeze(), with _Grow(_Len) expanded inline; the Stage code calls it out of line from begin()/end().
