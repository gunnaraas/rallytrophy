// Car setup (0x465e90-0x46669f): tyre dynamics loader and the four preset setters.
// Formerly src/unk_465e90.cpp.
// Map: analysis/range-4649f0.md section 3 (file F4; stub 0x466670).
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include "car_setup.h"
#include "config_type.h"
#include <stdlib.h>

// Keys of tire<N>dynamics.ini (0x4fbed8, 30 surfaces x 9 keys).
ConfigKey TyreKeys[270] = {
    { "Dyn00RollingResistance", CONFIG_FLOAT },
    { "Dyn00InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn00PneumaticTrail", CONFIG_FLOAT },
    { "Dyn00PneumaticOffset", CONFIG_FLOAT },
    { "Dyn00ZStiffness", CONFIG_VECTOR3 },
    { "Dyn00XStiffness", CONFIG_VECTOR3 },
    { "Dyn00CStiffness", CONFIG_VECTOR2 },
    { "Dyn00ZFriction", CONFIG_VECTOR2 },
    { "Dyn00XFriction", CONFIG_VECTOR2 },
    { "Dyn01RollingResistance", CONFIG_FLOAT },
    { "Dyn01InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn01PneumaticTrail", CONFIG_FLOAT },
    { "Dyn01PneumaticOffset", CONFIG_FLOAT },
    { "Dyn01ZStiffness", CONFIG_VECTOR3 },
    { "Dyn01XStiffness", CONFIG_VECTOR3 },
    { "Dyn01CStiffness", CONFIG_VECTOR2 },
    { "Dyn01ZFriction", CONFIG_VECTOR2 },
    { "Dyn01XFriction", CONFIG_VECTOR2 },
    { "Dyn02RollingResistance", CONFIG_FLOAT },
    { "Dyn02InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn02PneumaticTrail", CONFIG_FLOAT },
    { "Dyn02PneumaticOffset", CONFIG_FLOAT },
    { "Dyn02ZStiffness", CONFIG_VECTOR3 },
    { "Dyn02XStiffness", CONFIG_VECTOR3 },
    { "Dyn02CStiffness", CONFIG_VECTOR2 },
    { "Dyn02ZFriction", CONFIG_VECTOR2 },
    { "Dyn02XFriction", CONFIG_VECTOR2 },
    { "Dyn03RollingResistance", CONFIG_FLOAT },
    { "Dyn03InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn03PneumaticTrail", CONFIG_FLOAT },
    { "Dyn03PneumaticOffset", CONFIG_FLOAT },
    { "Dyn03ZStiffness", CONFIG_VECTOR3 },
    { "Dyn03XStiffness", CONFIG_VECTOR3 },
    { "Dyn03CStiffness", CONFIG_VECTOR2 },
    { "Dyn03ZFriction", CONFIG_VECTOR2 },
    { "Dyn03XFriction", CONFIG_VECTOR2 },
    { "Dyn04RollingResistance", CONFIG_FLOAT },
    { "Dyn04InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn04PneumaticTrail", CONFIG_FLOAT },
    { "Dyn04PneumaticOffset", CONFIG_FLOAT },
    { "Dyn04ZStiffness", CONFIG_VECTOR3 },
    { "Dyn04XStiffness", CONFIG_VECTOR3 },
    { "Dyn04CStiffness", CONFIG_VECTOR2 },
    { "Dyn04ZFriction", CONFIG_VECTOR2 },
    { "Dyn04XFriction", CONFIG_VECTOR2 },
    { "Dyn05RollingResistance", CONFIG_FLOAT },
    { "Dyn05InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn05PneumaticTrail", CONFIG_FLOAT },
    { "Dyn05PneumaticOffset", CONFIG_FLOAT },
    { "Dyn05ZStiffness", CONFIG_VECTOR3 },
    { "Dyn05XStiffness", CONFIG_VECTOR3 },
    { "Dyn05CStiffness", CONFIG_VECTOR2 },
    { "Dyn05ZFriction", CONFIG_VECTOR2 },
    { "Dyn05XFriction", CONFIG_VECTOR2 },
    { "Dyn06RollingResistance", CONFIG_FLOAT },
    { "Dyn06InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn06PneumaticTrail", CONFIG_FLOAT },
    { "Dyn06PneumaticOffset", CONFIG_FLOAT },
    { "Dyn06ZStiffness", CONFIG_VECTOR3 },
    { "Dyn06XStiffness", CONFIG_VECTOR3 },
    { "Dyn06CStiffness", CONFIG_VECTOR2 },
    { "Dyn06ZFriction", CONFIG_VECTOR2 },
    { "Dyn06XFriction", CONFIG_VECTOR2 },
    { "Dyn07RollingResistance", CONFIG_FLOAT },
    { "Dyn07InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn07PneumaticTrail", CONFIG_FLOAT },
    { "Dyn07PneumaticOffset", CONFIG_FLOAT },
    { "Dyn07ZStiffness", CONFIG_VECTOR3 },
    { "Dyn07XStiffness", CONFIG_VECTOR3 },
    { "Dyn07CStiffness", CONFIG_VECTOR2 },
    { "Dyn07ZFriction", CONFIG_VECTOR2 },
    { "Dyn07XFriction", CONFIG_VECTOR2 },
    { "Dyn08RollingResistance", CONFIG_FLOAT },
    { "Dyn08InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn08PneumaticTrail", CONFIG_FLOAT },
    { "Dyn08PneumaticOffset", CONFIG_FLOAT },
    { "Dyn08ZStiffness", CONFIG_VECTOR3 },
    { "Dyn08XStiffness", CONFIG_VECTOR3 },
    { "Dyn08CStiffness", CONFIG_VECTOR2 },
    { "Dyn08ZFriction", CONFIG_VECTOR2 },
    { "Dyn08XFriction", CONFIG_VECTOR2 },
    { "Dyn09RollingResistance", CONFIG_FLOAT },
    { "Dyn09InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn09PneumaticTrail", CONFIG_FLOAT },
    { "Dyn09PneumaticOffset", CONFIG_FLOAT },
    { "Dyn09ZStiffness", CONFIG_VECTOR3 },
    { "Dyn09XStiffness", CONFIG_VECTOR3 },
    { "Dyn09CStiffness", CONFIG_VECTOR2 },
    { "Dyn09ZFriction", CONFIG_VECTOR2 },
    { "Dyn09XFriction", CONFIG_VECTOR2 },
    { "Dyn10RollingResistance", CONFIG_FLOAT },
    { "Dyn10InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn10PneumaticTrail", CONFIG_FLOAT },
    { "Dyn10PneumaticOffset", CONFIG_FLOAT },
    { "Dyn10ZStiffness", CONFIG_VECTOR3 },
    { "Dyn10XStiffness", CONFIG_VECTOR3 },
    { "Dyn10CStiffness", CONFIG_VECTOR2 },
    { "Dyn10ZFriction", CONFIG_VECTOR2 },
    { "Dyn10XFriction", CONFIG_VECTOR2 },
    { "Dyn11RollingResistance", CONFIG_FLOAT },
    { "Dyn11InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn11PneumaticTrail", CONFIG_FLOAT },
    { "Dyn11PneumaticOffset", CONFIG_FLOAT },
    { "Dyn11ZStiffness", CONFIG_VECTOR3 },
    { "Dyn11XStiffness", CONFIG_VECTOR3 },
    { "Dyn11CStiffness", CONFIG_VECTOR2 },
    { "Dyn11ZFriction", CONFIG_VECTOR2 },
    { "Dyn11XFriction", CONFIG_VECTOR2 },
    { "Dyn12RollingResistance", CONFIG_FLOAT },
    { "Dyn12InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn12PneumaticTrail", CONFIG_FLOAT },
    { "Dyn12PneumaticOffset", CONFIG_FLOAT },
    { "Dyn12ZStiffness", CONFIG_VECTOR3 },
    { "Dyn12XStiffness", CONFIG_VECTOR3 },
    { "Dyn12CStiffness", CONFIG_VECTOR2 },
    { "Dyn12ZFriction", CONFIG_VECTOR2 },
    { "Dyn12XFriction", CONFIG_VECTOR2 },
    { "Dyn13RollingResistance", CONFIG_FLOAT },
    { "Dyn13InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn13PneumaticTrail", CONFIG_FLOAT },
    { "Dyn13PneumaticOffset", CONFIG_FLOAT },
    { "Dyn13ZStiffness", CONFIG_VECTOR3 },
    { "Dyn13XStiffness", CONFIG_VECTOR3 },
    { "Dyn13CStiffness", CONFIG_VECTOR2 },
    { "Dyn13ZFriction", CONFIG_VECTOR2 },
    { "Dyn13XFriction", CONFIG_VECTOR2 },
    { "Dyn14RollingResistance", CONFIG_FLOAT },
    { "Dyn14InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn14PneumaticTrail", CONFIG_FLOAT },
    { "Dyn14PneumaticOffset", CONFIG_FLOAT },
    { "Dyn14ZStiffness", CONFIG_VECTOR3 },
    { "Dyn14XStiffness", CONFIG_VECTOR3 },
    { "Dyn14CStiffness", CONFIG_VECTOR2 },
    { "Dyn14ZFriction", CONFIG_VECTOR2 },
    { "Dyn14XFriction", CONFIG_VECTOR2 },
    { "Dyn15RollingResistance", CONFIG_FLOAT },
    { "Dyn15InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn15PneumaticTrail", CONFIG_FLOAT },
    { "Dyn15PneumaticOffset", CONFIG_FLOAT },
    { "Dyn15ZStiffness", CONFIG_VECTOR3 },
    { "Dyn15XStiffness", CONFIG_VECTOR3 },
    { "Dyn15CStiffness", CONFIG_VECTOR2 },
    { "Dyn15ZFriction", CONFIG_VECTOR2 },
    { "Dyn15XFriction", CONFIG_VECTOR2 },
    { "Dyn16RollingResistance", CONFIG_FLOAT },
    { "Dyn16InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn16PneumaticTrail", CONFIG_FLOAT },
    { "Dyn16PneumaticOffset", CONFIG_FLOAT },
    { "Dyn16ZStiffness", CONFIG_VECTOR3 },
    { "Dyn16XStiffness", CONFIG_VECTOR3 },
    { "Dyn16CStiffness", CONFIG_VECTOR2 },
    { "Dyn16ZFriction", CONFIG_VECTOR2 },
    { "Dyn16XFriction", CONFIG_VECTOR2 },
    { "Dyn17RollingResistance", CONFIG_FLOAT },
    { "Dyn17InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn17PneumaticTrail", CONFIG_FLOAT },
    { "Dyn17PneumaticOffset", CONFIG_FLOAT },
    { "Dyn17ZStiffness", CONFIG_VECTOR3 },
    { "Dyn17XStiffness", CONFIG_VECTOR3 },
    { "Dyn17CStiffness", CONFIG_VECTOR2 },
    { "Dyn17ZFriction", CONFIG_VECTOR2 },
    { "Dyn17XFriction", CONFIG_VECTOR2 },
    { "Dyn18RollingResistance", CONFIG_FLOAT },
    { "Dyn18InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn18PneumaticTrail", CONFIG_FLOAT },
    { "Dyn18PneumaticOffset", CONFIG_FLOAT },
    { "Dyn18ZStiffness", CONFIG_VECTOR3 },
    { "Dyn18XStiffness", CONFIG_VECTOR3 },
    { "Dyn18CStiffness", CONFIG_VECTOR2 },
    { "Dyn18ZFriction", CONFIG_VECTOR2 },
    { "Dyn18XFriction", CONFIG_VECTOR2 },
    { "Dyn19RollingResistance", CONFIG_FLOAT },
    { "Dyn19InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn19PneumaticTrail", CONFIG_FLOAT },
    { "Dyn19PneumaticOffset", CONFIG_FLOAT },
    { "Dyn19ZStiffness", CONFIG_VECTOR3 },
    { "Dyn19XStiffness", CONFIG_VECTOR3 },
    { "Dyn19CStiffness", CONFIG_VECTOR2 },
    { "Dyn19ZFriction", CONFIG_VECTOR2 },
    { "Dyn19XFriction", CONFIG_VECTOR2 },
    { "Dyn20RollingResistance", CONFIG_FLOAT },
    { "Dyn20InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn20PneumaticTrail", CONFIG_FLOAT },
    { "Dyn20PneumaticOffset", CONFIG_FLOAT },
    { "Dyn20ZStiffness", CONFIG_VECTOR3 },
    { "Dyn20XStiffness", CONFIG_VECTOR3 },
    { "Dyn20CStiffness", CONFIG_VECTOR2 },
    { "Dyn20ZFriction", CONFIG_VECTOR2 },
    { "Dyn20XFriction", CONFIG_VECTOR2 },
    { "Dyn21RollingResistance", CONFIG_FLOAT },
    { "Dyn21InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn21PneumaticTrail", CONFIG_FLOAT },
    { "Dyn21PneumaticOffset", CONFIG_FLOAT },
    { "Dyn21ZStiffness", CONFIG_VECTOR3 },
    { "Dyn21XStiffness", CONFIG_VECTOR3 },
    { "Dyn21CStiffness", CONFIG_VECTOR2 },
    { "Dyn21ZFriction", CONFIG_VECTOR2 },
    { "Dyn21XFriction", CONFIG_VECTOR2 },
    { "Dyn22RollingResistance", CONFIG_FLOAT },
    { "Dyn22InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn22PneumaticTrail", CONFIG_FLOAT },
    { "Dyn22PneumaticOffset", CONFIG_FLOAT },
    { "Dyn22ZStiffness", CONFIG_VECTOR3 },
    { "Dyn22XStiffness", CONFIG_VECTOR3 },
    { "Dyn22CStiffness", CONFIG_VECTOR2 },
    { "Dyn22ZFriction", CONFIG_VECTOR2 },
    { "Dyn22XFriction", CONFIG_VECTOR2 },
    { "Dyn23RollingResistance", CONFIG_FLOAT },
    { "Dyn23InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn23PneumaticTrail", CONFIG_FLOAT },
    { "Dyn23PneumaticOffset", CONFIG_FLOAT },
    { "Dyn23ZStiffness", CONFIG_VECTOR3 },
    { "Dyn23XStiffness", CONFIG_VECTOR3 },
    { "Dyn23CStiffness", CONFIG_VECTOR2 },
    { "Dyn23ZFriction", CONFIG_VECTOR2 },
    { "Dyn23XFriction", CONFIG_VECTOR2 },
    { "Dyn24RollingResistance", CONFIG_FLOAT },
    { "Dyn24InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn24PneumaticTrail", CONFIG_FLOAT },
    { "Dyn24PneumaticOffset", CONFIG_FLOAT },
    { "Dyn24ZStiffness", CONFIG_VECTOR3 },
    { "Dyn24XStiffness", CONFIG_VECTOR3 },
    { "Dyn24CStiffness", CONFIG_VECTOR2 },
    { "Dyn24ZFriction", CONFIG_VECTOR2 },
    { "Dyn24XFriction", CONFIG_VECTOR2 },
    { "Dyn25RollingResistance", CONFIG_FLOAT },
    { "Dyn25InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn25PneumaticTrail", CONFIG_FLOAT },
    { "Dyn25PneumaticOffset", CONFIG_FLOAT },
    { "Dyn25ZStiffness", CONFIG_VECTOR3 },
    { "Dyn25XStiffness", CONFIG_VECTOR3 },
    { "Dyn25CStiffness", CONFIG_VECTOR2 },
    { "Dyn25ZFriction", CONFIG_VECTOR2 },
    { "Dyn25XFriction", CONFIG_VECTOR2 },
    { "Dyn26RollingResistance", CONFIG_FLOAT },
    { "Dyn26InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn26PneumaticTrail", CONFIG_FLOAT },
    { "Dyn26PneumaticOffset", CONFIG_FLOAT },
    { "Dyn26ZStiffness", CONFIG_VECTOR3 },
    { "Dyn26XStiffness", CONFIG_VECTOR3 },
    { "Dyn26CStiffness", CONFIG_VECTOR2 },
    { "Dyn26ZFriction", CONFIG_VECTOR2 },
    { "Dyn26XFriction", CONFIG_VECTOR2 },
    { "Dyn27RollingResistance", CONFIG_FLOAT },
    { "Dyn27InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn27PneumaticTrail", CONFIG_FLOAT },
    { "Dyn27PneumaticOffset", CONFIG_FLOAT },
    { "Dyn27ZStiffness", CONFIG_VECTOR3 },
    { "Dyn27XStiffness", CONFIG_VECTOR3 },
    { "Dyn27CStiffness", CONFIG_VECTOR2 },
    { "Dyn27ZFriction", CONFIG_VECTOR2 },
    { "Dyn27XFriction", CONFIG_VECTOR2 },
    { "Dyn28RollingResistance", CONFIG_FLOAT },
    { "Dyn28InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn28PneumaticTrail", CONFIG_FLOAT },
    { "Dyn28PneumaticOffset", CONFIG_FLOAT },
    { "Dyn28ZStiffness", CONFIG_VECTOR3 },
    { "Dyn28XStiffness", CONFIG_VECTOR3 },
    { "Dyn28CStiffness", CONFIG_VECTOR2 },
    { "Dyn28ZFriction", CONFIG_VECTOR2 },
    { "Dyn28XFriction", CONFIG_VECTOR2 },
    { "Dyn29RollingResistance", CONFIG_FLOAT },
    { "Dyn29InducedDragCoeff", CONFIG_FLOAT },
    { "Dyn29PneumaticTrail", CONFIG_FLOAT },
    { "Dyn29PneumaticOffset", CONFIG_FLOAT },
    { "Dyn29ZStiffness", CONFIG_VECTOR3 },
    { "Dyn29XStiffness", CONFIG_VECTOR3 },
    { "Dyn29CStiffness", CONFIG_VECTOR2 },
    { "Dyn29ZFriction", CONFIG_VECTOR2 },
    { "Dyn29XFriction", CONFIG_VECTOR2 },};

