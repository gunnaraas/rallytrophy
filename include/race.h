// The classes of a race: AI driver, players, record tables, race modes, race camera (ViewManager), race loop
// (RaceSession) and AI racing line.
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
// Returns 1 if two oriented boxes overlap. a is the first box, b the second: 0 = the box (10 floats: min, max, center
// and radius of its sphere), 1 = rotation, 2 = position.
int BoxesOverlap(float* a0, float* b0, float* a1, float* b1, float* a2, float* b2);

class Stage;
class File;
struct CarSetup {                      // the first 0x14 bytes of a Car
    int value[5];
};
class Player;
class PlayerSample;
class AiPath;
class Vec3;
// The AI driver's spline parameter block. It has the layout of Vec3 but must stay a separate class, without operators
// or a copy constructor.
class Vec3Slot {
public:
    Vec3Slot() {}
    Vec3Slot(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    ~Vec3Slot() {}
    float Spline(float p0, float p1, float p2, float p3); // 0x4a7f30: Catmull-Rom; x, y, z hold t, t^2, t^3
    float x;
    float y;
    float z;
};

// Another car that the AI driver tracks, 0xbc bytes.
struct Obstacle {
    Vec3 position;                     // 0x00
    BYTE unkc[0x14 - 0x0c];
    int valid;                         // 0x14: 1 = tracked this tick (AIDriver::ScanObstacles)
    BYTE unk18[0x1c - 0x18];
    int leftDone;                      // 0x1c: already steered around on the left-hand side
    int rightDone;                     // 0x20: right-hand pass already steered around
    int side;                          // 0x24: 1 = in path, 2 = left, 3 = right of the lateral axis
    Vec3 unk28, unk34, velocity, forward; // 0x28, 0x34, 0x40, 0x4c
    BYTE unk58[0x5c - 0x58];
    Vec3 corners[8];                   // 0x5c
};
// The computer driver of a Player, 0x574 bytes, owned by Player::ai.
class AIDriver {
public:
    AIDriver(Player* player);       // 0x49b8e0
    void Update(float dt, int local);
    void Reset();            // 0x49ba70: clears the state between races
    void SetSkill(int rally);   // 0x49f790: copies the row of g_aiSkillOffsets for the rally (0..4)
    ~AIDriver();                    // 0x49ba00
    void AddOpponent(Player* player) { opponents.push_back(player); }
    void Init();                    // 0x49bb80: defaults, then data/extras/ai_<car>.ini
    void ClearTick();            // 0x49bf50: clears the values of one tick
    void UpdateForward();            // heading from the car body
    // Path tracking and small helpers.
    float ComputeSteer();
    void SetCarSteering(float steer);
    void SetCarPedals();
    float SteerToAxis(float steer);
    void FindNearestSegment(int full);
    float DistanceToSegment(Vec3* point, class AiSegment* segment);
    float ProportionalSteer(float unused);
    void UpdateStuck();
    int CanOvertake(Player* other);  // 0x49f1f0: 1 if own v^2 * 2.5 > other v^2; sets overtakeFactor
    void UpdateTractionLimits();
    void UpdateStuckState(float dt);
    void UpdateWander();
    // Defined in the other source files of the AI driver.
    float UpdatePathTarget();
    void UpdatePedals();
    // 0x49d970: sets the target point 5..36 m (by speed) ahead on the racing line, and steerOffset
    float UpdateLookAheadTarget();
    // 0x49e3d0: target on the line 1.43 s ahead (speed <= 15); sets toPathPoint, predictedHalfWidth
    float UpdatePredictedTarget();
    void CheckObstacles();
    // The scan for opponents.
    void ScanObstacles();
    void AvoidObstacles();
    float ObstacleDistance(Obstacle* ob, Vec3* unused);
    // 1 - cos of the angle, at the own front corner, between dir and the line to the outermost corner of the obstacle
    // on that side.
    float ObstacleSideDeviation(Obstacle* ob, Vec3* dir, int side);
    void BuildObstacleCorners(Obstacle* ob, class CarBody* src);
    int unk0;
    std::vector<Player*> opponents;    // 0x04
    Player* player;                    // 0x14
    float leftEdgeDist;                // 0x18: signed distance to the left edge (UpdatePathTarget)
    float rightEdgeDist;               // 0x1c: signed distance to the right edge
    float trackHalfWidth;              // 0x20: half width of the track at the car
    float predictedHalfWidth;          // 0x24: track half width at the predicted point
    float segmentPos;                  // 0x28: position of the car along its segment (0..1)
    float predictedSegmentPos;         // 0x2c: the same for the predicted point (UpdatePredictedTarget)
    // Minus the dot product of the normalized racingLinePoint (a position, not a direction) and the unit direction from
    // the car to it. Never read.
    float unk30;                       // 0x30
    float steerOffset;                 // 0x34: sine of the angle from the heading to the direction of steerTarget
    BYTE unk38[0x3c - 0x38];
    Vec3 racingLinePoint, steerTarget, pathDirection, targetDirection, unk6c; // 0x3c..0x78 [0x48, 0x54, 0x60]
    float racingLineOffset;            // 0x78: sideways offset of racingLinePoint, a copy of pathOffset
    float pathOffset;                  // 0x7c: sideways offset of the racing line from the middle, at the car
    float GetTargetLineOffset() const { return targetLineOffset; }
    float targetLineOffset;            // 0x80: sideways offset of the racing line at the look-ahead / predicted point
    // unk0, unk84, unk174, unk178, unk560, unk168, unkf4 and unkfc are only cleared by the constructor and the reset.
    int unk84;                         // 0x84
    // 0x88: sideways offset in the start phase, -1000.0 = not chosen yet; then 2..3 m to the nearer edge's side
    float startOffset;
    BYTE unk8c[0x90 - 0x8c];
    // Set to 1 by ObstacleDistance, never read.
    float unk90;                       // 0x90
    // unk94 is only cleared. unk98 is always 0, so the two terms that read it (added to the brake, divisor of the
    // throttle) do nothing. overtakeFactor divides the throttle. predictedOvershoot is the distance by which the car
    // misses the path point one second ahead, less the half width.
    float unk94, unk98, overtakeFactor, predictedOvershoot; // 0x94 [0x98, 0x9c, 0xa0], all cleared every tick
    BYTE unka4[0xa8 - 0xa4];
    float throttle;                    // 0xa8
    float brake;                       // 0xac
    float lastAvoidSteer;              // 0xb0
    float wheelSpin, wheelLock;        // 0xb4 [0xb8]
    int obstacleAhead, splinePhase;    // 0xbc [0xc0]
    int splineParam;                   // 0xc4: UpdatePathTarget's t cut to an int: 0 except at the end of a piece
    Vec3 toRacingLine;                 // 0xc8
    Vec3 toPathPoint;                  // 0xd4
    Vec3 forward;                      // 0xe0: normalized heading of the car (y = 0)
    float curve;                       // 0xec: AiSegment::curve of the current / predicted segment
    // Never written, not even by the constructor. UpdatePedals reads it: above 1 it adds unk98 to the brake, at 1 it
    // divides the throttle by unk98. unk98 is 0, so neither has an effect.
    int unkf0;                         // 0xf0
    int unkf4;                         // 0xf4
    BYTE unkf8[0xfc - 0xf8];
    int unkfc;                         // 0xfc
    // Only cleared every tick.
    int unk100;                        // 0x100
    int scanIndex;                     // 0x104: opponent index of the scan
    // unk108 goes down by 1 every tick, unk10c is 1 after a reset and 0 after the first tick. Nothing else reads them.
    int unk108;                        // 0x108: counter
    int unk10c;                        // 0x10c
    float avoidSteer;                  // 0x110
    int inStartPhase;                  // 0x114: 1 for the first 10 s of the race
    float lastDt;                      // 0x118: dt of the last update
    float startBlend;                  // 0x11c: race time / 10000 ms: blends startOffset into the racing line
    // 1.0 every tick, never read.
    float unk120;                      // 0x120
    // 0x124 [0x128, 0x12c, 0x130]: random wander of steering and throttle, and the values they move to
    float steerWander, throttleWander, steerWanderTarget, throttleWanderTarget;
    // (t, t^2, t^3) for Vec3Slot::Spline.
    Vec3Slot splineParams;             // 0x134
    Vec3 pathPoint, pathPointAhead;    // 0x140, 0x14c
    int stuckState; // 0x158: 0 driving, 1 airborne, 2 on the body, 3 slow off track, 4 on a reset surface
    float stuckTime;                   // 0x15c: ms stuck; at g_resetTime the car is put back (states 1..3)
    float stuckCooldown;               // 0x160: ms until the next test, 1000 after a car was put back
    // 8 after a reset, 0 with no obstacle. ScanObstacles tests it for 1, a value that nothing stores.
    int unk164;                        // 0x164
    int unk168;                        // 0x168
    int offTrack;                      // 0x16c
    int limitLookAhead;                // 0x170
    int unk174;                        // 0x174
    int unk178;                        // 0x178
    class AiSegment* lookAheadSegment; // 0x17c: the segment the steering look-ahead ends on (UpdateLookAheadTarget)
    void* curSegment;                  // 0x180: AiSegment* the car is on
    // BrakingEnd, BrakingHardness, BrakingStart, OversteeringStrength, SlowDownHardness, SlowDownStart.
    float tuning[6];                   // 0x184: the ini values named below
    float skill[3];                    // 0x19c: added to predictedOvershoot, SlowDownStart, OversteeringStrength
    Obstacle obstacles[5];             // 0x1a8
    int obstacleCount;                 // 0x554
    int avoidSide;                     // 0x558: side of the last pass: 1 left, 2 right, 0 after a reset
    BYTE unk55c[0x560 - 0x55c];
    int unk560;                        // 0x560
    // Never read: the cosines between the direction to the path point and the last direction tried to the right and
    // left.
    float unk564, forwardSpeed;        // 0x564 (right) [0x568: speed along the own heading, m/s]
    float unk56c;                      // 0x56c (left)
    BYTE unk570[0x574 - 0x570];        // object size 0x574
};
class Car;

#include "vec3.h"

class AiNode;
class AiSegment;

// A reset point of the stage (0x48 bytes, data/reset<N>.bin): where a car is put back.
struct ResetPoint {
    ResetPoint() {}
    ~ResetPoint() {}
    float rows[12];                    // 0x00: rows of the rotation (stride 0x10)
    Vec3 position;                     // 0x30
    // The last element of the matrix that begins at rows.
    float positionW;                   // 0x3c: 1.0
    // the matrix; position is its last row
    const SceneTransform& Transform() const { return *(const SceneTransform*)this; }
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
#include "loading_screen.h"

#include "glyph_font.h"

// A record of RecordTable, as the screens read it.
struct RecordEntry {
    char name[0x1e];                   // 0x00
    BYTE nationality;  // 0x1e: country
    char carModel;                     // 0x1f: car class
    BYTE date[0x2c - 0x20];  // 0x20
    int splits[11];                    // 0x2c: [1..10] = time at split (ms); [0] is the end of date
    int time;                          // 0x58: lap or rally time (ms)
    // Accessors, as in Player.
    int GetNationality() const { return nationality; }
    int GetCarModel() const { return carModel; }
};
// A high-score / record entry as the results code builds it (0x60 bytes).
struct ScoreRecord {
    char name[0x1e];                   // 0x00
    BYTE nationality;                  // 0x1e: player+0x20
    char carModel;                     // 0x1f: player+0x2c
    SYSTEMTIME date;                   // 0x20
    int splits[10];                    // 0x30: cumulative times at the ten splits (ms); the last one is the stage time
    int time;                          // 0x58: lap or rally time (ms), 0 for a stage record
    float maxSpeed;                    // 0x5c
    void SetMaxSpeed(float value) { maxSpeed = value; }
};
// High score tables (0x133441 bytes, embedded in the game object at +0x5c30). Records are indexed [list][car model, 0 =
// all cars][rank 0..9]. Rally 0 has 13 lists, the others 11: three lists of rally times (by enum Difficulty, network
// games in the third), then one per stage.
class RecordTable {
public:
    RecordTable();                     // 0x48fe20
    ~RecordTable();                    // 0x48e660
    void SetDefaults();               // 0x48fe40: fill every record with its default
    RecordEntry* GetStageRecord(int rally, int stage, int rank, int car); // 0x48ffd0: counted from 0; car 0 = all cars
    // 0x490010: rally a, list b (0..2 = rally times), rank c, car model d
    RecordEntry* GetRecord(int a, int b, int c, int d);
    int InsertStageRecord(ScoreRecord* record, int a, int b);   // 0x490050: by splits[9]; 1 = new best of all cars
    int InsertLapRecord(ScoreRecord* record, int a, int b);   // 0x4901b0: by time; 1 = new best of all cars
    int InsertRallyRecord(ScoreRecord* record, int a, int mode); // 0x490310: by time, into the rally list `mode` (0..2)
    void LoadRecords(const char* file);   // load
    void Save(const char* file);   // save when dirty

