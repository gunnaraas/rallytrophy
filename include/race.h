/* Network race mode (0x481390-0x4843df): the race-mode class used for
 * network games (vtable 0x4e2440). It derives from the race-mode base class
 * of the module at 0x485bb0 (ctor) / 0x485da0 (dtor), whose layout is only
 * known as far as this module uses it. */
#ifndef RACE_H
#define RACE_H

#include <windows.h>
#include <vector>
#include <string>
#include <algorithm>
#include <math.h>
#include <string.h>

#include "car_body.h"
#include "vec3.h" // before Obstacle / AIDriver, which have Vec3 members
int BoxesOverlap(float* a0, float* b0, float* a1, float* b1, float* a2, float* b2); // boxes overlap

class Stage;
class File;
struct CarSetup {                      // the first 0x14 bytes of a Car
    int value[5];
};
class Player;
class PlayerSample;
class AiPath;
class Vec3;
// Vec3Slot stays a class of its own beside Vec3 (include/vec3.h): the same x / y / z layout and empty
// ctor / dtor, but it carries Spline (0x4a7f30, the AI driver's spline parameter block splineParams) and no operators or user copy
// constructor. The AI driver's other vectors (AIDriver, Obstacle, AiSegment::control) are Vec3.
class Vec3Slot {
public:
    Vec3Slot() {}
    Vec3Slot(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    ~Vec3Slot() {}
    float Spline(float p0, float p1, float p2, float p3); // 0x4a7f30: Catmull-Rom, x,y,z hold t,t^2,t^3
    float x;
    float y;
    float z;
};

// One tracked obstacle (another car) of the AI driver, 0xbc bytes (ctor 0x49b960, dtor 0x49b9b0;
// both compiler generated: the unwind tables list vector members at 0x00, 0x28, 0x34, 0x40, 0x4c). See analysis/range-49b630.md section 2.
struct Obstacle {
    Vec3 position;                     // 0x00
    BYTE unkc[0x14 - 0x0c];
    int valid;                         // 0x14: 1 = tracked this tick (FUN_0049ffa0)
    BYTE unk18[0x1c - 0x18];
    int leftDone;                      // 0x1c: left-hand pass already steered around (0x4a0420); cleared by FUN_0049ffa0
    int rightDone;                     // 0x20: right-hand pass already steered around
    int side;                          // 0x24: 1 = in path, 2 = left, 3 = right of the lateral axis
    Vec3 unk28, unk34, velocity, forward; // 0x28, 0x34, 0x40, 0x4c
    BYTE unk58[0x5c - 0x58];
    Vec3 corners[8];                   // 0x5c
};
// The computer-driver of a Player, 0x574 bytes, owned by Player::ai (0x1a80).
// Members of Vec3 type carry an empty ctor/dtor; their offsets come from the EH unwind tables.
class AIDriver {
public:
    AIDriver(Player* player);       // 0x49b8e0
    void Update(float dt, int local);
    void Reset();            // Reset
    void SetSkill(int rally);   // SetSkill
    ~AIDriver();                    // 0x49ba00
    void AddOpponent(Player* player) { opponents.push_back(player); }
    void Init();                    // 0x49bb80: defaults, then data/extras/ai_<car>.ini
    void ClearTick();            // per-tick clear
    void UpdateForward();            // heading from the car body
    // Path tracking and small helpers (0x49c020-0x49f7d0). docs: analysis/range-49b630.md.
    float ComputeSteer();
    void SetCarSteering(float steer);
    void SetCarPedals();
    float SteerToAxis(float steer);
    void FindNearestSegment(int full);
    float DistanceToSegment(Vec3* point, class AiSegment* segment);
    float ProportionalSteer(float unused);
    void UpdateStuck();
    int CanOvertake(Player* other);  // 0x49f1f0: 1 if own v^2*2.5 > other v^2 (1.5: local, <12 m); sets overtakeFactor
    void UpdateTractionLimits();
    void UpdateStuckState(float dt);
    void UpdateWander();
    // Defined in the other parts of the AI driver module.
    float UpdatePathTarget();
    void UpdatePedals();
    float UpdateLookAheadTarget();     // 0x49d970: target (5..36 by speed) + one spline piece ahead on the line; sets steerOffset
    float UpdatePredictedTarget();     // 0x49e3d0: line target 1.43 s ahead (speed <= 15); sets toPathPoint, predictedHalfWidth
    void CheckObstacles();
    // Opponent scan (0x49fee0-0x4a14af).
    void ScanObstacles();
    void AvoidObstacles();
    float ObstacleDistance(Obstacle* ob, Vec3* unused);
    float ObstacleSideDeviation(Obstacle* ob, Vec3* dir, int side); // 1 - cos of the angle between dir and a corner
    void BuildObstacleCorners(Obstacle* ob, class CarBody* src);
    int unk0;
    std::vector<Player*> opponents;    // 0x04
    Player* player;                    // 0x14
    float leftEdgeDist;                // 0x18: signed distance to the left edge (FUN_0049c130)
    float rightEdgeDist;               // 0x1c: signed distance to the right edge
    float trackHalfWidth;              // 0x20
    float predictedHalfWidth;          // 0x24: node-interpolated value
    float segmentPos;                  // 0x28
    float predictedSegmentPos;         // 0x2c: position along the current segment (0..1)
    // Minus the cosine of the angle between the racing line and the other vector of UpdatePathTarget; written there only.
    float unk30;                       // 0x30
    float steerOffset;                 // 0x34: steering offset
    BYTE unk38[0x3c - 0x38];
    Vec3 racingLinePoint, steerTarget, pathDirection, targetDirection, unk6c; // 0x3c..0x78 [0x48, 0x54, 0x60]
    float racingLineOffset;            // 0x78
    float pathOffset;                  // 0x7c: interpolated offset (FUN_0049c130)
    float GetTargetLineOffset() const { return targetLineOffset; }
    float targetLineOffset;            // 0x80: sideways offset of the racing line at the look-ahead / predicted point
    // unk0, unk84, unk174, unk178, unk560, unk168, unkf4 and unkfc are only cleared by the constructor and the reset, never read.
    int unk84;                         // 0x84
    float startOffset;                 // 0x88: -1000.0 after a reset
    BYTE unk8c[0x90 - 0x8c];
    // Set to 1 by ObstacleDistance, never read.
    float unk90;                       // 0x90
    // unk98 is always 0: ClearTick clears it and nothing else writes it, so the two terms that read it (added to the brake, divisor of the throttle) do nothing. unk94 is only cleared.
    float unk94, unk98, overtakeFactor, predictedOvershoot; // 0x94: cleared every tick [0x9c, 0xa0]
    BYTE unka4[0xa8 - 0xa4];
    float throttle;                    // 0xa8
    float brake;                       // 0xac
    float lastAvoidSteer;              // 0xb0
    float wheelSpin, wheelLock;        // 0xb4 [0xb8]
    int obstacleAhead, splinePhase;    // 0xbc [0xc0]
    int splineParam;                   // 0xc4
    Vec3 toRacingLine;                 // 0xc8
    Vec3 toPathPoint;                  // 0xd4
    Vec3 forward;                      // 0xe0: normalised heading of the car (y = 0)
    float curve;                       // 0xec
    // Nothing writes it; only the slow-down at the end of the path update reads it (above 1: unk98 on the brake; 1: on the throttle).
    int unkf0;                         // 0xf0
    int unkf4;                         // 0xf4
    BYTE unkf8[0xfc - 0xf8];
    int unkfc;                         // 0xfc
    // Only cleared every tick.
    int unk100;                        // 0x100
    int scanIndex;                     // 0x104: opponent index of the scan
    // Goes down by 1 every tick, unk10c is 1 after a reset and 0 after the first tick; nothing else reads them.
    int unk108;                        // 0x108: counter
    int unk10c;                        // 0x10c
    float avoidSteer;                  // 0x110
    int inStartPhase;                  // 0x114
    float lastDt;                      // 0x118: dt of the last update
    float startBlend;                  // 0x11c
    // 1.0 every tick, never read.
    float unk120;                      // 0x120
    float steerWander, throttleWander, steerWanderTarget, throttleWanderTarget; // 0x124: steering wander [0x128, 0x12c, 0x130]
    // splineParams holds (t, t^2, t^3) for Vec3Slot::Spline 0x4a7f30.
    Vec3Slot splineParams;             // 0x134
    Vec3 pathPoint, pathPointAhead;    // 0x140, 0x14c
    int stuckState;                    // 0x158: stuck state 1..4 (FUN_0049f560)
    float stuckTime;                   // 0x15c: time in the stuck state (ms)
    float stuckCooldown;               // 0x160: stuck cooldown (ms)
    // 8 after a reset, 0 with no obstacle; ScanObstacles tests it for 1, a value that nothing stores.
    int unk164;                        // 0x164
    int unk168;                        // 0x168
    int offTrack;                      // 0x16c
    int limitLookAhead;                // 0x170
    int unk174;                        // 0x174
    int unk178;                        // 0x178
    class AiSegment* lookAheadSegment; // 0x17c: the segment the steering look-ahead ends on (UpdateLookAheadTarget)
    void* curSegment;                  // 0x180: current AiSegment
    float tuning[6];                   // 0x184: BrakingEnd, BrakingHardness, BrakingStart, OversteeringStrength, SlowDownHardness, SlowDownStart
    float skill[3];                    // 0x19c: set by SetSkill
    Obstacle obstacles[5];             // 0x1a8
    int obstacleCount;                 // 0x554
    int avoidSide;                     // 0x558
    BYTE unk55c[0x560 - 0x55c];
    int unk560;                        // 0x560
    // unk564 and unk56c are copies of the two lateral distances of the last AvoidObstacles; never read.
    float unk564, forwardSpeed;        // 0x564 [0x568]
    float unk56c;                      // 0x56c
    BYTE unk570[0x574 - 0x570];        // object size 0x574
};
class Car;

#include "vec3.h"

class AiNode;
class AiSegment;

// A reset point of the stage (0x48 bytes, data/reset<N>.bin): the place a car is put back to.
struct ResetPoint {
    ResetPoint() {}
    ~ResetPoint() {}
    float rows[12];                    // 0x00: rows of the rotation (stride 0x10)
    Vec3 position;                     // 0x30
    // The last element of the matrix that begins at rows.
    float positionW;                   // 0x3c: 1.0
    const SceneTransform& Transform() const { return *(const SceneTransform*)this; } // the gate's matrix; position is its last row
    float distance;                    // 0x40: distance along the stage
    int index;                         // 0x44
};

class Stage;

#include "color.h"

#include "vec2.h"

Vec2 GetDefaultPoint();                                         // 0x439080: end of the last printed line (FontPen::end)

inline void SetQuad(Vec2* v, float left, float top, float right, float bottom)
{
    v[0].x = v[3].x = left;
    v[0].y = v[1].y = top;
    v[1].x = v[2].x = right;
    v[2].y = v[3].y = bottom;
}

class VidImage;
#define SLOTS(n) virtual void slot##n();
#undef SLOTS

#include "sprite.h"

#include "glyph_font.h"

// An entry of the records table at DAT_0056b0c8 + 0x5c30 (another module).
struct RecordEntry {
    char name[0x1e];                   // 0x00
    BYTE nationality;  // 0x1e
    char carModel;                     // 0x1f: car class
    BYTE date[0x2c - 0x20];  // 0x20
    int splits[11];                    // 0x2c: cumulative stage times, [0] = start, [10] = total
    int time;                          // 0x58
    // Accessors, as Player's; with g_screenScale as one Vec2, GameScreen1E9C::DrawRanking needs a call site here
    // (either one gives the original's std::string calls).
    int GetNationality() const { return nationality; }
    int GetCarModel() const { return carModel; }
};
// A high-score / record entry as the results code builds it (0x60 bytes).
struct ScoreRecord {
    char name[0x1e];                   // 0x00
    BYTE nationality;                  // 0x1e: player+0x20
    char carModel;                     // 0x1f: player+0x2c
    SYSTEMTIME date;                   // 0x20
    int splits[10];                    // 0x30
    int time;                          // 0x58
    float maxSpeed;                    // 0x5c
    void SetMaxSpeed(float value) { maxSpeed = value; }
};
// Highscore tables (0x133441 bytes, embedded in the game object at +0x5c30). Records are laid out as
// [group (rally class) + stage][car class 0..22][rank 0..9]; see analysis/range-48fe20.md.
class RecordTable {
public:
    RecordTable();                     // 0x48fe20
    ~RecordTable();                    // 0x48e660 (empty, folded; called out of line)
    void SetDefaults();               // 0x48fe40: fill every record with its default
    RecordEntry* GetRecordSkip3(int a, int b, int c, int d);   // 0x48ffd0: record (group a, stage b, rank c, class d) + 3
    RecordEntry* GetRecord(int a, int b, int c, int d);   // 0x490010: the same without the +3
    int InsertStageRecord(ScoreRecord* record, int a, int b);   // insert by the +0x54 time
    int InsertLapRecord(ScoreRecord* record, int a, int b);   // insert by the +0x58 time
    int InsertRallyRecord(ScoreRecord* record, int a, int mode);
    void LoadRecords(const char* file);   // load
    void Save(const char* file);   // save when dirty