char g_tireSetNumberText[32];  // 0x5093f8: _itoa scratch buffer for the set number

// fakematch: 2026-12-24 (iteration 340): one scale helper per field, its named factors give the original's operand orders; the natural
// form is one `d[i] *= k[i]` per vector (32 bytes differ, operand orders only).
static inline void ScaleZ(float* d, const float* k)
{
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    { float c_ = d[1]; d[1] = k[1] * c_; }
    { float c_ = d[2]; d[2] = k[2] * c_; }
}
static inline void ScaleX(float* d, const float* k)
{
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    { float c_ = k[1]; d[1] = c_ * d[1]; }
    { float c_ = k[2]; d[2] = c_ * d[2]; }
}
static inline void ScaleC(float* d, const float* k)
{
    { float c_ = d[0]; d[0] = k[0] * c_; }
    { float c_ = k[1]; d[1] = c_ * d[1]; }
}
static inline void ScaleZF(float* d, const float* k)
{
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    { float c_ = d[1]; d[1] = k[1] * c_; }
}
static inline void ScaleXF(float* d, const float* k)
{
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    { float c_ = k[1]; d[1] = c_ * d[1]; }
}
// FUNCTION: RALLYTROPHY 0x465e90
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// 2026-12-24 (iteration 340): std::string, and each vector is assigned (TyreF2 / TyreF3::operator=) and then scaled: ten inline sites, which
// the volatile store, the __forceinline Put helpers and six discarded Bal(1) calls stood for (commit 14e29c31).
// History: analysis/history/car_setup.md
void Car::LoadTyreDynamics(int value)
{
    unsigned int checksum[5] = { 0x660b, 0xe153, 0x8cb3, 0xb053, 0x080e };
    setup[0] = value;
    std::string path("data/global/dynamics/tire");
    path += itoa(value, g_tireSetNumberText, 10);
    path += "dynamics.ini";
    Config config;
    config.Define(TyreKeys, 270);
    if (!config.Load(path.c_str(), true, true, checksum[value])) {
        throw std::runtime_error((std::string("Missing variables in file: ") + path.c_str()).c_str());
    }
    char rollingResistance[] = "Dyn00RollingResistance";
    char inducedDrag[] = "Dyn00InducedDragCoeff";
    char pneumaticTrail[] = "Dyn00PneumaticTrail";
    char pneumaticOffset[] = "Dyn00PneumaticOffset";
    char zStiffness[] = "Dyn00ZStiffness";
    char xStiffness[] = "Dyn00XStiffness";
    char cStiffness[] = "Dyn00CStiffness";
    char zFriction[] = "Dyn00ZFriction";
    char xFriction[] = "Dyn00XFriction";
    const TyreSurface* scale = (TyreSurface*)&tireSets[value];
    for (int i = 0; i < 30; i++) {
        int tens = i / 10;
        int ones = i % 10;
        rollingResistance[3] = (char)(tens + '0');
        inducedDrag[3] = (char)(tens + '0');
        pneumaticTrail[3] = (char)(tens + '0');
        pneumaticOffset[3] = (char)(tens + '0');
        zStiffness[3] = (char)(tens + '0');
        xStiffness[3] = (char)(tens + '0');
        cStiffness[3] = (char)(tens + '0');
        zFriction[3] = (char)(tens + '0');
        xFriction[3] = (char)(tens + '0');
        rollingResistance[4] = (char)(ones + '0');
        inducedDrag[4] = (char)(ones + '0');
        pneumaticTrail[4] = (char)(ones + '0');
        pneumaticOffset[4] = (char)(ones + '0');
        zStiffness[4] = (char)(ones + '0');
        xStiffness[4] = (char)(ones + '0');
        cStiffness[4] = (char)(ones + '0');
        zFriction[4] = (char)(ones + '0');
        xFriction[4] = (char)(ones + '0');
        TyreSurface* s_ = (TyreSurface*)&tyreSurface[i];
        s_->rollingResistance = config.GetFloat(rollingResistance) * scale->rollingResistance;
        s_->inducedDrag = config.GetFloat(inducedDrag) * scale->inducedDrag;
        s_->pneumaticTrail = config.GetFloat(pneumaticTrail) * scale->pneumaticTrail;
        s_->pneumaticOffset = config.GetFloat(pneumaticOffset) * scale->pneumaticOffset;
        s_->zStiffness = config.GetVector3(zStiffness);
        ScaleZ(s_->zStiffness.v, scale->zStiffness.v);
        s_->xStiffness = config.GetVector3(xStiffness);
        ScaleX(s_->xStiffness.v, scale->xStiffness.v);
        s_->cStiffness = config.GetVector2(cStiffness);
        ScaleC(s_->cStiffness.v, scale->cStiffness.v);
        s_->zFriction = config.GetVector2(zFriction);
        ScaleZF(s_->zFriction.v, scale->zFriction.v);
        s_->xFriction = config.GetVector2(xFriction);
        ScaleXF(s_->xFriction.v, scale->xFriction.v);
    }
}
// original: FUN_00466500
// FUNCTION: RALLYTROPHY 0x466500
void Car::SetGearingPreset(int value)
{
    setup[1] = value;
    drivetrain.SetGearing(value);
}

