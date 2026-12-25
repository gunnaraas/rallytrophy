// CarInput (0x458700-0x4591f4, stub 0x459200): the control state of the followed car and the force-feedback
// update. Map: analysis/range-4563e0.md section 3. Class: include/car_input.h.
// Formerly src/unk_458700.cpp.
#include <string>
// 2026-12-15 (iteration 207, Car plan 3c): unk_495640.h (the full T_56b0b4) must come before rallytrophy.h, which
// holds the opaque T_56b0b4 view; unk_45e480.h includes rallytrophy.h, so it comes after.
// 2026-12-18 (iteration 269): T_56b0b4 is now named ControllerInput (the DirectInput 8 game-controller manager).
#include "controller_input.h"
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include <math.h>

static const float kThrottleRise = 4.0f;   // 0x004e1bac
static const float kThrottleFall = 10.0f;   // 0x004e1bb0
static const float kBrakeRise = 5.0f;   // 0x004e1bb4
static const float kBrakeFall = 5.0f;   // 0x004e1bb8
static const float kHandbrakeRise = 2.0f;   // 0x004e1bbc
static const float kHandbrakeFall = 5.0f;   // 0x004e1bc0
// 2026-12-24 (iteration 345): a constant of this file (the literal 0.001f is at 0x4e1398). Previous lines: commit e4b59d99.
static const float kMsToSeconds = 0.001f;   // 0x4e1bc4

// FUNCTION: RALLYTROPHY 0x458700
CarInput::CarInput(HWND window, void* unused)
{
    unk3c = 1.0f;
    handbrake = 0;
    brake = 0;
    throttle = 0;
    unk50 = 0;
    timerA = 0;
    timerB = -50;
    device = 0;
    automaticGears = 1;
    springEffect = 0;
    frictionEffect = 0;
    rumbleEffect = 0;
    slowRumbleEffect = 0;
    if (g_controllerInput) {
        g_controllerInput->Refresh();
        if (g_forceOptions.enabled) {
            int saturation = 10000 - g_forceOptions.sensitivity * 70;
            g_controllerInput->SetForceGain(0x400, g_forceOptions.level * 100);
            g_controllerInput->SetSaturation(saturation);
            g_controllerInput->SetDeadZone(g_forceOptions.deadZone * 25);
            frictionEffect = g_controllerInput->CreateEffect(0x400, 4, 1);
            springEffect = g_controllerInput->CreateEffect(0x400, 8, 1);
            rumbleEffect = g_controllerInput->CreateEffect(0x400, 0x40, 1);
            slowRumbleEffect = g_controllerInput->CreateEffect(0x400, 0x40, 1);
        }
    }
    Reset();
}

// FUNCTION: RALLYTROPHY 0x458820
CarInput::~CarInput()
{
    if (frictionEffect) {
        frictionEffect->Stop();
    }
    if (springEffect) {
        springEffect->Stop();
    }
    if (rumbleEffect) {
        rumbleEffect->Stop();
    }
    if (slowRumbleEffect) {
        slowRumbleEffect->Stop();
    }
    if (g_controllerInput) {
        g_controllerInput->Unacquire();
    }
    if (device) {
        delete device;
    }
}

// FUNCTION: RALLYTROPHY 0x458880
void CarInput::Reset()
{
    StopEffects();
    ClearOneShots();
    steerAnalog = 0;
    throttleAnalog = 0;
    brakeAnalog = 0;
    reverseDigital = 0;
    steerRight = 0;
    steerLeft = 0;
    handbrakeDigital = 0;
    brakeDigital = 0;
    throttleDigital = 0;
    handbrake = 0;
    brake = 0;
    throttle = 0;
    steering = 0;
    unk50 = 0;
    step = 0;
    shiftTimerUp = 0;
    shiftTimerDown = 0;
    timerA = 0;
    timerB = -50;
}