    BYTE records[0x133440];            // 0x00: 57 lists of 23 * 10 records
    BYTE dirty;                        // 0x133440
    BYTE pad133441[3];                 // operator new size is 0x133444 (Game ctor 0x4306bf)
};
class SaveGame;                        // include/save_game.h
class ReplayFiles;                     // include/replay_files.h
// Include game.h to read members of Game.
class Game;                            // include/game.h
extern Game* g_game;  // 0x56b0c8

// One network sample of a remote car (0x5c bytes, starts with its time stamp).
class PlayerSample {
public:
    PlayerSample() {}
    ~PlayerSample() {}
    int time;                          // 0x00
    BYTE controls[5];                  // 0x04: throttle, brake, hand brake, clutch (* 255), steering (* 127 + 128)
    BYTE unk9[3];
    short steerRate;                   // 0x0c
    BYTE unke[0x57 - 0xe];
    BYTE remoteMask;                   // 0x57: Player::remoteMask of the sender
    int ghostTime;                     // 0x58: the sender's Player::ghostTime
};

// The two 32-sample rings of a Player (at Player+0x5c, 0x176c bytes).
class SampleBuffer {
public:
    void Reset();                      // 0x490950: write the "empty" sentinels
    int count;                         // 0x00: samples in received
    int time;                          // 0x04: time of the last sample applied to the car (Reset: -5000)
    PlayerSample received[32];               // 0x08
    int lastWearTime;                  // 0xb88: time of the last wear packet applied (Car::SetWear)
    CarSetup lastWear;                 // 0xb8c: copy of newestWear taken by ApplyReceivedSamples
    int pendingCount;                  // 0xba0: samples in pending
    PlayerSample pending[32];                // 0xba4
    CarSetup newestWear;               // 0x1724: newest wear packet received (value[0] = time, then CarWearData)
    int timeTo;                        // 0x1738: time of the later sample; when extrapolating, of the older one
    int timeFrom;                      // 0x173c: time of the sample the line starts from
    struct {
        float slope;
        float offset;
    } line[5];                         // 0x1740: slope (per ms) and offset of each interpolated field
    BYTE interpolating;                // 0x1768: interpolating (1) or extrapolating (0)
};


// A participant of a race (0x1a88 bytes).
enum PlayerKind { PLAYER_AI };
class Player {
public:
    Player(const WCHAR* name, DWORD id, int host, int local); // 0x490ae0
    Player(int id, int remote);        // 0x4909b0: remote = 1 makes a ghost (kind 2)
    Player(int unused);                // 0x490b90: kind 1
    Player(PlayerKind tag, int index); // 0x490c30: AI player from data/settings/cpuNN.ini
    ~Player();                         // 0x490ee0
    void Init();                       // 0x490fe0
    void ResetRallyProgress();
    void ClearChampionship();
    void SetName(const char* name);
    void SetGhosted(int ghost, int time);
    void SimulateStageTimes(Stage* stage);   // 0x491e20
    void UpdateAI(float dt, int local); // calls AIDriver::Update; local = 1 only follows the path and does not drive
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
    // SaveGame::SaveSlot and LoadSlot need these accessors for the match.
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
    // The number of inline calls here matters for the match of NetRace::ServiceNetwork.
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
    int kind;                          // 0x40: 0 human, 1 driver on the track, 2 ghost, 3 computer, times only
    // Race time when the car became a ghost, -60000 = it isn't one.
    int ghostTime;                     // 0x44
    int ghosted;                       // 0x48
    int lagLevel;                      // 0x4c: 1 = no sample for 300 ms, 2 = for 500 ms (car stands still)
    int remoteMask;                    // 0x50: bit (startSlot - 1) per car that lags in this player's game
    int sampleAgeLevel;                // 0x54: age of the last sample: 0, 1 (> 250 ms), 2 (> 450 ms)
    int state; // 0x58: 1 not ready, 2 ready, 3 leaving lobby or driven, 4 loading, 5 awaiting start
    SampleBuffer samples;              // 0x5c (.time = 0x60: time of the last sample applied)
    CRITICAL_SECTION section;          // 0x17c8: guards the sample buffers
    union {
        struct {
            int unk17e0;               // 0x17e0
            int unk17e4;               // 0x17e4
        };
        // The last MsgSetup with its two header bytes.
        BYTE setupMessage[8];          // 0x17e0: [2..6] = tires, gearing, suspension, balance, steering; [7] = repair
    };
    BYTE setupReceived;                // 0x17e8
    BYTE unk17e9[3];
    int loadProgress;                  // 0x17ec: per cent
    int ring[8];                       // 0x17f0: race time minus sample time of the last 8 new samples (ms)
    int ringPos;                       // 0x1810
    int maxClockOffset;                // 0x1814: largest value put in ring, never read
    int minClockOffset;                // 0x1818: smallest value put in ring, never read
    int averageClockOffset;            // 0x181c: mean of ring
    int reportedClockOffset;           // 0x1820: clock offset reported by the player
    int active;                        // 0x1824
    int leaveAnnounced;                // 0x1828: 0 = the message log still has to say that the player left
    int authFlags; // 0x182c: host's check: 0 none, 1 sent, 3 answered, 7 passed to library, 15 failed
    int challenge;                     // 0x1830: the first four of the 8 challenge letters
    int challengeHigh;                 // 0x1834: the last four
    BYTE challengeEnd;  // 0x1838: 0, ends the text
    char keyResponse[0x4f - 6];        // 0x1839: answer of the player check
    BYTE unk1882[0x1884 - 0x1882];
    int splitTimes[91];                // 0x1884: race time per split (remote player: [0] counts samples)
    int lapTimes[9];                   // 0x19f0: time per lap
    int timeDifference;                // 0x1a14: signed difference to the winner or the record, 0 = none
    int splitsPassed;                  // 0x1a18: splits passed
    int laps;                          // 0x1a1c
    float maxSpeed;                    // 0x1a20
    int stageTimes;                    // 0x1a24: first of the stage times: (&stageTimes)[stage number 1..10]
    int results[10];                   // 0x1a28
    int resultCount;                   // 0x1a50: number of the last stage with a result
    int points;                        // 0x1a54
    int stagePlace;                    // 0x1a58: place (1-based) in the stage results
    int place;                         // 0x1a5c: place (1-based) in the stage results, then in the rally totals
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

// A line of the standings table of RaceMode (0x14 bytes).
struct RaceEntry {
    class Player* player;              // +0x00
    int rank;                          // +0x04
    char time[12];                     // +0x08: "MM:SS:hh" or "+M:SS:hh"
};

// A HUD rectangle of RaceMode (0x14 bytes).
class UIRect;

// A replay save slot of the name menu (0x70 bytes, filled by ReplayFiles::Load).
struct ReplaySlot {
    const char* GetName() const { return name; }
    int IsEmpty() const { return empty; }
    char name[0x6f];                   // +0x00
    char empty;                        // +0x6f: slot unused (drawn as the "empty" text)
};

// The base class of the race modes: NetRace, ReplayRace, GhostRace and SingleRace.
class RaceMode {
public:
    // StageSign::Step must call this rather than vector::size for the match.
    int CountPlayers() const { return m_players.size(); }
    RaceMode();                        // 0x485bb0
    virtual ~RaceMode();               // slot 0; 0x485da0
    virtual void Update(int dt) = 0;   // slot 1 (slots 1, 4 and 5 are pure)
    virtual void Lock();               // slot 2
    virtual void Unlock();             // slot 3
    virtual void PlaceAtStart(int replay) = 0;  // 0x10
    virtual void Reset(int replay) = 0;  // slot 5
    virtual void FinishRace();  // 0x18
    virtual bool HasAllResults();  // 0x1c
    virtual void SimulateStageTimes();  // 0x20
    virtual void Slot9();              // slot 9: empty in every class
    virtual void SaveSnapshots(int a, int b);  // 0x28: a = snapshot slot, b = also inactive players (GhostRace only)
    virtual void RestoreSnapshots(int a, int b);  // 0x2c: as SaveSnapshots
    virtual void AssignStartSlots(int newRace); // slot 12
    virtual int RespawnPlayer(Player* player);  // 0x34
    virtual int IsPlayerActive(Player* player);  // 0x38
    virtual void Draw();               // slot 15
    virtual void Slot16();             // slot 16: empty in every class
    virtual void DrawOverlay();        // slot 17
    virtual void DrawSetup(class DrawContext* context, class Camera* view); // slot 18
    virtual void DrawCars(class DrawContext* context, class Camera* view, int dt); // slot 19
    virtual void UpdateCarLighting(class DrawContext* context, class Camera* view); // slot 20
    virtual void DrawCarShadows(class DrawContext* context, class Camera* view); // slot 21
    virtual void DrawSetupExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 22
    virtual void UpdateCarLightingExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 23
    virtual void DrawCarShadowsExcept(class DrawContext* context, class Camera* view, Car* skip); // slot 24
    virtual int IsJoined();            // slot 25
    virtual int AllLoaded();           // slot 26: in a network game, every active player has loaded (state 5)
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
    void SetCamera(class ViewManager* view) { m_camera = view; }
    void SetDrawContext(class DrawContext* context) { m_drawContext = (int)context; }
    int m_rally;                       // 0x28
    int m_stageNumber;                 // 0x2c
    Stage* m_stage;                    // 0x30
    class ViewManager* m_camera;       // 0x34
    int m_drawContext;                 // 0x38
    int m_time;                        // 0x3c
    // volatile is needed for the match.
    volatile int running;              // 0x40: the race clock runs
    int startReady;                    // 0x44: set by SendStartTimes
    int replaying;                     // 0x48: 1 = the cars play recordings, and the clock runs even if running is 0
    int frozen;                        // 0x4c: 1 before time 0 and while the clock stands: no input to the cars
    int intro;                         // 0x50: intro/countdown phase, cleared at 1000 ms or when not running
    int m_runEnded;                    // 0x54: the race is over for good (car wrecked, or not qualified)
    Sprite* m_bars;                    // 0x58: onscreenbars.tga
    Sprite* m_barsLeft;                // 0x5c: onscreenbarleft.tga
    class LoadingScreen* m_image;      // 0x60: ImageInGame.tga
    char m_playerName[0x1e];           // 0x64: name of the local player (SubmitRecords)
    char m_recordName[0x1e];           // 0x82: name on the record
    const char* m_carText;             // 0xa0: GetText(0x138 + car model)
    const char* m_recordCarText;       // 0xa4: GetText(0x138 + car model of the record)
    char m_splitTimes[10][12];         // 0xa8: this run's times from split to split
    char m_recordSplitTimes[10][12];   // 0x120: the same of the record
    char m_totalTime[12];              // 0x198: stage time
    char m_recordTotalTime[12];        // 0x1a4: stage time of the record
    char m_splitDeltas[10][12];        // 0x1b0: difference per part
    char m_totalDelta[12];             // 0x228
    int m_newRecord;                   // 0x234
    int m_replayBarHidden;             // 0x238
    int m_replayCommand;               // 0x23c: replay bar: -1 none, 0 restart, 1 play, 2 pause, 3 slow, 4 fast
    int m_confirming;                  // 0x240
    int m_optionsOpen;                 // 0x244
    int m_finalStage;                  // 0x248: 1 = last stage of a championship rally: the points screen follows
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
    int m_ghostVisible;                // 0x798: the ghost is drawn in this frame
    int resultsFinal;                  // 0x79c: results are final (all players finished)
    int m_splitDelta;                  // 0x7a0: last split difference to the best other player
    int m_splitTime;                   // 0x7a4: m_time of that split
    int m_splitsShown;                 // 0x7a8: number of splits whose difference was shown
    int m_localRank;                   // 0x7ac: rank at the last split, -1 = none
    RaceEntry m_entries[6];            // 0x7b0
    int standingsSplit;                // 0x828: the local player's splitsPassed the table was made for
    int entryCount;                    // 0x82c: entries at 0x7b0
    int showStandings;                 // 0x830: standings box is drawn
    std::vector<UIRect*> m_ui;         // 0x834: the options menu: 4 volume rows, "back", the minus and the plus column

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
    int RecordComparison(int unused);  // screen 3: this run's split times against the stage record
    int DrawStageResults(int recompute);   // stage results, sorted by stage time
    int DrawTotalResults(int sort);    // totals, sorted by total time
    void DrawNameTags(class Camera* camera);
    int PointsScreen(int award);       // 0x48b080
    int ReplayBar(int reset);       // 0x48b620
    // 0x48c7e0: flags 1/2/4/8 = text, 0x10 = rally end, 0x20/0x40 = cars unlocked
    int AwardsScreen(int unused, BYTE flags);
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
    void BuildOptionRects();           // 0x48ee60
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
    // Never reads `this`.
    int GetTyreDynamicsId(int rally, int stage); // 0x48e800
    int HasDriveLights();              // 0x48e820
    int StageEndMenu(int reset, int lastPlayer); // 0x48cf80: menu after the results; returns 1, -1, -2, or 0 while open
    int SaveReplayMenu(int reset);     // 0x48bd10: saves the replay in a slot under a typed name; 1 = closed
    int DrawGameOver(int unused, int variant); // 0x48cca0
    int OptionsMenu(bool init);       // 0x48d7f0: the four volumes; -1 = closed
    int InGameMenu(int reset);       // 0x489300: Escape menu while driving; returns 1, 0, -1 or -2
    void AdjustVolume(int* value, int delta); // 0x48ee00: adds delta to a 0..100 volume (does not use this)
    void SubmitRecords(BYTE finished); // 0x4866b0
    void SubmitRally();                // 0x486d20
    void LoadReplay();                 // 0x48de10
    void SaveReplay(Player* player);   // 0x48e1f0
};

#pragma pack(push, 1)
struct CarStatePacket {                // Car::GetState, 0x57 bytes
    int time;
    BYTE unk4[0x53];
};
struct CarWearPacket {                 // Car::GetWear, 0x14 bytes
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

// The race mode of network games.
class NetRace : public RaceMode {
public:
    NetRace();                         // 0x481390
    virtual ~NetRace();                // 0x4815a0
    int IsHost() const { return m_host; }
    virtual void Lock();               // 0x4824b0
    virtual void Unlock();             // 0x4824c0
    virtual int IsPlayerActive(Player* player); // 0x483d60 [0x38]
    virtual int RespawnPlayer(Player* player); // 0x481f40 [0x34]
    virtual bool HasAllResults();      // 0x482530 [0x1c]
    virtual void DrawOverlay();        // 0x483da0
    virtual int IsJoined();            // 0x482500
    virtual int AllLoaded();           // 0x483bb0
    virtual void SetRemovalAllowed(int value); // 0x4828d0
    virtual void SendStartTimes();     // 0x483c10
    virtual void AssignStartSlots(int newRace); // 0x4825d0
    virtual void SendState(int state); // 0x482fe0
    virtual void Reset(int replay);      // 0x481860
    virtual void Update(int dt);       // 0x481940
    virtual void PlaceAtStart(int replay); // 0x481700 [0x10]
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
    void DrawPingIcon(float x, float y, int kind); // 0x484190: the ping icon: 0 slow, 1 middle, 2 good
    void BuildStandings();
    void ServiceNetwork();             // 0x4831c0
    void UpdateGhostedPlayers();
    void QueueRemoval(int value);      // 0x482a40: value is a Player*, dropped by the next ServiceNetwork
    void SendUpdate();                 // 0x4839a0
    void DrawPingIcons();
    void DrawMessages();               // 0x483f60

