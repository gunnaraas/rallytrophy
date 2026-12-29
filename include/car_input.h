/* CarInput (0x458700-0x4591f4): the control state of the followed car (0x7c bytes), fed by the game
 * controllers (ControllerInput::Poll, include/controller_input.h calls it `Controls`) and read by the race session.
 * Map: analysis/range-4563e0.md section 3. Included by race.h and controller_input.h; the force-feedback
 * effects are only declared (ForceEffect is defined in controller_input.h). */
#ifndef CAR_INPUT_H
#define CAR_INPUT_H

#include <windows.h>

class Car;
class ForceEffect;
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
    void StopEffects();               // 0x4588d0: sets the four force effects to 0
    void ClearOneShots();               // 0x458940: clears the pause, camera and reset buttons
    // Set by ControllerInput::Poll (this class is its `Controls`).
    void SetSteering(float value);     // 0x458950: analog
    void SetThrottle(float value);     // 0x458970: analog
    void SetBrake(float value);        // 0x458990: analog
    void SetSteerLeft(int pressed);    // 0x4589b0: steer left (digital)
    void SetSteerRight(int pressed);    // 0x4589d0: steer right (digital)
    void SetThrottleDigital(int pressed);    // 0x4589f0: throttle (digital)
    void SetBrakeDigital(int pressed);    // 0x458a10: brake (digital)
    void SetHandbrake(int pressed);    // 0x458a30: handbrake
    void SetReverse(int pressed);    // 0x458a40
    void RequestPause();               // 0x458a50: sets pauseButton
    void RequestCameraChange();               // 0x458a60: camera button
    void ToggleMirror();               // 0x458a70: toggles g_options.mirrorEnabled
    void ToggleNameTags();               // 0x458a90: toggles g_options.nameTagsEnabled
    void ToggleGauges();               // 0x458aa0: toggles g_options.gaugesEnabled
    void RequestReset();               // 0x458ab0: reset button
    void RequestGearStep(int step);          // 0x458ac0: +1 / -1; in a replay the next / previous car
    void UpdateDemo();               // 0x458ad0 (replay): drops the gear requests and polls the devices
    void Update(Car* car, int dt, int flag); // 0x458b30
    void ShiftGears(Car* car, float dt); // 0x4590d0: automatic gears
    void ApplyGearRequests(Car* car, float dt); // 0x4591c0: the shifts asked for by step and gearRequest (manual gears)
    int automaticGears;                // 0x00: 1 after the constructor; gates the gear-shift path in Update
    int steerAnalog;                   // 0x04: 1 = analog (SetSteering), 0 = digital
    int throttleAnalog;                // 0x08
    int brakeAnalog;                   // 0x0c
    int brakeDigital;                  // 0x10
    int throttleDigital;               // 0x14
    int steerLeft;                     // 0x18
    int steerRight;                    // 0x1c
    int handbrakeDigital;              // 0x20
    int reverseDigital;                // 0x24: reverse gear wanted (SetReverse)
    int pauseButton;                   // 0x28: one-shot
    int cameraButton;                  // 0x2c
    int resetButton;                   // 0x30
    int gearRequest;                   // 0x34: -10 = none
    // The sum of the RequestGearStep calls; it goes to Drivetrain::ShiftBy.
    int step;                          // 0x38: gear step requested this frame; in a replay the step of the followed car
    // Set to 1 by the constructor, never read.
    float unk3c;                       // 0x3c: 1.0
    float throttle;                    // 0x40
    float brake;                       // 0x44
    float handbrake;                   // 0x48
    float steering;                    // 0x4c
    // Only cleared, never read.
    int unk50;                         // 0x50
    float shiftTimerUp;                // 0x54
    float shiftTimerDown;              // 0x58
    int timerA;                        // 0x5c: ms until the next update of springEffect and rumbleEffect; period 100
    int timerB;                        // 0x60: the same for frictionEffect and slowRumbleEffect; starts at -50
    ControllerInput* device;                  // 0x64: deleted by the destructor (never assigned here)
    float feedback;                    // 0x68: 0..1: the strongest contact (Car::maxStrength), falling by 0.7 per second
    ForceEffect* springEffect;         // 0x6c
    ForceEffect* frictionEffect;       // 0x70
    ForceEffect* rumbleEffect;         // 0x74
    ForceEffect* slowRumbleEffect;     // 0x78
};

#endif