// FUNCTION: RALLYTROPHY 0x4588d0
void CarInput::StopEffects()
{
    if (frictionEffect) {
        frictionEffect->SetParameters(0, 0, 0);
    }
    if (springEffect) {
        springEffect->SetParameters(0, 0, 0);
    }
    if (rumbleEffect) {
        rumbleEffect->SetParameters(0, 0, 0);
    }
    if (slowRumbleEffect) {
        slowRumbleEffect->SetParameters(0, 0, 0);
    }
    feedback = 0;
    timerA = 0;
    timerB = -50;
}

// FUNCTION: RALLYTROPHY 0x458940
void CarInput::ClearOneShots()
{
    pauseButton = 0;
    cameraButton = 0;
    resetButton = 0;
}

// FUNCTION: RALLYTROPHY 0x458950
void CarInput::SetSteering(float value)
{
    steerAnalog = 1;
    steering = value;
}

// FUNCTION: RALLYTROPHY 0x458970
void CarInput::SetThrottle(float value)
{
    throttleAnalog = 1;
    throttle = value;
}

// FUNCTION: RALLYTROPHY 0x458990
void CarInput::SetBrake(float value)
{
    brakeAnalog = 1;
    brake = value;
}

// FUNCTION: RALLYTROPHY 0x4589b0
void CarInput::SetSteerLeft(int pressed)
{
    steerAnalog = 0;
    steerLeft = pressed;
}

// FUNCTION: RALLYTROPHY 0x4589d0
void CarInput::SetSteerRight(int pressed)
{
    steerAnalog = 0;
    steerRight = pressed;
}

// FUNCTION: RALLYTROPHY 0x4589f0
void CarInput::SetThrottleDigital(int pressed)
{
    throttleAnalog = 0;
    throttleDigital = pressed;
}

// FUNCTION: RALLYTROPHY 0x458a10
void CarInput::SetBrakeDigital(int pressed)
{
    brakeAnalog = 0;
    brakeDigital = pressed;
}

// FUNCTION: RALLYTROPHY 0x458a30
void CarInput::SetHandbrake(int pressed)
{
    handbrakeDigital = pressed;
}

// FUNCTION: RALLYTROPHY 0x458a40
void CarInput::SetReverse(int pressed)
{
    reverseDigital = pressed;
}

// FUNCTION: RALLYTROPHY 0x458a50
// original: FUN_00458a50
void CarInput::RequestPause()
{
    pauseButton = 1;
}

// FUNCTION: RALLYTROPHY 0x458a60
void CarInput::RequestCameraChange()
{
    cameraButton = 1;
}

// FUNCTION: RALLYTROPHY 0x458a70
void CarInput::ToggleMirror()
{
    g_options.mirrorEnabled = !g_options.mirrorEnabled;
}

// FUNCTION: RALLYTROPHY 0x458a90
// original: FUN_00458a90
void CarInput::ToggleNameTags()
{
    g_options.nameTagsEnabled ^= 1;
}

// FUNCTION: RALLYTROPHY 0x458aa0
void CarInput::ToggleGauges()
{
    g_options.gaugesEnabled ^= 1;
}

// FUNCTION: RALLYTROPHY 0x458ab0
void CarInput::RequestReset()
{
    resetButton = 1;
}

// FUNCTION: RALLYTROPHY 0x458ac0
void CarInput::RequestGearStep(int delta)
{
    step += delta;
}

// FUNCTION: RALLYTROPHY 0x458ad0
// Replay: drop the pending requests and restart the effects when a device was reacquired.
void CarInput::UpdateDemo()
{
    step = 0;
    gearRequest = -10;
    if (g_controllerInput && g_controllerInput->Poll(this, 1)) {
        if (frictionEffect) {
            frictionEffect->Start();
        }
        if (springEffect) {
            springEffect->Start();
        }
        if (rumbleEffect) {
            rumbleEffect->Start();
        }
        if (slowRumbleEffect) {
            slowRumbleEffect->Start();
        }
    }
}

