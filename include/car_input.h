/* CarInput (0x458700-0x4591f4): the control state of the followed car (0x7c bytes), fed by the game
 * controllers (T_56b0b4::Poll, include/controller_input.h calls it `Controls`) and read by the race session.
 * Map: analysis/range-4563e0.md section 3. Included by race.h and controller_input.h; the force-feedback
 * effects are only declared (ForceEffect is defined in controller_input.h). */
// Formerly include/unk_458700.h.
// 2026-12-18 (iteration 269): T_56b0b4 is now named ControllerInput (the DirectInput 8 game-controller manager).
#ifndef CAR_INPUT_H
#define CAR_INPUT_H

#include <windows.h>

class Car;
class ForceEffect;
// 2026-12-18 (iteration 269): T_56b0b4 is ControllerInput, the DirectInput 8 game-controller manager (NOTES iteration 268 near-miss section); forward declaration and CarInput::device renamed (previous text: commit 403cd46).
class ControllerInput;

struct InputExponents { // input.ini
    float steering;            // 0x00
    float throttle;            // 0x04
    float brake;               // 0x08
};
extern InputExponents g_inputExponents;  // 0x501488

class CarInput {
public:
    CarInput(HWND window, void* unused); // 0x458700 (ret 8)
    ~CarInput();                       // 0x458820
    void Reset();                      // 0x458880
    void StopEffects();               // 0x4588d0: StopEffects
    void ClearOneShots();               // 0x458940: ClearOneShots
    // Set by T_56b0b4::Poll (this class is its `Controls`).
    void SetSteering(float value);     // 0x458950: analog
    void SetThrottle(float value);     // 0x458970: analog
    void SetBrake(float value);        // 0x458990: analog
    void SetSteerLeft(int pressed);    // 0x4589b0: steer left (digital)
    void SetSteerRight(int pressed);    // 0x4589d0: steer right (digital)
    void SetThrottleDigital(int pressed);    // 0x4589f0: throttle (digital)
    void SetBrakeDigital(int pressed);    // 0x458a10: brake (digital)
    void SetHandbrake(int pressed);    // 0x458a30: handbrake
    void SetReverse(int pressed);    // 0x458a40
    void RequestPause();               // 0x458a50: one-shot flag 0x28
    void RequestCameraChange();               // 0x458a60: camera button
    void ToggleMirror();               // 0x458a70: toggles DAT_00501308 (mirror)
    void ToggleNameTags();               // 0x458a90: toggles DAT_0050130c
    void ToggleGauges();               // 0x458aa0: toggles DAT_00501310 (HUD gauges)
    void RequestReset();               // 0x458ab0: reset button
    void RequestGearStep(int step);          // 0x458ac0: +1 / -1; in a replay the next / previous car
    void UpdateDemo();               // 0x458ad0 (replay)
    void Update(Car* car, int dt, int flag); // 0x458b30
    void ShiftGears(Car* car, float dt); // 0x4590d0: gear shifts of the human path
    void ApplyGearRequests(Car* car, float dt); // 0x4591c0: gear shifts requested by the replay
    int automaticGears;                // 0x00: 1 after the constructor; gates the gear-shift path in FUN_00458b30
    int steerAnalog;                   // 0x04: 1 = analog (SetSteering), 0 = digital
    int throttleAnalog;                // 0x08
    int brakeAnalog;                   // 0x0c
    int brakeDigital;                  // 0x10
    int throttleDigital;               // 0x14
    int steerLeft;                     // 0x18
    int steerRight;                    // 0x1c
    int handbrakeDigital;              // 0x20
    int reverseDigital;                // 0x24: second button
    int pauseButton;                   // 0x28: one-shot
    int cameraButton;                  // 0x2c
    int resetButton;                   // 0x30
    int gearRequest;                   // 0x34: -10 = none
    // 2026-12-24 (iteration 342): the digital left / right step: it also goes to ShiftBy as the gear step.
    int step;                          // 0x38: gear step requested this frame; in a replay the step of the followed car
    // 2026-12-25 (iteration 355): set to 1 by the constructor, never read.
    float unk3c;                       // 0x3c: 1.0
    float throttle;                    // 0x40
    float brake;                       // 0x44
    float handbrake;                   // 0x48
    float steering;                    // 0x4c
    // 2026-12-25 (iteration 355): only cleared, never read.
    int unk50;                         // 0x50
    float shiftTimerUp;                // 0x54
    float shiftTimerDown;              // 0x58
    int timerA;                        // 0x5c: force-feedback timers (ms), 100 ms period
    int timerB;                        // 0x60: starts at -50
// 2026-12-18 (iteration 269): renamed to ControllerInput. Old line:
#if 0
    T_56b0b4* device;                  // 0x64: deleted by the destructor (never assigned here)
#endif
    ControllerInput* device;                  // 0x64: deleted by the destructor (never assigned here)
    float feedback;                    // 0x68: force-feedback intensity 0..1
    ForceEffect* springEffect;         // 0x6c
    ForceEffect* frictionEffect;       // 0x70
    ForceEffect* rumbleEffect;         // 0x74
    ForceEffect* slowRumbleEffect;     // 0x78
};

#endif