    volatile int hostState;            // 0x844: host's state; written by OnMessage on the DirectPlay thread
    int localState;                    // 0x848: the local player's state as the host sent it back, never read
    int m_host;                        // 0x84c
    int removalAllowed;                // 0x850
    int hostChanged;                   // 0x854: the message log still has to name the new host
    int challengeReceived;             // 0x858: the answer to the key challenge has to be sent
    volatile int statesChanged;        // 0x85c: set on the DirectPlay thread (NetSession::OnPeerMessage)
    volatile int playerInfoChanged;    // 0x860: volatile for the same reason as statesChanged
    int startTimesSent;                // 0x864
    int lastStateSend;                 // 0x868
    int lastExtendedSend;              // 0x86c: m_time when the wear packet was sent last (once a second)
    int syncAdjust;                    // 0x870: clock correction from the host still to be worked off (ms)
    int lastClockSend;                 // 0x874
    DWORD startStamp;                  // 0x878: timeGetTime value at which the race starts
    int startPending;                  // 0x87c
    int lastSentSplit;                 // 0x880: splitsPassed sent last
    Player* m_hostPlayer;              // 0x884
    CRITICAL_SECTION m_lock;           // 0x888
    std::vector<Player*> m_removed;            // 0x8a0: players who left, deleted by ServiceNetwork
    std::vector<int> unk8b0;           // 0x8b0
    std::vector<int> removeQueue;             // 0x8c0: Player* the host will drop (lag above the limit)
    int frameDeltaCount;               // 0x8d0
    int frameDeltaPos;                 // 0x8d4
    int frameDeltas[8];                // 0x8d8: dt of the last 8 updates (ms)
    Sprite* m_pingSprite;              // 0x8f8: data/menu/pingindicators.tga
    NetMessage m_messages[4];          // 0x8fc
    int m_nextMessage;                 // 0xb1c
};


// The race mode that plays back a recorded race. m_data is the stage data of the replay file (Stage::LoadSaveBlock).
class ReplayRace : public RaceMode {
public:
    ReplayRace();                      // 0x48f130
    virtual ~ReplayRace();             // 0x48f180
    virtual void Update(int dt);       // 0x48f2e0
    virtual void PlaceAtStart(int replay); // 0x48f1b0 [0x10]
    virtual void Reset(int replay);      // 0x48f260
    virtual int RespawnPlayer(Player* player); // 0x48f5f0 [0x34]
    void Load(File* file);             // 0x48f600