// fakematch: 2026-12-25 (iteration 363, untagged until now): the setter is ours and has one user; `spring[0].rest = frontRest[setup[2]]` and so on give 102 bytes instead of 111.
static inline void SetRestLength(CarSpring& spring, float rate)
{
    spring.rest = rate;
}

// FUNCTION: RALLYTROPHY 0x466520
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// SYMBOL: ?SetSuspensionPreset@Car@@QAEXH@Z
// original: FUN_00466520
// Suspension preset: the four setup-derived values are stored before the four ApplyWheel calls.
// The rates are `wheel[n].rate` of a typed CarWheelSetup array (stride 0x34) written through a forceinline
// SetRate(v, n, rate).
// History: analysis/history/car_setup.md
void Car::SetSuspensionPreset(int value)
{
    setup[2] = value;
    SetRestLength(spring[0], frontRest[setup[2]]);
    SetRestLength(spring[1], frontRest[setup[2]]);
    SetRestLength(spring[2], rearRest[setup[2]]);
    SetRestLength(spring[3], rearRest[setup[2]]);
    ApplyWheelDamage(0);
    ApplyWheelDamage(1);
    ApplyWheelDamage(2);
    ApplyWheelDamage(3);
}

// original: FUN_00466590
// FUNCTION: RALLYTROPHY 0x466590
void Car::SetBalancePreset(int value)
{
    setup[3] = value;
    switch (value) {
    case 0:
        brakeFrontShare = brakeBalance.x;
        break;
    case 1:
        brakeFrontShare = (brakeBalance.y + brakeBalance.x) * 0.5f;
        break;
    case 2:
        brakeFrontShare = brakeBalance.y;
        break;
    case 3:
        brakeFrontShare = (brakeBalance.z + brakeBalance.y) * 0.5f;
        break;
    case 4:
        brakeFrontShare = brakeBalance.z;
        break;
    }
}

// original: FUN_00466610
// FUNCTION: RALLYTROPHY 0x466610
void Car::SetSteeringPreset(int value)
{
    float scale[5] = { 0.75f, 0.875f, 1.0f, 1.125f, 1.25f };
    setup[4] = value;
    lockIn = tireTurnAngleIn * scale[value];
    lockOut = tireTurnAngleOut * scale[value];
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x466670
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x466690
// SYMBOL: _$E22
