/* Car race state (0x468720-0x468c3f): stuck detection, respawn, checkpoint/lap tracking and the
 * tyre-track switch. Map: analysis/range-4666a0.md section 3.
 * Include after race.h and skid_marks.h. */
// Formerly include/unk_468720.h.
#ifndef CAR_CHECKPOINTS_H
#define CAR_CHECKPOINTS_H

// Stuck-detection thresholds in seconds (floats in .data).
extern float g_resetTimeAir;             // 5.0: state 1 (no wheel touches the ground, not airborne) [0x501518]
extern float g_resetTimeJam;             // 1.0: state 2 [0x50151c]
extern float g_resetTimeOutOfTrack;             // 2.0: state 3 [0x501520]
extern float g_resetTimeIllegal1;             // 2.0: state 4 (a wheel sits on a stuck-surface) [0x501524]
extern float g_resetTimeIllegal2;             // 0.1: state 4 with a blocking surface [0x501528]

// 2026-12-24 (iteration 341): RaceCar, RaceStage, RacePlayer, RaceBody and RaceCheckpoint were the Car, Stage, Player, CarBody and PlaceRec (Stage::splits).
// Previous lines: commit 14e29c31.
#endif
