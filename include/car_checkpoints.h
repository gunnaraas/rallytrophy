// Reset times from game.ini (defaults in src/winmain_preinit.cpp): after how many seconds a car that cannot go on is put back on the track.
// Read by Car (src/car_checkpoints.cpp) and by the computer drivers, set by Game.
#ifndef CAR_CHECKPOINTS_H
#define CAR_CHECKPOINTS_H
extern float g_resetTimeAir;             // 5.0: state 1, neither a wheel nor the body touches the ground [0x501518]
extern float g_resetTimeJam;             // 1.0: state 2 [0x50151c]
extern float g_resetTimeOutOfTrack;      // 2.0: state 3 [0x501520]
extern float g_resetTimeIllegal1;        // 2.0: state 4, a wheel is on a surface that is not allowed [0x501524]
extern float g_resetTimeIllegal2;        // 0.1: state 4 on a blocking surface [0x501528]
#endif