// 2026-12-15 (iteration 211): Car::ShiftToSelectedGear, CarInput::ShiftGears and ApplyGearRequests use Car members now. IC_Car
// stays for CarInput::Update only: it reads floats at Car+0xcf4/0xd00/0xd0c/0xd14/0xd18 and 0xd28/0xd34/0xd40/0xd48/0xd4c,
// i.e. spring[0..1] at +0xc/+0x18/+0x24/+0x2c/+0x30, and CarSpring is the opaque EmptyBlock<0x34> (a type question).
// The Car as CarInput::FUN_00458b30 sees it (the real class is Car in race.h / CarObject).
// 2026-12-15 (iteration 212): CarInput::Update reads Car members now (spring[0..1], wheel[n].steer / unk310 / unk314, maxStrength); IC_Car and IC_Body are gone.
#if 0 // the views, kept for their comments
struct IC_Body {
    BYTE unk0[0x12c];
    float mass;                        // 0x12c
    BYTE unk130[0x1cc - 0x130];
    float velocity[3];                 // 0x1cc
};

struct IC_Car {
    BYTE unk0[0x24];
    IC_Body* body;                     // 0x24
    BYTE unk28[0x2cc - 0x28];
    float f2cc;                        // 0x2cc
    BYTE unk2d0[0x338 - 0x2d0];
    float f338;                        // 0x338
    float f33c;                        // 0x33c
    BYTE unk340[0x5fc - 0x340];
    float f5fc;                        // 0x5fc
    BYTE unk600[0x668 - 0x600];
    float f668;                        // 0x668
    float f66c;                        // 0x66c
    BYTE unk670[0x998 - 0x670];
    float f998;                        // 0x998
    BYTE unk99c[0xcc8 - 0x99c];
    float fcc8;                        // 0xcc8
    BYTE unkccc[0xcf4 - 0xccc];
    float fcf4;                        // 0xcf4
    BYTE unkcf8[0xd00 - 0xcf8];
    float fd00;                        // 0xd00
    BYTE unkd04[0xd0c - 0xd04];
    float fd0c;                        // 0xd0c
    BYTE unkd10[0xd14 - 0xd10];
    float fd14;                        // 0xd14
    float fd18;                        // 0xd18
    BYTE unkd1c[0xd28 - 0xd1c];
    float fd28;                        // 0xd28
    BYTE unkd2c[0xd34 - 0xd2c];
    float fd34;                        // 0xd34
    BYTE unkd38[0xd40 - 0xd38];
    float fd40;                        // 0xd40
    BYTE unkd44[0xd48 - 0xd44];
    float fd48;                        // 0xd48
    float fd4c;                        // 0xd4c
    BYTE unkd50[0xdb8 - 0xd50];
    Drivetrain drive;                  // 0xdb8
    BYTE unkdb8end[0x1338 - 0xdb8 - sizeof(Drivetrain)];
    float throttle;                    // 0x1338
    BYTE unk133c[0x1340 - 0x133c];
    float handbrake;                   // 0x1340
    float steerDigital;                // 0x1344
    BYTE unk1348[0x134c - 0x1348];
    float steerAnalog;                 // 0x134c
    BYTE analog;                       // 0x1350
    BYTE unk1351[0x1c910 - 0x1351];
    float f1c910;
};
#endif


// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h.
#include "float_to_int.h"

// The bits of a float, for the integer compares of the original (as in trace_ray.cpp and triangle_math.cpp).
static inline int FloatBits(const float& f) { return *(const int*)&f; }