    BYTE records[0x133440];            // 0x00: 23 * 10 records per (group, stage) list
    BYTE dirty;                        // 0x133440
    BYTE pad133441[3];                 // operator new size is 0x133444 (Game ctor 0x4306bf)
};
class SaveGame;                        // include/save_game.h
class ReplayFiles;                     // include/replay_files.h
// A TU that reads members includes game.h; this header only declares the class.
class Game;                            // include/game.h
extern Game* g_game;  // 0x56b0c8

// One network sample of a remote car (0x5c bytes; the first dword is its
// timestamp). Arrays of it go through the EH vector constructor iterator; the
// empty ctor folds to 0x490ad0 and the empty dtor to 0x402c90.
class PlayerSample {
public:
    PlayerSample() {}
    ~PlayerSample() {}
    int time;                          // 0x00
    BYTE controls[5];                  // 0x04: u8 car state fields (the last one is biased by 128)
    BYTE unk9[3];
    short steerRate;                   // 0x0c
    BYTE unke[0x57 - 0xe];
    BYTE remoteMask;                   // 0x57
    int ghostTime;                     // 0x58
};

// The two 32-sample rings of a Player (at Player+0x5c, 0x176c bytes);
// docs: analysis/range-48fe20.md.
class SampleBuffer {
public:
    void Reset();                      // 0x490950: write the "empty" sentinels
    int count;                         // 0x00
    int time;                          // 0x04: latest time (Reset: -5000)
    PlayerSample received[32];               // 0x08
    int lastFixTime;                   // 0xb88: time of the last position fix applied
    CarSetup lastFix;                  // 0xb8c: that fix (value[0] = time)
    int pendingCount;                  // 0xba0: samples in pending
    PlayerSample pending[32];                // 0xba4
    CarSetup newestFix;                // 0x1724: newest position fix received (value[0] = time)
    int timeTo;                        // 0x1738: time of the sample interpolated towards
    int timeFrom;                      // 0x173c: time of the sample interpolated from
    struct {
        float slope;
        float offset;
    } line[5];                         // 0x1740: slope (per ms) and offset of each interpolated field
    BYTE interpolating;                // 0x1768: interpolating (1) or extrapolating (0)
};


// A race participant (0x1a88 bytes; ctors 0x4909b0, 0x490ae0, 0x490b90,
// 0x490c30, dtor 0x490ee0). Only the fields this module touches are named.
enum PlayerKind { PLAYER_AI };
class Player {
public:
    Player(const WCHAR* name, DWORD id, int host, int local); // 0x490ae0
    Player(int id, int remote);        // 0x4909b0
    Player(int unused);                // 0x490b90: state 1
    Player(PlayerKind tag, int index); // 0x490c30: AI player from data/settings/cpuNN.ini
    ~Player();                         // 0x490ee0
    void Init();                       // 0x490fe0
    void ResetRallyProgress();
    void ClearChampionship();
    void SetName(const char* name);
    void SetGhosted(int ghost, int time);
    void SimulateStageTimes(Stage* stage);   // 0x491e20
    void UpdateAI(float dt, int local); // forwards to AIDriver::FUN_0049c020
    void ClearGhosted();
    void ResetRaceState();
    void ResetStageTimes();
    void RestoreChampionship();
    void SaveChampionship();
    class AiPath* GetAiPath();
    void QueueSample(const void* packet); // 0x491620: queue a received sample
    void ApplyReceivedSamples(int time);
    void InterpolateInput(int time);
    void CreateCar();
    int GetStageTime();
    void Lock();                       // 0x491470
    void Unlock();                     // 0x491480
    int HandleMessage(const void* data, int size); // handles one message, returns its size
    // The saved fields are read and written through accessors: SaveGame::SaveSlot / LoadSlot need their inline call sites
    // (about 20 and 50) for the original's choice of calls in the std::string operations.
    Car* GetCar() const { return car; }
    int GetNationality() const { return nationality; }
    void SetNationality(int value) { nationality = value; }
    int GetAutomaticGears() const { return automaticGears; }
    int HasFinished() const { return finished; }
    void SetAutomaticGears(int value) { automaticGears = value; }
    int GetCarModel() const { return carModel; }
    void SetCarModel(int value) { carModel = value; }
    int GetResultCount() const { return resultCount; }
    void SetResultCount(int value) { resultCount = value; }
    int GetPoints() const { return points; }
    void SetPoints(int value) { points = value; }
    int GetPlace() const { return place; }
    void SetPlace(int value) { place = value; }
    float GetMaxSpeed() const { return maxSpeed; }
    void SetMaxSpeed(float value) { maxSpeed = value; }
    int GetRank() const { return rank; }
    void SetRank(int value) { rank = value; }
    int GetStartSlot() const { return startSlot; }
    void SetStartSlot(int value) { startSlot = value; }
    int GetSavedPoints() const { return savedPoints; }
    void SetSavedPoints(int value) { savedPoints = value; }
    int GetSavedRank() const { return savedRank; }
    void SetSavedRank(int value) { savedRank = value; }
    const char* GetName() const { return name; }
    int GetResult(int i) const { return results[i]; }
    void SetResult(int i, int time) { results[i] = time; }
    int GetKind() const { return kind; }
    int GetStartSlotAssigned() const { return startSlotAssigned; }
    void SetSplitTime(int i, int time) { splitTimes[i] = time; }
    void SetActive(int value) { active = value; }
    // Inline call sites of NetRace::ServiceNetwork 0x4831c0: 28 or more after its last m_removed.resize(0) make the compiler
    // call vector::size and vector::erase there, as the original does.
    DWORD GetId() const { return id; }
    int IsHost() const { return isHost; }
    int IsLocal() const { return local; }
    int GetState() const { return state; }
    int GetAverageClockOffset() const { return averageClockOffset; }
    int GetReportedClockOffset() const { return reportedClockOffset; }
    int GetAuthFlags() const { return authFlags; }
    void SetAuthFlags(int value) { authFlags = value; }
    int* GetChallenge() { return &challenge; }
    const char* GetKeyResponse() const { return keyResponse; }

