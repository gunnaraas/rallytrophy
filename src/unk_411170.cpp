#define private public
#define protected public
// Race scene small methods (0x411170-0x411520).
// 2026-12-15 (iteration 234): these are Stage members (the RaceScene view is retired, include/unk_411170.h): `this` is the
// Stage built by 0x40c9b0 (obj18 at 0x18, signs at 0x88, texCache 0xd4, modelCache 0xf4, sky 0x6ac, the weather effect 0x6b0,
// 0x9e8 / 0x1374 / 0x13a4 as in Stage::Stage and Stage::Reset), and the callers already call them as Stage:: (unk_464ab0,
// unk_459230, unk_491fb0, the RaceMode files). Old include lines:
#if 0
#include <windows.h>
#include <string.h>
#pragma intrinsic(memcpy)
#include "unk_481390.h"
#include "unk_411170.h"
#endif
#include "stage.h"
#include <windows.h>
#include <string.h>
#pragma intrinsic(memcpy)
#include "unk_481390.h"
#include "unk_411170.h"
#include "unk_4758b0.h"             // Sky
#include "unk_474c50.h"             // WeatherEffect
#include "config_type.h"
#include "game_options.h"
#include "config_type.h"
#if 0 // 2026-12-19 (iteration 273): U40A850Prop is StageSign (include/unk_40a7b0.h, through stage.h); nothing else of the header is used here. Old line:
#include "unk_40a850.h"             // U40A850Prop (Stage::StepElements)
#endif


// FUNCTION: RALLYTROPHY 0x411170
// 2026-12-24 (iteration 341): no argument casts left: CollectHandles and Sky::Update take the DrawContext. Previous lines: commit 14e29c31.
// 2026-12-15 (iteration 236): the view is the Camera (the mirror passes its own camera); was `CollectHandles(Cell(view->pos), ...)`.
void Stage::CollectVisible(Camera* view, DrawContext* context)
{
    CollectHandles(Cell(&view->position.x), context);
    // 2026-12-18 (iteration 271): unk1374 is animalActive (previous line `if (unk1374 != 0)`: commit da8e196).
    if (animalActive != 0)
        context->roots.Add(owned13a4->owner);
    if (trackRecording != 0)
        AddPoint();
}
// FUNCTION: RALLYTROPHY 0x411260
// elems is a real std::vector<U40A7B0Owner*>; plain `i < elems.size()` / elems[i] is exact.
// 2026-12-15 (iteration 234): elems is Stage::signs (StVecD<U40A7B0Owner*>: Size() / first[i], same code); Finish is Stage::Reset.
// History: analysis/history/unk_411170.md
// 2026-12-23 (iteration 319): signs is a std::vector (size() / signs[i] here, in SetRace and StepElements; was Size() / first[i]). Previous lines: commit 73a3db46.
void Stage::SyncElements()
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->Sync();
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4112a0
// History: analysis/history/unk_411170.md
// 2026-12-19 (iteration 273): Set58 is StageSign::SetRace(RaceMode*, Stage*) (previous line `signs.first[i]->Set58((int)race, (int)this);`:
// commit bf7c959).
void Stage::SetRace(RaceMode* race)
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->SetRace(race, this);
}

// FUNCTION: RALLYTROPHY 0x4112e0
// Exact with std::vector elems and plain `i < elems.size()`.
// History: analysis/history/unk_411170.md
void Stage::StepElements(int a)
{
    for (unsigned int i = 0; i < signs.size(); i++)
#if 0 // 2026-12-19 (iteration 273): the view's Fn is StageSign::Step. Old line:
        ((U40A850Prop*)signs.first[i])->Fn(a);   // 2026-12-15 (iteration 234): the prop view of the owner (was the S6Elem view)
#endif
        signs[i]->Step(a);
}

// FUNCTION: RALLYTROPHY 0x411320
void Stage::ReloadModels(int a)
{
#if 0 // 2026-12-15 (iteration 239): modelCache is the ModelCacheState itself
    ((ModelRoot*)&modelCache)->Reload(a);  // 2026-12-15 (iteration 234): StModelCache / ModelRoot are both ModelCacheState stand-ins (Reload 0x4ae1f0)
#endif
    modelCache.Reload((RenderDevice*)a);
    texCache.Upload((RenderDevice*)a);
}

