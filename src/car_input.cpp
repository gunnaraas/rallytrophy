// CarInput (0x458700-0x4591f4, stub 0x459200): the control state of the followed car and the force-feedback
// update. Map: analysis/range-4563e0.md section 3. Class: include/car_input.h.
#include <string>
// controller_input.h (the full ControllerInput) must come before rallytrophy.h, which holds an opaque view of it.
#include "controller_input.h"
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include <math.h>
#include "debug_log.h"

static const float kThrottleRise = 4.0f;   // 0x004e1bac
static const float kThrottleFall = 10.0f;   // 0x004e1bb0
static const float kBrakeRise = 5.0f;   // 0x004e1bb4
static const float kBrakeFall = 5.0f;   // 0x004e1bb8
static const float kHandbrakeRise = 2.0f;   // 0x004e1bbc
static const float kHandbrakeFall = 5.0f;   // 0x004e1bc0
// A constant of this file (the literal 0.001f is at 0x4e1398).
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
    DEBUG_LOG("deinit inputdevice");
    if (g_controllerInput) {
        g_controllerInput->Unacquire();
    }
    DEBUG_LOG("deinit ok");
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
// Sets all force-feedback effects to 0 and starts their timers anew.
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
// Drops the requests for pause, camera and reset.
void CarInput::ClearOneShots()
{
    pauseButton = 0;
    cameraButton = 0;
    resetButton = 0;
}

// FUNCTION: RALLYTROPHY 0x458950
// -1 = full left, 1 = full right. The analog setters and the digital ones below switch the control between the two kinds of input.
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

#include "float_to_int.h"

// The bits of a float, for the integer compares of the original (as in trace_ray.cpp and triangle_math.cpp).
static inline int FloatBits(const float& f) { return *(const int*)&f; }

// The strongest contact of the step.
// fakematch: 2026-12-28 (iteration 364): the accessor is ours and has one user; with the member read directly Update is 1389 bytes long instead of 1393 (each of the two
// reads is a value of its own, as an accessor's is).
static inline float MaxStrength(const Car* car) { return car->maxStrength; }

// FUNCTION: RALLYTROPHY 0x458b30
// One step of dtMs: the force feedback, then the pedals and the steering go to the car, and with flag 0 the gears.
// The spring and rumble effects are set every 100 ms, friction and the slow rumble too, 50 ms later. Digital pedals move with the rates above.
// The FloatToInt() helper must be used (not raw __asm fld/fistp blocks): inline asm in the body changes VC6's register
// choice (car leaves ebx); use plain `timerA -= dtMs; timerB -= dtMs;` with the bools in-block.
// History: analysis/history/car_input.md
void CarInput::Update(Car* car, int dtMs, int flag)
{
    float dt = dtMs * kMsToSeconds;
    feedback = feedback - dt * 0.7f;
    if (MaxStrength(car) > feedback) {
        feedback = MaxStrength(car);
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
            // w: strength of the centring, mostly from the front wheels. t: pull to one side, from the squared difference of the two front
            // spring forces relative to a quarter of the weight (2.4525 = 9.81 / 4), and from the damage of the steering.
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
            // Rumble from the roughness under the front wheels, from 5 m/s and in full from 20 m/s; its period falls from 0.2 s to 0.025 s
            // (given in microseconds). A hit (feedback) is mixed in by strength.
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
// Shifts to the gear that the automatic gearbox would choose.
void Car::ShiftToSelectedGear()
{
    drivetrain.ShiftTo(drivetrain.SelectGear());
}

// FUNCTION: RALLYTROPHY 0x4590d0
// Automatic gearbox: shifts to the gear the drivetrain selects. After a shift the opposite direction is blocked for 1.4 s.
// The reverse button works below 10 m/s only.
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
// Manual gearbox: carries out the requested step or gear (-10 = none).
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