    char name[0x20];                   // 0x00
    int nationality;                   // 0x20
    int automaticGears;                // 0x24
    Car* car;                          // 0x28
    int carModel;                      // 0x2c
    int finished;                      // 0x30
    int isHost;                        // 0x34: is the session host
    int local;                         // 0x38
    DWORD id;                          // 0x3c: DPNID
    int kind;                          // 0x40: kind of player: 0 human, 1 driver on the track, 2 ghost, 3 computer, times only
    // Race time when the car became a ghost.
    int ghostTime;                     // 0x44: m_time when flagged
    int ghosted;                       // 0x48
    int lagLevel;                      // 0x4c
    int remoteMask;                    // 0x50: start slots this player cannot see
    int sampleAgeLevel;                // 0x54: class of the age of the last sample (0..2: > 250, > 450 ms), shown in the standings
    int state;                         // 0x58
    SampleBuffer samples;              // 0x5c (.time = 0x60: time of the last state received)
    CRITICAL_SECTION section;          // 0x17c8: guards the sample buffers
    union {
        struct {
            int unk17e0;               // 0x17e0
            int unk17e4;               // 0x17e4
        };
        // A MsgSetup with its two header bytes.
        BYTE setupMessage[8];          // 0x17e0: [2..7] = car appearance bytes
    };
    BYTE setupReceived;                // 0x17e8
    BYTE unk17e9[3];
    int loadProgress;                  // 0x17ec
    int ring[8];                       // 0x17f0: frame deltas
    int ringPos;                       // 0x1810
    int maxClockOffset;                // 0x1814
    int minClockOffset;                // 0x1818
    int averageClockOffset;            // 0x181c: average delay of this player's last 8 samples
    int reportedClockOffset;           // 0x1820: clock offset reported by the player
    int active;                        // 0x1824
    int leaveAnnounced;                // 0x1828
    int authFlags;                     // 0x182c: state of the network library's player check (3 = response waiting, 15 = kicked?)
    int challenge;                     // 0x1830
    int challengeHigh;                 // 0x1834
    BYTE challengeEnd;  // 0x1838
    char keyResponse[0x4f - 6];        // 0x1839: answer of the player check
    BYTE unk1882[0x1884 - 0x1882];
    int splitTimes[91];                // 0x1884: pass time per split gate ([0] = 0)
    int lapTimes[9];                   // 0x19f0: time per lap
    int timeDifference;                // 0x1a14: signed difference to the winner or the record (= splitTimes[100]; 0 = none)
    int splitsPassed;                  // 0x1a18: splits passed
    int laps;                          // 0x1a1c
    float maxSpeed;                    // 0x1a20
    int stageTimes;                    // 0x1a24: stage results, indexed by unk1a50
    int results[10];                   // 0x1a28
    int resultCount;                   // 0x1a50: entries used in unk1a28
    int points;                        // 0x1a54
    int stagePlace;                    // 0x1a58: place (1-based) in the sorted standings
    int place;                         // 0x1a5c: place (1-based) in the sorted standings
    int rank;                          // 0x1a60: championship rank
    int savedRank;                     // 0x1a64
    int savedPoints;                   // 0x1a68
    int startSlot;                     // 0x1a6c: index into Stage::starts
    int assignedStartSlot;             // 0x1a70
    int startSlotAssigned;             // 0x1a74
    BYTE unk1a78[0x1a7c - 0x1a78];     // 0x1a78
    int segmentIndex;                  // 0x1a7c: -1 after a restart
    class AIDriver* ai;             // 0x1a80: AI driver (computer players)
    float* aiTable;                    // 0x1a84: 50 floats of AI skill data (object size 0x1a88)
};

// A line of the race-mode base's standings table at 0x7b0 (0x14 bytes).
struct RaceEntry {
    class Player* player;              // +0x00
    int rank;                          // +0x04
    char time[12];                     // +0x08: "MM:SS:hh" or "+M:SS:hh"
};

// A HUD rectangle of the race-mode base (0x14 bytes; ctor 0x4390a0).
class UIRect;

// One replay save slot of the base's name menu (0x70 bytes; filled by the list of saved replays at game+0x2dd0).
struct ReplaySlot {
    const char* GetName() const { return name; }
    int IsEmpty() const { return empty; }
    char name[0x6f];                   // +0x00
    char empty;                        // +0x6f: slot unused (drawn as the "empty" text)
};

// The race-mode base class (module at 0x485bb0). 30 virtual slots.
class RaceMode {
public:
    // The wrapper's own share of the inline budget is too small for vector::size: StageSign::Step 0x40a850 calls it (0x414460).
    int CountPlayers() const { return m_players.size(); }
    RaceMode();                        // 0x485bb0
    virtual ~RaceMode();               // slot 0; 0x485da0
    virtual void Update(int dt) = 0;   // slot 1 (slots 1, 4 and 5 are pure, __purecall in the vtable)
    virtual void Lock();               // slot 2
    virtual void Unlock();             // slot 3
    virtual void PlaceAtStart(int mode) = 0;  // 0x10
    virtual void Reset(int mode) = 0;  // slot 5
    virtual void FinishRace();  // 0x18
    virtual bool HasAllResults();  // 0x1c
    virtual void SimulateStageTimes();  // 0x20
    virtual void Slot9();
    virtual void SaveSnapshots(int a, int b);  // 0x28
    virtual void RestoreSnapshots(int a, int b);  // 0x2c
    virtual void SendGrid(int newRace); // slot 12
    virtual int RespawnPlayer(Player* player);  // 0x34
    virtual int IsPlayerActive(Player* player);  // 0x38
    virtual void Draw();               // slot 15
    virtual void Slot16();
    virtual void DrawOverlay();        // slot 17
    virtual void DrawSetup(class DrawContext* context, class Camera* view); // slot 18
    virtual void DrawCars(class DrawContext* context, class Camera* view, int dt); // slot 19
    virtual void UpdateCarLighting(class DrawContext* context, class Camera* view); // slot 20
    virtual void DrawCarShadows(class DrawContext* context, class Camera* view); // slot 21
    virtual void DrawSetupExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 22
    virtual void UpdateCarLightingExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 23
    virtual void DrawCarShadowsExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 24
    virtual int IsJoined();            // slot 25
    virtual int AllFinished();         // slot 26
    virtual void SendStartTimes();     // slot 27
    virtual void SetRemovalAllowed(int value); // slot 28
    virtual void SendState(int state); // slot 29