// fakematch: 2026-12-15 (iteration 234): the original reads the projection through float-returning accessors (the retired S6View's
// Get124 / Get128 / Get12c: fld/fstp onto the argument slots); MirrorView (unk_481390.h) declares none, a header change there moves
// the symbol-count reactors. Delete these when MirrorView gets its accessors.
// 2026-12-15 (iteration 236): resolved: MirrorView is the Camera (include/view_object.h), whose NearPlane / FarPlane / Fov getters
// RenderSky now calls; the file-static helpers are retired:
#if 0
static inline float NearPlane(MirrorView* v) { return v->nearPlane; }
static inline float FarPlane(MirrorView* v) { return v->farPlane; }
static inline float Fov(MirrorView* v) { return v->fov; }
#endif

// FUNCTION: RALLYTROPHY 0x411350
// 2026-12-19 (iteration 276): the device is the RenderDevice (RaceDeviceSlots view): SetClear = vf51 (0xcc), Slot42 = vf42 (0xa8),
// Slot32 = vf32 (0x80); the `device` casts are gone. The three old definitions follow, disabled (previous commit bed2c18).
void Stage::RenderSky(RenderDevice* device, Camera* view)
{
    obj18->position.x = view->position.x;
    obj18->position.y = view->position.y;
    obj18->position.z = view->position.z;
    float saved = view->farPlane;
    view->farPlane = 3000.0f;
    device->SetPerspective(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    SceneNode* obj = obj18;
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
    if (obj6b0 != 0)
        obj6b0->Update(device, view, (int)context, (int)this, dt);
}

// FUNCTION: RALLYTROPHY 0x411490
void Stage::UpdateSky(RenderDevice* device, Camera* view, DrawContext* context, float dt)
{
    if (sky != 0)
        sky->Update(device, view, context, dt);
}

#if 0 // 2026-12-19 (iteration 276): the RaceDeviceSlots definitions (markers dropped: they stay with the new definitions above)
void Stage::RenderSky(RaceDeviceSlots* device, Camera* view)
{
    obj18->position.x = view->position.x;
    obj18->position.y = view->position.y;
    obj18->position.z = view->position.z;
    float saved = view->farPlane;
    view->farPlane = 3000.0f;
    device->SetClear(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    SceneNode* obj = obj18;
    device->SetRenderState(RS_DEPTH_WRITE, 0);
    device->Slot42(8);
    obj->Slot1(0);
    obj->Render(device, view);
    if (sky != 0)
        sky->Render(device, view);
    device->Slot32(3);
    view->farPlane = saved;
    device->SetClear(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    device->SetRenderState(RS_DEPTH_WRITE, 1);
    device->Slot42(4);
}

void Stage::UpdateWeather(RaceDeviceSlots* device, Camera* view, DrawContext* context, float dt)
{
    if (obj6b0 != 0)
        obj6b0->Update(device, view, (int)context, (int)this, dt);
}

void Stage::UpdateSky(RaceDeviceSlots* device, Camera* view, DrawContext* context, float dt)
{
    if (sky != 0)
        sky->Update(device, view, context, dt);
}
#endif

// FUNCTION: RALLYTROPHY 0x4114c0
// S6Inner stays a std::vector<S6Item*>; changing it to avoid the volatile Item() would break 0x411520, which shares
// S6Inner.
// History: analysis/history/unk_411170.md
// 2026-12-19 (iteration 274): the sphere is the SceneSphere (previous lines `void Stage::CollectNearPoint(TriCollector* out, S414Sphere* pos)`,
// `S6Inner* in = (S6Inner*)&Cell((float*)pos)->lists;`: commit 893319e).
void Stage::CollectNearPoint(TriCollector* out, SceneSphere* pos)
{
    S6Inner* in = (S6Inner*)&Cell(&pos->center.x)->lists;
    for (int i = 0; i < in->Size(); i++) {
        S6Item* it = in->Item(i);
        if (pos->Contains(&it->x, it->r))
            out->Gather(it->mesh);
    }
}

// FUNCTION: RALLYTROPHY 0x411520
// History: analysis/history/unk_411170.md
// 2026-12-19 (iteration 274): the sphere is the SceneSphere (previous lines `void Stage::CollectInSphere(TriCollector* out, S414Sphere* sph)`,
// `S6Inner* in = (S6Inner*)&Cell((float*)sph)->lists;`, `d.x = sph->x;`, `d.z = sph->z;`, `d.y = sph->y;`, `float r = sph->r;`: commit 893319e).
// 2026-12-24 (iteration 339): the delta is a Vec3; the stand-in S6Delta is gone, which also keeps LoadConfig 0x411600 on its symbol-count tie
// (include/model_object.h and scene_object.h gained declarations). Previous lines: commit 0d22901a
void Stage::CollectInSphere(TriCollector* out, SceneSphere* sph)
{
    S6Inner* in = (S6Inner*)&Cell(&sph->center.x)->lists;
    for (int i = 0; i < in->Size(); i++) {
        S6Item* it = in->Item(i);
        Vec3 d;
        d.x = sph->center.x;
        d.z = sph->center.z;
        d.y = sph->center.y;
        d.x -= it->x;
        d.y -= it->y;
        d.z -= it->z;
        float dist2 = d.z * d.z + d.x * d.x;
        float r = sph->radius;
        r += it->r;
        if (dist2 <= r * r)
            out->Gather(it->mesh);
    }
}

// Stage config parser (0x411600): reads the stage ini into the Stage object, then data/stagetimes<N>.ini.
// Field offsets are raw (the Stage class is declared elsewhere, see unk_481390.h).
#include <string>
#undef private
#undef protected
#include <stdlib.h>
#include <string.h>
// 2026-12-24 (iteration 341): include/unk_411600.h is gone: StageConfigLoader was the Stage. Previous lines: commit 14e29c31.
#include "rallytrophy.h"

enum { STAGE_INI_KEY_COUNT = 0x11d, STAGE_TIMES_KEY_COUNT = 0x1a,   // entries of the two tables
       SPLIT_KEY_DIGIT = 8, FTC_SPLIT_KEY_DIGIT = 11 };              // place of the digit in "CPUSplit0" and "CPUFTCSplit0"
extern ConfigKey g_stageIniKeys[];     // 0x11d keys [0x4f3198]
extern ConfigKey g_stageTimesKeys[];     // 0x1a keys [0x4f3a80]
extern float g_cpuGapsNovice, g_cpuGapsIntermediate, g_cpuGapsExpert;  // 0x50150c, 0x501510, 0x501514
extern int g_gameMode, g_ftcRace, g_difficulty;  // 0x501464, 0x50132c [0x501460]
extern char g_cpuSplitKey[];          // "CPUSplit0": the digit at [8] is patched in the loop [0x4f3bd8]
extern char g_cpuFtcSplitKey[];          // "CPUFTCSplit0": digit at [11] [0x4f3bc8]

// 2026-12-24 (iteration 341): Raw4 retired: Stage::splashColor is ConfigVector4. Previous lines: commit 14e29c31.

static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// Float member copy of a config vector (as Copy3 in LoadCarIni); the CP macros copy as ints.
static inline void Copy3(float* d, const ConfigVector3& c) { d[0] = c.values[0]; d[1] = c.values[1]; d[2] = c.values[2]; }
static __forceinline void Set4(float* d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }
// Member copies of config vectors as ints (the original moves them through integer registers).
#define CP2(m, e) { r_ = (const int*)&(e); ((int*)&(m))[0] = r_[0]; ((int*)&(m))[1] = r_[1]; }
#define CP3(m, e) { r_ = (const int*)&(e); ((int*)&(m))[0] = r_[0]; ((int*)&(m))[1] = r_[1]; ((int*)&(m))[2] = r_[2]; }

// Sound-name assigns of R0-T6: the original calls std::string::_Grow out of line but copies and terminates inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct SndStr {
    char al;
    char* p;
    unsigned n, r;
    bool Grow(unsigned n, bool trim);
};
#pragma comment(linker, "/alternatename:?Grow@SndStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
static __forceinline void SetSnd(std::string& d, const char* s)
{
    SndStr& t = (SndStr&)d;
    unsigned n = strlen(s);
    if (t.Grow(n, true)) {
        memcpy(t.p, s, n);
        char* e = t.p;
        t.n = n;
        e[n] = 0;
    }
}

static __forceinline void AppS(std::string& d, const char* s)
{
    SndStr& t = (SndStr&)d;
    unsigned n = strlen(s);
    if (std::string::npos - t.n <= n)
        std::_Xlen();
    unsigned m;
    if (0 < n && t.Grow(m = t.n + n, false)) {
        char* d2 = t.p + t.n;
        std::char_traits<char>::copy(d2, s, n);
        t.p[t.n = m] = 0;
    }
}

// A copy of the stage name: the constructor zeroes the members inline and calls assign(x, 0, npos) out of line.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): not converted to the shared XStringRep (include/xstring_rep.h, `~NameStr() { TidyIn(true); }`):
// LoadConfig 0x411600 0 -> 6 differing (the reactor's AppS t.n / t.p tie); the base alone with the cast destructor also 6, the
// include alone exact, so it is the symbol count (NameStr's own members go). Probe: 0..8 typedefs before LoadConfig on the
// converted struct give 6, 9, 9, 6, 9, exact, 6, 6, exact (+5 / +8 settle); no evidenced declaration of that weight found.
struct NameStr {
    std::allocator<char> al;
    char* p;
    unsigned n, r;
    NameStr(const std::string& x) : al(*(const std::allocator<char>*)&x)
    {
        p = 0, n = 0, r = 0;
        Assign(x, 0, std::string::npos);
    }
    ~NameStr() { typedef std::string S; ((S*)this)->~S(); }
    void Assign(const std::string& x, unsigned pos, unsigned cnt);
    operator std::string&() { return *(std::string*)this; }
};
#pragma comment(linker, "/alternatename:?Assign@NameStr@@QAEXABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@II@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z")

// assign(const char*) with _Grow expanded but _Eos left as a call (T7-T9Sound).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct XS : std::string {
    void EosX(unsigned n);
    unsigned MaxSz() const;
    void TidyX(bool b);
    void CopyX(unsigned n);
    static unsigned char& Rc(const char* u) { return ((unsigned char*)u)[-1]; }
    void Asg(const char* s)
    {
        unsigned n = strlen(s);
        if (MaxSz() < n)
            std::_Xlen();
        bool ok;
        if (_Ptr != 0 && Rc(_Ptr) != 0 && Rc(_Ptr) != 255) {
            if (n == 0) {
                --Rc(_Ptr), TidyX(false);
                ok = false;
            } else {
                CopyX(n);
                ok = true;
            }
        } else if (n == 0) {
            TidyX(true);
            ok = false;
        } else {
            if (31 < _Res || _Res < n) {
                TidyX(true);
                CopyX(n);
            }
            ok = true;
        }
        if (ok) {
            memcpy(_Ptr, s, n);
            EosX(n);
        }
    }
};
#pragma comment(linker, "/alternatename:?MaxSz@XS@@QBEIXZ=?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?TidyX@XS@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?CopyX@XS@@QAEXI@Z=?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?EosX@XS@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")

// Road surfaces, by the letter and digit of their keys in the stage ini.
enum StageSurface {
    SURFACE_R0, SURFACE_R1, SURFACE_R2, SURFACE_R3, SURFACE_R4,
    SURFACE_T0, SURFACE_T1, SURFACE_T2, SURFACE_T3, SURFACE_T4, SURFACE_T5, SURFACE_T6, SURFACE_T7, SURFACE_T8, SURFACE_T9,
    SURFACE_S0, SURFACE_S1, SURFACE_S2, SURFACE_S3, SURFACE_S4,
    SURFACE_COUNT
};
// FUNCTION: RALLYTROPHY 0x411600
// Why it matches: the sun colours are copied with the float Copy3 helper and the static one is scaled through a
// `float* w` (LoadCarIni 0x462350 does the same with its wiper angles): VC6 then issues the static x load after
// the first dynamic store, as the original. The FTC default splits `q = v; q = q * G; q = q * 1000` (fld v first);
// the split times are indexed off this, buf is char[8], v is declared once per branch (see the 2026-12-09 lines).
// 2026-12-22 (iteration 308): the symbol-count tie, traced and predicted for all 64 residues of two header states (128 of 128):
//  - c2 keeps the constant webs (here nearly all of them string literals) in 64 buckets keyed by symbol number mod 64 (0x10727f41). 277 of them are
//    freed bucket by bucket, newest first; web numbers are reused last in, first out, so the bucket order decides the numbers of all later webs.
//  - t.n and t.p of each AppS tail are webs with one reference. They are deleted in ascending web number and become scratch loads; the
//    higher number of the pair gets its register first.
//  - The original picks p first in "data/stagetimes" and buf but n first in ".ini". Three equal expansions with different results mean the
//    original sat on the same tie, so no spelling of AppS can fix it: a form with a fixed order would treat all three alike.
//  - Conditions: with w0..w4 the numbers of the five t.n webs and w5..w8 of the t.p webs (creation order): w0 < w5, w1 < w6, w2 > w8.
// 2026-12-24 (iteration 340): SndStr, NameStr and XS can be std::string: with inline functions for the vector copies (instead of the CP macros), the
// ForceRange pairs typed and SetColor for the two window / particle colours all calls are right and 3 bytes differ, the tie above (".ini").
// History: analysis/history/unk_411170.md
// 2026-12-24 (iteration 341): a Stage method (was StageConfigLoader::LoadConfig, a copy of the Stage with 40 typed words for the symbol count).
// fakematch: 2026-12-24 (iteration 341): where the gap factor is applied with `time *= gap` the compiler loads the time first, as the original does;
// in the first two cases of the FTC loop it loads the gap first, which is the plain product. The original's own spelling is not known.
void Stage::LoadConfig(const char* path)
{
    const int* r_;
    ConfigVector3 fog;
    Config cfg;
    cfg.Define(g_stageIniKeys, STAGE_INI_KEY_COUNT);
    cfg.Load(path, true, false, 0);
    CP2(scene.animalSpeed, cfg.GetVector2("AnimalSpeed"));
    scene.animalAnimationSpeed = cfg.GetFloat("AnimalAnimationSpeed");
    scene.animalActivateDistance = cfg.GetFloat("AnimalActivateDistance");
    scene.animalScareDistance = cfg.GetFloat("AnimalScareDistance");
    scene.animalPropability = cfg.GetFloat("AnimalPropability");
    scene.weatherEffect = cfg.GetInt("WeatherEffect");
    scene.fogMode = cfg.GetInt("FogMode");
    CP2(scene.fog, cfg.GetVector2("FogRange"));
    scene.fog.z = cfg.GetFloat("FogDensity");
    fog = cfg.GetVector3("FogColor");
    scene.fogColor.a = 0;
    scene.fogColor.r = (char)RoundF(fog.values[0]);
    scene.fogColor.g = (char)RoundF(fog.values[1]);
    scene.fogColor.b = (char)RoundF(fog.values[2]);
    scene.driveLightIntensity = cfg.GetFloat("DriveLightIntensity");
    CP3(scene.skidMarkColor, cfg.GetVector3("SkidMarkColor"));
    scene.skidMarkColor.x *= 0.003921569f;
    scene.skidMarkColor.y *= 0.003921569f;
    scene.skidMarkColor.z *= 0.003921569f;
    CP3(scene.ambientColor, cfg.GetVector3("AmbientColor"));
    scene.ambientColor.x *= 0.003921569f;
    scene.ambientColor.y *= 0.003921569f;
    scene.ambientColor.z *= 0.003921569f;
    Copy3(&scene.meshTint.x, cfg.GetVector3("SunColorStatic"));
    Copy3(&scene.lightColor.x, cfg.GetVector3("SunColorDynamic"));
    float* w = &scene.meshTint.x;
    w[0] *= 0.003921569f;
    w[1] *= 0.003921569f;
    w[2] *= 0.003921569f;
    scene.lightColor.x *= 0.003921569f;
    scene.lightColor.y *= 0.003921569f;
    scene.lightColor.z *= 0.003921569f;
    CP2(scene.shadowRange, cfg.GetVector2("ShadowRange"));
    CP2(scene.shadowScale, cfg.GetVector2("ShadowScale"));
    ConfigVector4 col;
    col = cfg.GetVector4("ParticleColor");
    Set4(scene.particleColor.v, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    col = cfg.GetVector4("InteriorWindowColor");
    Set4(scene.interiorWindowColor.v, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    scene.lensFlare = cfg.GetInt("LensFlare");
    SetSnd(scene.lensFlareSettings, cfg.GetString("LensFlareSettings"));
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
    CP2(forceRange[SURFACE_R0], cfg.GetVector2("R0ForceRange"));
    CP2(forceRange[SURFACE_R1], cfg.GetVector2("R1ForceRange"));
    CP2(forceRange[SURFACE_R2], cfg.GetVector2("R2ForceRange"));
    CP2(forceRange[SURFACE_R3], cfg.GetVector2("R3ForceRange"));
    CP2(forceRange[SURFACE_R4], cfg.GetVector2("R4ForceRange"));
    CP2(forceRange[SURFACE_T0], cfg.GetVector2("T0ForceRange"));
    CP2(forceRange[SURFACE_T1], cfg.GetVector2("T1ForceRange"));
    CP2(forceRange[SURFACE_T2], cfg.GetVector2("T2ForceRange"));
    CP2(forceRange[SURFACE_T3], cfg.GetVector2("T3ForceRange"));
    CP2(forceRange[SURFACE_T4], cfg.GetVector2("T4ForceRange"));
    CP2(forceRange[SURFACE_T5], cfg.GetVector2("T5ForceRange"));
    CP2(forceRange[SURFACE_T6], cfg.GetVector2("T6ForceRange"));
    CP2(forceRange[SURFACE_T7], cfg.GetVector2("T7ForceRange"));
    CP2(forceRange[SURFACE_T8], cfg.GetVector2("T8ForceRange"));
    CP2(forceRange[SURFACE_T9], cfg.GetVector2("T9ForceRange"));
    CP2(forceRange[SURFACE_S0], cfg.GetVector2("S0ForceRange"));
    CP2(forceRange[SURFACE_S1], cfg.GetVector2("S1ForceRange"));
    CP2(forceRange[SURFACE_S2], cfg.GetVector2("S2ForceRange"));
    CP2(forceRange[SURFACE_S3], cfg.GetVector2("S3ForceRange"));
    CP2(forceRange[SURFACE_S4], cfg.GetVector2("S4ForceRange"));
    SetSnd(surfaceSounds[SURFACE_R0], cfg.GetString("R0Sound"));
    SetSnd(surfaceSounds[SURFACE_R1], cfg.GetString("R1Sound"));
    SetSnd(surfaceSounds[SURFACE_R2], cfg.GetString("R2Sound"));
    SetSnd(surfaceSounds[SURFACE_R3], cfg.GetString("R3Sound"));
    SetSnd(surfaceSounds[SURFACE_R4], cfg.GetString("R4Sound"));
    SetSnd(surfaceSounds[SURFACE_T0], cfg.GetString("T0Sound"));
    SetSnd(surfaceSounds[SURFACE_T1], cfg.GetString("T1Sound"));
    SetSnd(surfaceSounds[SURFACE_T2], cfg.GetString("T2Sound"));
    SetSnd(surfaceSounds[SURFACE_T3], cfg.GetString("T3Sound"));
    SetSnd(surfaceSounds[SURFACE_T4], cfg.GetString("T4Sound"));
    SetSnd(surfaceSounds[SURFACE_T5], cfg.GetString("T5Sound"));
    SetSnd(surfaceSounds[SURFACE_T6], cfg.GetString("T6Sound"));
    ((XS&)surfaceSounds[SURFACE_T7]).Asg(cfg.GetString("T7Sound"));
    ((XS&)surfaceSounds[SURFACE_T8]).Asg(cfg.GetString("T8Sound"));
    ((XS&)surfaceSounds[SURFACE_T9]).Asg(cfg.GetString("T9Sound"));
    cfg.Close();
    char buf[8];
    itoa(stageNumber, buf, 10);
    NameStr nm(name);
    std::string& timesPath = nm;
    AppS(timesPath, "data/stagetimes");
    AppS(timesPath, buf);
    AppS(timesPath, ".ini");
    cfg.Define(g_stageTimesKeys, STAGE_TIMES_KEY_COUNT);
    cfg.Load(timesPath.c_str(), true, false, 0);
    int level = g_difficulty;
    if (g_gameMode == MODE_TIME_TRIAL || g_networkGame != 0)
        level = DIFFICULTY_INTERMEDIATE;
    int i;
    if (g_ftcRace) {
        switch (level) {
        case DIFFICULTY_NOVICE: CP3(commentTimes, cfg.GetVector3("CommentTimesFTCNovice")); break;
        case DIFFICULTY_EXPERT: CP3(commentTimes, cfg.GetVector3("CommentTimesFTCExpert")); break;
        default: CP3(commentTimes, cfg.GetVector3("CommentTimesFTCIntermediate")); break;
        }
        ConfigVector3 v;
        for (i = 0; i < 10; i++) {
            g_cpuFtcSplitKey[FTC_SPLIT_KEY_DIGIT] = (char)(i + '0');
            v = cfg.GetVector3("CPUFTCSplit0");
            switch (level) {
            case DIFFICULTY_NOVICE:
                aiBaseTimes[i] = RoundF(v.values[0] * 1000.0f);
                aiTimeSpread[i] = RoundF(v.values[0] * g_cpuGapsNovice * 1000.0f);
                break;
            case DIFFICULTY_EXPERT:
                aiBaseTimes[i] = RoundF(v.values[2] * 1000.0f);
                aiTimeSpread[i] = RoundF(v.values[2] * g_cpuGapsExpert * 1000.0f);
                break;
            default:
                aiBaseTimes[i] = RoundF(v.values[1] * 1000.0f);
                { float time = v.values[1]; time *= g_cpuGapsIntermediate; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            }
        }
    } else {
        switch (level) {
        case DIFFICULTY_NOVICE: CP3(commentTimes, cfg.GetVector3("CommentTimesNovice")); break;
        case DIFFICULTY_EXPERT: CP3(commentTimes, cfg.GetVector3("CommentTimesExpert")); break;
        default: CP3(commentTimes, cfg.GetVector3("CommentTimesIntermediate")); break;
        }
        ConfigVector3 v;
        for (i = 0; i < 10; i++) {
            g_cpuSplitKey[SPLIT_KEY_DIGIT] = (char)(i + '0');
            v = cfg.GetVector3("CPUSplit0");
            switch (level) {
            case DIFFICULTY_NOVICE:
                aiBaseTimes[i] = RoundF(v.values[0] * 1000.0f);
                { float time = v.values[0]; time *= g_cpuGapsNovice; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            case DIFFICULTY_EXPERT:
                aiBaseTimes[i] = RoundF(v.values[2] * 1000.0f);
                { float time = v.values[2]; time *= g_cpuGapsExpert; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            default:
                aiBaseTimes[i] = RoundF(v.values[1] * 1000.0f);
                { float time = v.values[1]; time *= g_cpuGapsIntermediate; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            }
        }
    }
    cfg.Close();
}

// The key tables of LoadConfig (0x4f3198, 0x4f3a80).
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
// 2026-12-24 (iteration 341): the two key names whose digit LoadConfig patches follow the tables in the original (were only declared).
char g_cpuFtcSplitKey[] = "CPUFTCSplit0";   // 0x4f3bc8
char g_cpuSplitKey[] = "CPUSplit0";         // 0x4f3bd8