// FUNCTION: RALLYTROPHY 0x458b30
// The FloatToInt() helper must be used (not raw __asm fld/fistp blocks): inline asm in the body changes VC6's
// register
// choice (car leaves ebx); use plain `timerA -= dtMs; timerB -= dtMs;` with the bools in-block.
// 2026-12-25 (iteration 361): the spring lengths come through CarSpring::Length(), the pedals and the steering go out through setters of Car, the bits through
// FloatBits (was a macro); the three comma expressions `(0, value)` and three locals are gone. Previous lines: commit a957b479.
// History: analysis/history/car_input.md
void CarInput::Update(Car* car, int dtMs, int flag)
{
    float dt = dtMs * kMsToSeconds;
    feedback = feedback - dt * 0.7f;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): lim and l2 both name maxStrength; without lim 1389 bytes instead of 1393, without l2 3 bytes differ, with lim for both 19.
    float lim = car->maxStrength;
    if (lim > feedback) {
        float l2 = car->maxStrength;
        feedback = l2;
    }
    if (FloatBits(feedback) < 0) {
        feedback = 0;
    } else if (FloatBits(feedback) > 0x3f800000) {
        feedback = 1.0f;
    }
    step = 0;
    gearRequest = -10;
    if (g_controllerInput) {
        bool fireA = false;
        bool fireB = false;
        timerA -= dtMs;
        timerB -= dtMs;
        if (timerA <= 0) {
            fireA = true;
            timerA = 100 - -timerA % 100;
        }
        if (timerB <= 0) {
            fireB = true;
            timerB = 100 - -timerB % 100;
        }
        if (fireA || fireB) {
            float load = (car->wheel[1].ffCentering + car->wheel[0].ffCentering) * 0.3f;
            load = (car->wheel[3].ffCentering + car->wheel[2].ffCentering) * 0.2f + load;
            int w = FloatToInt(load * 10000.0f);
            if (w > 10000) {
                w = 10000;
            } else if (w < 0) {
                w = 0;
            }
            float x = car->spring[1].Length();
            float lateral = (car->spring[1].rest - x) * car->spring[1].springConst;
            if (FloatBits(x) < FloatBits(car->spring[1].limit)) {
                lateral += (car->spring[1].limit - x) * car->spring[1].bumperConst;
            }
            float y = car->spring[0].Length();
            float lateral2 = (car->spring[0].rest - y) * car->spring[0].springConst;
            if (FloatBits(y) < FloatBits(car->spring[0].limit)) {
                lateral2 += (car->spring[0].limit - y) * car->spring[0].bumperConst;
            }
            float d = lateral2 - lateral;
            float q = d / (car->body->mass * 2.4525f);
            float torque = q * q * 10000.0f;
            if (d < 0) {
                torque = -torque;
            }
            int t = FloatToInt(torque + (car->wheel[1].steerDamage - car->wheel[0].steerDamage) * 5000.0f);
            if (t < -10000) {
                t = -10000;
            } else if (t > 10000) {
                t = 10000;
            }
            if (fireA && springEffect) {
                springEffect->SetParameters(t >> 1, w, w);
            }
            w >>= 1;
            if (fireB && frictionEffect) {
                frictionEffect->SetParameters(w, w, 0);
            }
            float suspension = (car->wheel[1].ffFriction + car->wheel[0].ffFriction) * 0.5f;
            float speed = car->body->vel.Length();
            float level;
            if (speed < 5.0f) {
                level = 0;
            } else if (speed < 20.0f) {
                level = suspension * (speed - 5.0f) * 0.06666667f;
            } else {
                level = suspension;
            }
            int rumble = FloatToInt(level * 10000.0f);
            if (rumble < 0) {
                rumble = 0;
            } else if (rumble > 10000) {
                rumble = 10000;
            }
            int period = 0;
            if (rumble != 0) {
                float k = speed * 0.028571429f;
                if (k > 1.0f) {
                    k = 1.0f;
                }
                period = FloatToInt((0.2f - k * 0.175f) * 1000000.0f);
            }
            int p1 = rumble;
            int p2 = period;
            if (feedback > 0.001f) {
                float f1 = feedback * 25000.0f;
                float f2 = (float)(feedback * 0.1f + 0.1) * 1000000.0f;
                if (f1 > 10000.0f) {
                    f1 = 10000.0f;
                }
                float wf = (float)rumble;
                p2 = FloatToInt((period * wf + f2 * f1) * (1.0f / (wf + f1)));
                if (f1 > wf) {
                    p1 = (int)f1;
                }
            }
            if (fireA && rumbleEffect) {
                rumbleEffect->SetParameters(p1, p2, 0);
            }
            if (fireB && slowRumbleEffect) {
                slowRumbleEffect->SetParameters(rumble, period * 2, 0);
            }
        }
        if (g_controllerInput->Poll(this, 1)) {
            if (frictionEffect) {
                frictionEffect->Start();
            }
            if (springEffect) {
                springEffect->Start();
            }
            if (rumbleEffect) {
                rumbleEffect->Start();
            }
            if (slowRumbleEffect) {
                slowRumbleEffect->Start();
            }
        }
    }
    if (!throttleAnalog) {
        if (throttleDigital) {
            throttle = kThrottleRise * dt + throttle;
        } else {
            throttle = throttle - kThrottleFall * dt;
        }
    }
    if (!brakeAnalog) {
        if (brakeDigital) {
            brake = kBrakeRise * dt + brake;
        } else {
            brake = brake - kBrakeFall * dt;
        }
    }
    if (handbrakeDigital) {
        handbrake = kHandbrakeRise * dt + handbrake;
    } else {
        handbrake = handbrake - kHandbrakeFall * dt;
    }
    if (FloatBits(throttle) < 0) {
        throttle = 0;
    } else if (FloatBits(throttle) > 0x3f800000) {
        throttle = 1.0f;
    }
    if (FloatBits(brake) < 0) {
        brake = 0;
    } else if (FloatBits(brake) > 0x3f800000) {
        brake = 1.0f;
    }
    if (FloatBits(handbrake) < 0) {
        handbrake = 0;
    } else if (FloatBits(handbrake) > 0x3f800000) {
        handbrake = 1.0f;
    }
    if (steerAnalog) {
        car->SetSteering(steering);
    } else {
        float s = 0;
        if (steerLeft) {
            s = -1.0f;
        }
        if (steerRight) {
            s += 1.0f;
        }
        car->steerDigital = s;
        car->analog = 0;
    }
    car->SetThrottle(throttle);
    car->SetBrake(brake);
    car->SetHandbrake(handbrake);
    if (flag == 0) {
        if (automaticGears) {
            ShiftGears(car, dt);
        } else {
            ApplyGearRequests(car, dt);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4590b0
void Car::ShiftToSelectedGear()
{
    drivetrain.ShiftTo(drivetrain.SelectGear());
}

// FUNCTION: RALLYTROPHY 0x4590d0
void CarInput::ShiftGears(Car* carPtr, float dt)
{
    shiftTimerUp = shiftTimerUp - dt;
    shiftTimerDown = shiftTimerDown - dt;
    if (reverseDigital) {
        if (carPtr->body->vel.SquaredLength() < 100.0f) {
            carPtr->drivetrain.ShiftTo(-1);
            shiftTimerUp = 0;
            shiftTimerDown = 0;
        }
    }
    if (!reverseDigital) {
        int wanted = carPtr->drivetrain.gear;
        int gear = carPtr->drivetrain.SelectGear();
        if (gear != wanted) {
            if (gear > wanted) {
                if (shiftTimerUp <= 0) {
                    carPtr->drivetrain.ShiftTo(gear);
                    shiftTimerDown = 1.4f;
                }
            } else {
                if (shiftTimerDown <= 0) {
                    carPtr->drivetrain.ShiftTo(gear);
                    shiftTimerUp = 1.4f;
                }
            }
        }
    }
    if (*(unsigned*)&shiftTimerUp & 0x80000000) {
        shiftTimerUp = 0;
    }
    if (*(unsigned*)&shiftTimerDown & 0x80000000) {
        shiftTimerDown = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4591c0
void CarInput::ApplyGearRequests(Car* carPtr, float dt)
{
    if (step != 0) {
        carPtr->drivetrain.ShiftBy(step);
    }
    if (gearRequest != -10) {
        carPtr->drivetrain.ShiftTo(gearRequest);
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x459200
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x459220
// SYMBOL: _$E22