    std::vector<Player*> m_players;            // 0x04
    std::vector<Player*> m_localPlayers;       // 0x14
    Player* m_localPlayer;             // 0x24
    void SetStage(int rally, int stage) { m_rally = rally; m_stageNumber = stage; }
    int GetRally() const { return m_rally; }
    int GetStage() const { return m_stageNumber; }
    void SetLocalPlayer(Player* player) { m_localPlayer = player; }
    int GetTime() const { return m_time; }
    int IsFrozen() const { return frozen; }
    int IsFinalStage() const { return m_finalStage; }
    Player* GetLocalPlayer() const { return m_localPlayer; }
    int IsRunEnded() const { return m_runEnded; }
    void EndRun() { m_runEnded = 1; }
    // Inferred inline call sites of RaceSession::Run / RunAttract (include/game_state.h); the names are ours.
    void SetCamera(class ViewManager* view) { m_camera = view; }
    void SetDrawContext(class DrawContext* context) { m_drawContext = (int)context; }
    int m_rally;                       // 0x28
    int m_stageNumber;                 // 0x2c
    Stage* m_stage;                    // 0x30
    class ViewManager* m_camera;       // 0x34
    int m_drawContext;                 // 0x38
    int m_time;                        // 0x3c
    volatile int running;              // 0x40: started: set once tick counter reaches 10 and unk44 is set; ends the intro
                                       // volatile: every mode's ctor/Reset/Slot4/Update and the start polls order it as a fresh load/store
    int startReady;                    // 0x44
    int held;                          // 0x48: with running clear it keeps the clock from advancing
    int frozen;                        // 0x4c: not simulating: gates the stage update
    int intro;                         // 0x50: intro/countdown phase, cleared at 1000 ms or when not running
    int m_runEnded;                    // 0x54
    Sprite* m_bars;                    // 0x58: onscreenbars.tga
    Sprite* m_barsLeft;                // 0x5c: onscreenbarleft.tga
    class LoadingScreen* m_image;      // 0x60: ImageInGame.tga
    char m_playerName[0x1e];           // 0x64: results block (FUN_004866b0)
    char m_recordName[0x1e];           // 0x82: name on the record
    const char* m_carText;             // 0xa0: GetString(0x138 + player class)
    const char* m_recordCarText;       // 0xa4: GetString(0x138 + record class)
    char m_stageTimes[10][12];         // 0xa8: this run's stage times
    char m_recordStageTimes[10][12];   // 0x120: the record's stage times
    char m_totalTime[12];              // 0x198
    char m_recordTotalTime[12];        // 0x1a4
    char m_stageDeltas[10][12];        // 0x1b0: difference per stage
    char m_totalDelta[12];             // 0x228
    int m_newRecord;                   // 0x234
    int m_replayBarHidden;             // 0x238
    int m_replayCommand;               // 0x23c
    int m_confirming;                  // 0x240
    int m_optionsOpen;                 // 0x244
    int m_finalStage;                  // 0x248
    int m_selectedItem;                // 0x24c
    Sprite* m_cursor;                  // 0x250: MouseCursor.tga
    Sprite m_replayBarMaterial;        // 0x254
    Sprite m_replaySprite;             // 0x328: replaybuttons.tga
    ReplaySlot m_slots[8];               // 0x3fc: the saved replays in the name menu
    std::string m_text;                // 0x77c
    char m_editing;                    // 0x78c: name menu: typing into m_text
    char m_caret;                      // 0x78d: caret visible
    BYTE unk78e[2];
    DWORD m_caretTime;                 // 0x790: timeGetTime of the last caret toggle
    Player* m_ghost;                   // 0x794: replay ghost
    int m_ghostVisible;                // 0x798: ghost faded in this frame
    int resultsFinal;                  // 0x79c: results are final (all players finished)
    int m_splitDelta;                  // 0x7a0: last split difference to the best other player
    int m_splitTime;                   // 0x7a4: m_time of that split
    int m_splitsShown;                 // 0x7a8
    int m_localRank;                   // 0x7ac
    RaceEntry m_entries[6];            // 0x7b0
    int standingsSplit;                // 0x828
    int entryCount;                    // 0x82c: entries at 0x7b0
    int showStandings;                 // 0x830: standings box is drawn
    std::vector<UIRect*> m_ui;         // 0x834: 7 HUD rectangles