    int tickCount;                     // 0x844
    BYTE* m_data;                      // 0x848
};

// The race mode without other cars on the track: rally stages and time trial, the latter with a recorded ghost.
class GhostRace : public RaceMode {
public:
    GhostRace();                       // 0x48f6c0
    virtual ~GhostRace();              // 0x48f710
    virtual void Update(int dt);       // 0x48f760
    virtual void PlaceAtStart(int replay); // 0x48f8d0 [0x10]
    virtual void Reset(int replay);      // 0x48f9e0
    virtual void SimulateStageTimes(); // 0x48fa60 [0x20]
    virtual void SaveSnapshots(int a, int b); // 0x48fd30 [0x28]
    virtual void RestoreSnapshots(int a, int b); // 0x48fd90 [0x2c]
    virtual void Draw();               // 0x48faa0
    void UpdateStandings();               // 0x48fb10: rebuilds the standings around the local player

    int tickCount;                     // 0x844
    int splitTime;                     // 0x848: time of the player or record to compare with at the last split
};
// The race mode with computer drivers on the track.
class SingleRace : public RaceMode {
public:
    SingleRace();                      // 0x4807d0
    virtual ~SingleRace();             // 0x480820
    virtual void Update(int dt);       // 0x480a50
    virtual void PlaceAtStart(int replay); // 0x480830 [0x10]
    virtual void Reset(int replay);      // 0x4809d0
    virtual void FinishRace();         // 0x480ce0 [0x18]
    virtual void AssignStartSlots(int newRace); // 0x4811c0
    virtual int RespawnPlayer(Player* player); // 0x481160 [0x34]
    virtual void Draw();               // 0x481120
    void SetTyreDynamics(int value);   // 0x4811b0