    // Base-class methods (0x487200-0x488420).
    void ClearGhostedPlayers();               // 0x48f500
    void DrawBars();
    void DrawSplitDelta(int delta);    // 0x4884e0 (does not use this)
    void DrawBarsLeft();
    void DrawCursor(Vec2 position);
    void DrawSliderLeft(float x, float y, float w, float h, Color color, int flag);
    void DrawSliderRight(float x, float y, float w, float h, Color color, int flag);
    void DrawSliderBar(float x, float y, float w, float h, int n);
    void DrawSlider(float x, float y, int a, int b);
    void DrawWrongWay();
    void DrawPlayerStatus();
    int WaitingScreen(int unused);
    int RallySummary(int unused);      // result screen 1 (rally summary)
    int DrawStageResults(int recompute);   // stage results, sorted by stage time
    int DrawTotalResults(int sort);    // totals, sorted by total time
    void DrawNameTags(class Camera* camera);
    int PointsScreen(int award);       // 0x48b080
    int ReplayBar(int reset);       // 0x48b620
    int AwardsScreen(int unused, BYTE flags); // 0x48c7e0
    void DrawCarMessage();
    void DrawLapTimes();
    void DrawPosition();
    void DrawStandings();
    void DrawRaceTime();
    void DrawDistance();
    void DrawLapCounter();
    void UpdateSplit();
    void AddPlayer(Player* player);    // 0x485f60
    void LoadOverlays();               // 0x486240
    void BuildHud();                   // 0x48ee60
    void AttachStage(Stage* stage);
    void CreateStage(int a, int b);    // 0x486180
    void StopRecorders();
    void FreeSprites();                // 0x486590
    void DeleteStage();                // 0x486620
    void ReloadModels(int a);
    void DeleteGhost();                // 0x48dde0
    void StartSounds();
    void StopSounds();
    void UpdateSounds(int a);
    // 0x48e800 sits between RaceMode methods and is called with the RaceMode in ecx (ret 8; it never reads this).
    int GetTyreDynamicsId(int rally, int stage); // 0x48e800
    int HasDriveLights();              // 0x48e820
    int PauseMenu(int reset, int noRestart); // 0x48cf80
    int NameMenu(int reset);           // 0x48bd10
    int DrawGameOver(int unused, int variant); // 0x48cca0
    int OptionsMenu(bool init);       // 0x48d7f0
    int InGameMenu(int reset);       // 0x489300
    void AdjustVolume(int* value, int delta); // 0x48ee00: adds delta to a 0..100 volume (does not use this)
    void SubmitRecords(BYTE finished); // 0x4866b0
    void SubmitRally();                // 0x486d20
    void LoadReplay();                 // 0x48de10
    void SaveReplay(Player* player);   // 0x48e1f0
};

#pragma pack(push, 1)
struct CarState {                      // Car::GetState, 0x57 bytes
    int time;
    BYTE unk4[0x53];
};
struct CarState2 {                     // Car::GetState2, 0x14 bytes
    int time;
    BYTE unk4[0x10];
};
#pragma pack(pop)

// A line of the on-screen message log (4 entries).
struct NetMessage {
    int time;                          // +0
    char active;                       // +4
    char text[0x83];                   // +5
};

class NetRace : public RaceMode {
public:
    NetRace();                         // 0x481390
    virtual ~NetRace();                // 0x4815a0
    int IsHost() const { return m_host; } // an inline call site after push_back in AddPlayer / RemovePlayer keeps vector::insert a call there
    virtual void Lock();               // 0x4824b0
    virtual void Unlock();             // 0x4824c0
    virtual int IsPlayerActive(Player* player); // 0x483d60 [0x38]
    virtual int RespawnPlayer(Player* player); // 0x481f40 [0x34]
    virtual bool HasAllResults();      // 0x482530 [0x1c]
    virtual void DrawOverlay();        // 0x483da0
    virtual int IsJoined();            // 0x482500
    virtual int AllFinished();         // 0x483bb0
    virtual void SetRemovalAllowed(int value); // 0x4828d0
    virtual void SendStartTimes();     // 0x483c10
    virtual void SendGrid(int newRace); // 0x4825d0
    virtual void SendState(int state); // 0x482fe0
    virtual void Reset(int mode);      // 0x481860
    virtual void Update(int dt);       // 0x481940
    virtual void PlaceAtStart(int mode); // 0x481700 [0x10]
    virtual void Draw();               // 0x481fa0

    int StartSession();                // 0x4824d0
    void CloseSession();               // 0x4824f0
    void CloseLobbyAndSendGrid();
    int GetLatency(Player* player);    // 0x482580
    Player* AddPlayer(const WCHAR* name, DWORD id, int host, int local); // 0x4828e0
    void RemovePlayer(Player* player); // 0x4829e0
    void FlagAuthFailure(Player* player);
    void SendPlayerInfo();             // 0x483090
    void SendSetup(BYTE repairBody);        // 0x483130
    void SendLoadProgress(BYTE progress); // 0x483040
    void SetHost(Player* player);      // 0x482c40
    void OnReceive(Player* sender, const BYTE* data, DWORD size); // 0x482c90
    int OnMessage(const BYTE* data, int size); // 0x482ce0
    Player* FindPlayer(DWORD id)
    {
        for (unsigned int i = 0; i < m_players.size(); i++) {
            if (id == m_players[i]->id) {
                return m_players[i];
            }
        }
        return 0;
    }
    int GetHostState();                // 0x4831b0
    static char* RandomName(int length); // 0x483930
    void ClearMessages();              // 0x483db0
    void UpdateMessages();             // 0x483de0
    void DrawEntry(float x, float y, int kind); // 0x484190
    void BuildStandings();
    void ServiceNetwork();             // 0x4831c0
    void UpdateGhostedPlayers();
    void QueueRemoval(int value);      // 0x482a40
    void SendUpdate();                 // 0x4839a0
    void DrawPingIcons();
    void DrawMessages();               // 0x483f60