    int tyreDynamics;                  // 0x844
    int warmupTicks;                   // 0x848: ticks since the reset; running is set at 10 with startReady
};

extern int g_sortedPlayerCount;               // number of entries in g_sortedPlayers [0x565490]
extern Player* g_sortedPlayers[];  // 0x565494
void FormatTime(int time, char* text);      // 0x4821d0: "MM:SS:hh"
void FormatTimeDelta(int time, char* text); // 0x4822b0: "+M:SS:hh", leading zeros dropped
// State of the race session loop.
extern int g_raceLoopTime;               // accumulated race-loop time (ms) [0x56b0d0]
// Rules from game.ini.
// spread of the computer stage times [0x50150c..0x501514]
extern float g_cpuGapsNovice, g_cpuGapsIntermediate, g_cpuGapsExpert;

#include "view_object.h"

#include "tri_collector.h"

// The camera of the race session (0x254 bytes): follows a car, with chase, onboard and zone-driven views.
class ViewManager : public Camera {
public:
    ViewManager();                     // 0x456490
    virtual ~ViewManager();            // 0x456620 (slot 0: scalar deleting destructor 0x456600)
    void SelectView(int view);       // 0x456780: select the camera view (-1 = automatic)
    void SetTarget(Car* car, Stage* stage); // 0x456660
    void PlaceCamera();               // 0x4566e0
    void SetHoodCamera(void* hoodPosition); // 0x458150: sets presets[6] from the car's hood position (Vec3)
    // Defined in src/view_manager.cpp.
    void UpdateFollowCamera(float dt);       // 0x456820: follow step, every 4 ms car step (Car::Update)
    void UpdateZone();               // 0x4569e0: zone scan
    void UpdatePose(float dt);         // 0x456b10: full camera step; dt = 0 from PlaceCamera
    void GetPresetPosition(float* look, float* eye); // 0x4578c0: preset offsets; look = target, eye = camera position
    Car* target;                       // 0x1cc: the followed Car
    Stage* stage;                      // 0x1d0
    int view;                          // 0x1d4: preset 0..8 (6 hood, 7 bumper, 8 cockpit)
    int candidateFrames;               // 0x1d8: steps in a row that found the same new zone; at 6 the camera changes
    BYTE localPlayer;                  // 0x1dc: the followed player is local
    BYTE unk1dd[3];
    int reset;                         // 0x1e0: UpdatePose then clears hasPrevious (ctor 1)
    int autoZone;                      // 0x1e4: automatic zone-driven camera selection
    Camera* zone;                      // 0x1e8: current camera zone (Stage::FindCameraZone 0x414870)
    Camera* candidateZone;             // 0x1ec: candidate zone
    Vec3 look;                         // 0x1f0: the point looked at
    Vec3 eye;                          // 0x1fc: the camera position
    Vec3 smoothLook;                   // 0x208: point looked at relative to the car, smoothed
    Vec3 smoothEye;                    // 0x214: camera position relative to the car, smoothed
    TriCollector buffer;               // 0x220: query for the ray from the car to the eye (UpdatePose)
};

#include "draw_context.h"

// The control state of the followed car.
#include "car_input.h"


#include "load_screen.h"

// The loop that runs a race, embedded in Game at +0x139080.
class RaceSession {
public:
    RaceSession();                     // 0x491fb0
    ~RaceSession();                    // 0x48e660 (empty, folded)
    void Shutdown();                   // 0x492060
    void EmptyStub();                  // 0x48e660 (empty, folded)
    void CreateCountdown();            // 0x492090: lazily builds the CountDown sprite
    void DestroyCountdown();           // 0x492190
    void RecordStageProgress();        // 0x494c80
    void FollowPlayer(int toLocal);    // 0x494f00
    void FollowLastPlayer();           // 0x495000
    void DrawCountdown(RaceMode* mode); // 0x495080
    int RaceLoop(int demo);                 // 0x493650: the per-frame race loop
    void HandleCameraKeys(ViewManager* view, int demo); // 0x494d00
    int Run(RaceMode* mode, int demo, BYTE a, BYTE b); // 0x4921d0
    int RunAttract(RaceMode* mode);    // 0x492e40