    volatile int hostState;            // 0x844: host's state; written by OnMessage on the DirectPlay thread
    int localState;                    // 0x848
    int m_host;                        // 0x84c
    int removalAllowed;                // 0x850
    int hostChanged;                   // 0x854
    int challengeReceived;             // 0x858
    volatile int statesChanged;        // 0x85c: volatile like hostState: set in SetHost / AddPlayer / OnMessage, all called by NetSession::OnPeerMessage on the DirectPlay thread
    volatile int playerInfoChanged;    // 0x860: volatile, as statesChanged (AddPlayer stores it before it loads m_host)
    int startTimesSent;                // 0x864
    int lastStateSend;                 // 0x868
    int lastExtendedSend;              // 0x86c
    int syncAdjust;                    // 0x870
    int lastClockSend;                 // 0x874
    DWORD startStamp;                  // 0x878
    int startPending;                  // 0x87c
    int lastSentStage;                 // 0x880
    Player* m_hostPlayer;              // 0x884
    CRITICAL_SECTION m_lock;           // 0x888
    std::vector<Player*> m_removed;            // 0x8a0
    std::vector<int> unk8b0;           // 0x8b0
    std::vector<int> removeQueue;             // 0x8c0
    int frameDeltaCount;               // 0x8d0
    int frameDeltaPos;                 // 0x8d4
    int frameDeltas[8];                // 0x8d8
    Sprite* m_pingSprite;              // 0x8f8: data/menu/pingindicators.tga
    NetMessage m_messages[4];          // 0x8fc
    int m_nextMessage;                 // 0xb1c
};


// Replay race mode (vtable 0x4e2690, module 0x48f130): plays back a recorded
// race. m_data is a buffer read from the replay file (Load).
class ReplayRace : public RaceMode {
public:
    ReplayRace();                      // 0x48f130
    virtual ~ReplayRace();             // 0x48f180
    virtual void Update(int dt);       // 0x48f2e0
    virtual void PlaceAtStart(int mode); // 0x48f1b0 [0x10]
    virtual void Reset(int mode);      // 0x48f260
    virtual int RespawnPlayer(Player* player); // 0x48f5f0 [0x34]
    void Load(File* file);             // 0x48f600

    int tickCount;                     // 0x844
    BYTE* m_data;                      // 0x848
};

// Race mode against a recorded ghost (vtable 0x4e2708, ctor 0x48f6c0).
class GhostRace : public RaceMode {
public:
    GhostRace();                       // 0x48f6c0
    virtual ~GhostRace();              // 0x48f710
    virtual void Update(int dt);       // 0x48f760
    virtual void PlaceAtStart(int mode); // 0x48f8d0 [0x10]
    virtual void Reset(int mode);      // 0x48f9e0
    virtual void SimulateStageTimes(); // 0x48fa60 [0x20]
    virtual void SaveSnapshots(int a, int b); // 0x48fd30 [0x28]
    virtual void RestoreSnapshots(int a, int b); // 0x48fd90 [0x2c]
    virtual void Draw();               // 0x48faa0
    void UpdateStandings();               // 0x48fb10: rebuilds the standings around the local player

    int tickCount;                     // 0x844
    int splitTime;                     // 0x848: time of the reference split
};
// Single-player race mode (0x4807d0-0x48138f, vtable 0x4e23ac).
class SingleRace : public RaceMode {
public:
    SingleRace();                      // 0x4807d0
    virtual ~SingleRace();             // 0x480820
    virtual void Update(int dt);       // 0x480a50
    virtual void PlaceAtStart(int mode); // 0x480830 [0x10]
    virtual void Reset(int mode);      // 0x4809d0
    virtual void FinishRace();         // 0x480ce0 [0x18]
    virtual void SendGrid(int newRace); // 0x4811c0
    virtual int RespawnPlayer(Player* player); // 0x481160 [0x34]
    virtual void Draw();               // 0x481120
    void SetTyreDynamics(int value);   // 0x4811b0

    int tyreDynamics;                  // 0x844
    int warmupTicks;                   // 0x848: ticks since the start, running at 10 and canStart
};

extern int g_sortedPlayerCount;               // players sorted by stage time [0x565490]
extern Player* g_sortedPlayers[];  // 0x565494
void FormatTime(int time, char* text);      // 0x4821d0: "MM:SS:hh"
void FormatTimeDelta(int time, char* text); // 0x4822b0: "+M:SS:hh", leading zeros dropped
// Race session loop state (0x493650).
extern int g_raceLoopTime;               // accumulated race-loop time (ms) [0x56b0d0]

#include "view_object.h"

#include "tri_collector.h"

// The 0x254-byte camera of the race session, the chase/replay camera of a Car (ctor 0x456490, vtable 0x4e1b74).
// Map: analysis/range-4563e0.md section 1.3. The camera presets (CameraPreset, include/camera_preset.h) live in a static
// table. Fields 0x1cc..0x253 are named here; the vector at 0x220 is an inlined std::vector<int>::reserve(0x400) buffer.
class ViewManager : public Camera {
public:
    ViewManager();                     // 0x456490
    virtual ~ViewManager();            // 0x456620 (slot 0: scalar deleting destructor 0x456600)
    void SelectView(int view);       // 0x456780: select the camera view (-1 = automatic)
    void SetTarget(Car* car, Stage* stage); // 0x456660: SetTarget
    void PlaceCamera();               // 0x4566e0: PlaceCamera
    void SetInCarCamera(void* hoodPosition); // 0x458150: ignores this; argument = car's hood position (Vec3): sets presets[6]
    // The other M1 members (src/view_manager.cpp)
    void UpdateFollowCamera(float dt);       // 0x456820: follow step, every 4 ms car step (Car::Update)
    void UpdateZone();               // 0x4569e0: zone scan
    void UpdatePose(float dt);         // 0x456b10: full camera step (Car::EndFrame passes the frame time; PlaceCamera 0x4566e0 passes 0)
    void GetPresetPosition(float* look, float* eye); // 0x4578c0: preset offsets of the view; look = point looked at, eye = camera position
    Car* target;                       // 0x1cc: the followed Car
    Stage* stage;                      // 0x1d0
    int view;                          // 0x1d4: camera preset 0..8 (6 = hood, 7 = bumper, 8 = cockpit; automatic selection is autoZone)
    int candidateFrames;               // 0x1d8: frames the zone has been confirmed
    BYTE localPlayer;                  // 0x1dc: the followed player is local
    BYTE unk1dd[3];
    int reset;                         // 0x1e0: UpdatePose then clears hasPrevious (ctor 1)
    int autoZone;                      // 0x1e4: automatic zone-driven camera selection
    Camera* zone;                      // 0x1e8: current camera zone (Stage::FindCameraZone 0x414870)
    Camera* candidateZone;             // 0x1ec: candidate zone
    Vec3 look;                         // 0x1f0: the point looked at (empty destructors: EH states 1-4 of the constructor)
    Vec3 eye;                          // 0x1fc: the camera position
    Vec3 smoothLook;                   // 0x208: point looked at relative to the car, smoothed
    Vec3 smoothEye;                    // 0x214: camera position relative to the car, smoothed
    TriCollector buffer;               // 0x220: reserve(0x400) by the ctor; the limit 0x11 is at 0x250
};

#include "draw_context.h"

// The 0x7c-byte control state of the followed car (ctor 0x458700): include/car_input.h.
#include "car_input.h"


#include "load_screen.h"

// The in-race game-loop object embedded in Game at +0x139080 (0x491fb0-0x4952af).
// Name is a guess. original: ctor 0x4304d5 (in Game ctor 0x4303e0).
class RaceSession {
public:
    RaceSession();                     // 0x491fb0
    ~RaceSession();                    // 0x48e660 (empty, folded; called out of line)
    void Shutdown();                   // 0x492060
    void EmptyStub();                  // 0x48e660 (empty, folded)
    void CreateCountdown();            // 0x492090: lazily builds the CountDown sprite
    void DestroyCountdown();           // 0x492190
    void RecordStageProgress();        // 0x494c80
    void UpdateViewport(int keep);     // 0x494f00 (thiscall, ret 4)
    void PickBestPlayer();             // 0x495000
    void DrawCountdown(RaceMode* mode); // 0x495080 (thiscall, ret 4)
    int RaceLoop(int demo);                 // 0x493650: the per-frame race loop (thiscall, ret 4)
    void HandleCameraKeys(ViewManager* view, int demo); // 0x494d00 (thiscall, ret 8)
    int Run(RaceMode* mode, int demo, BYTE a, BYTE b); // 0x4921d0 (thiscall, ret 0x10)
    int RunAttract(RaceMode* mode);    // 0x492e40 (thiscall, ret 4)