    Sprite* m_countdown;               // 0x00: CountDown.tga overlay
    RaceMode* m_mode;                  // 0x04
    Stage* m_stage;                    // 0x08
    DrawContext* m_drawContext;        // 0x0c: 0x194-byte object (ctor 0x4b7a40)
    ViewManager* m_view;               // 0x10
    int m_followed;                    // 0x14: index of the followed player
    BYTE m_paused;                     // 0x18
    BYTE m_lastStage;                  // 0x19: argument a of Run
    BYTE m_lastRally;                  // 0x1a: argument b of Run: last rally of the championship
    BYTE m_raceOver;                   // 0x1b
    Car* m_car;                        // 0x1c
    BYTE m_videoOut;                   // 0x20: always 0; it would fix the frame time to 1000 / m_fps ms
    BYTE m_pad21[3];
    int m_fps;                         // 0x24: VideoOutFps (data/settings/video.ini)
    // Always 0: nothing stores an image.
    VidImage* m_unk28;                 // 0x28
    // Set to 1 by the constructor, never read.
    BYTE m_unk2c;                      // 0x2c
    BYTE m_pad2d[3];
    int m_demo;                        // 0x30: argument demo of Run: the number of the demomode<N>.rep played
    CarInput* m_input;                 // 0x34
};


// The racing line of the AI, loaded from "<stage>.ai" and owned by Stage.
// The position of AiNode must stay a Vec3 member, not a base class, for the match.
class AiNode {                         // 0x30 bytes
public:
    AiNode();                          // 0x4a14e0
    ~AiNode();                         // 0x48e660 (empty, folded)
    Vec3 position;                     // 0x00
    BYTE unkc[0x1c - 0xc];
    // Never read.
    int unk1c;                         // 0x1c: 200
    int index;                         // 0x20
    float halfWidth;                   // 0x24: half width, 4.25
    // An angle 0 .. 2 pi in the files, never read.
    float heading;                     // 0x28
    float offset;                      // 0x2c
};
class AiSegment {                      // 0x98 bytes
public:
    AiSegment(int unused);             // 0x4a1530
    ~AiSegment();                      // 0x4a15e0
    AiNode* startNode;                 // 0x00: start node
    AiNode* endNode;                   // 0x04: end node
    // Only tested against 0; some files hold other values than 1.
    int brakingAllowed;                // 0x08
    // Set by AiPath, never read.
    int unkc;                          // 0x0c: 2
    BYTE unk10[4];
    float curve;                       // 0x14: over +-70 on the segment ahead, it brakes above 10 m/s until on it
    BYTE unk18[4];
    int index;                         // 0x1c
    BYTE unk20[8];
    // The two corner points of the segment.
    Vec3 control[2];                   // 0x28, 0x34
    // Sideways offset of the racing line at the two control points.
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
    void Load(const char* path);       // 0x49faf0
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