    Sprite* m_countdown;               // 0x00: CountDown.tga overlay
    RaceMode* m_mode;                  // 0x04
    Stage* m_stage;                    // 0x08
    DrawContext* m_drawContext;        // 0x0c: 0x194-byte object (ctor 0x4b7a40)
    ViewManager* m_view;               // 0x10
    int m_followed;                    // 0x14: index of the followed player
    BYTE m_paused;                     // 0x18
    BYTE m_lastStage;                  // 0x19
    BYTE m_lastRally;                  // 0x1a
    BYTE m_raceOver;                   // 0x1b
    Car* m_car;                        // 0x1c
    BYTE m_videoOut;                   // 0x20
    BYTE m_pad21[3];
    int m_fps;                         // 0x24: VideoOutFps (data/settings/video.ini)
    // Always 0: the constructor clears it, Shutdown deletes it, nothing stores an image.
    VidImage* m_unk28;                 // 0x28
    // Set to 1 by the constructor, never read.
    BYTE m_unk2c;                      // 0x2c
    BYTE m_pad2d[3];
    int m_demo;                        // 0x30
    CarInput* m_input;                 // 0x34
};


// AI racing line (0x49f910-0x49fedf, nodes 0x4a14e0, segments 0x4a1530), loaded
// from "<stage>.ai". Owned by Stage+0x1368. Non-polymorphic.
// The node's position (0x00, read from the file as 12 bytes) is a Vec3 member (the segment start of FUN_004b3dd0, an
// operand of Vec3::operator- 0x414330). A Vec3 base gives the same code but moves the LoadConfig 0x411600 symbol-count tie.
class AiNode {                         // 0x30 bytes
public:
    AiNode();                          // 0x4a14e0
    ~AiNode();                         // empty; folded with 0x48e660 (called, never inlined)
    Vec3 position;                     // 0x00
    BYTE unkc[0x1c - 0xc];
    // Never read.
    int unk1c;                         // 0x1c: 200
    int index;                         // 0x20
    float halfWidth;                   // 0x24: half width, 4.25
    // An angle 0 .. 2 pi in the files; loaded and never read.
    float heading;                     // 0x28
    float offset;                      // 0x2c
};
class AiSegment {                      // 0x98 bytes
public:
    AiSegment(int unused);             // 0x4a1530
    ~AiSegment();                      // 0x4a15e0
    AiNode* startNode;                 // 0x00: start node
    AiNode* endNode;                   // 0x04: end node
    // Tested for not 0 only; some files hold other values than 1.
    int brakingAllowed;                // 0x08
    // Set by AiPath, never read.
    int unkc;                          // 0x0c: 2
    BYTE unk10[4];
    float curve;                       // 0x14
    BYTE unk18[4];
    int index;                         // 0x1c
    BYTE unk20[8];
    // The two corner points of the segment (subtracted with Vec3::operator- 0x414330).
    Vec3 control[2];                   // 0x28, 0x34
    float offsetControl0;              // 0x40
    float offsetControl1;              // 0x44
    Vec2 unk48[2];                     // 0x48
    Vec2 unk58[2];                     // 0x58
    Vec3 unk68[4];                     // 0x68..0x98
};
class AiPath {                         // 0x54 bytes
public:
    AiPath();                          // 0x49f910
    ~AiPath();                         // 0x49f9e0
    void Load(const char* path);       // 0x49faf0 (thiscall, ret 4)
    void LinkSegments();               // 0x49fd50
    void ClearSegments();              // 0x49fdf0
    AiSegment* At(int i);              // 0x49fe70 (wraps around)
    std::vector<AiNode*> m_nodes;      // 0x00
    std::vector<AiSegment*> m_segments; // 0x10
    std::vector<int> unk20;            // 0x20: freed in the destructor only
    std::vector<int> unk30;            // 0x30: freed in the destructor only
    // unk40 is never written, unk44 never read.
    int unk40;                         // 0x40
    int unk44;                         // 0x44: -1
    BYTE unk48[0x54 - 0x48];
};

#endif
