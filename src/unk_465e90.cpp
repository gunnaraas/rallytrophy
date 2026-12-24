// Car setup (0x465e90-0x46669f): tyre dynamics loader and the four preset setters.
// Map: analysis/range-4649f0.md section 3 (file F4; stub 0x466670).
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_46a8a0.h"
#include "unk_465e90.h"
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

extern char g_tireSetNumberText[];            // scratch buffer for the set number [0x5093f8]

static inline int Bal(int a) { return a + 1; }
static __forceinline void Put3(float* d, const TyreF3& r, const float* k)
{
    *(int*)&d[0] = r.i[0];
    *(int*)&d[1] = r.i[1];
    *(int*)&d[2] = r.i[2];
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    { float c_ = d[1]; d[1] = k[1] * c_; }
    { float c_ = d[2]; d[2] = k[2] * c_; }
}
static __forceinline void Put3x(float* d, const TyreF3& r, const float* k)
{
    *(int*)&d[0] = r.i[0];
    float v0 = k[0] * d[0];
    *(int*)&d[1] = r.i[1];
    *(volatile int*)&d[2] = r.i[2]; // fakematch: orders the d[1]/d[2] copy stores like the original
    d[0] = v0;
    { float c_ = k[1]; d[1] = c_ * d[1]; }
    { float c_ = k[2]; d[2] = c_ * d[2]; }
}
static __forceinline void Put2y(float* d, const TyreF2& r, const float* k)
{
    *(int*)&d[0] = r.i[0];
    *(int*)&d[1] = r.i[1];
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    { float c_ = k[1]; d[1] = c_ * d[1]; }
}
// original: FUN_00465e90
static __forceinline void Put2x(float* d, const TyreF2& r, const float* k)
{
    *(int*)&d[0] = r.i[0];
    { float c_ = k[0]; d[0] = c_ * d[0]; }
    *(int*)&d[1] = r.i[1];
    { float c_ = d[1]; d[1] = k[1] * c_; }
}
// FUNCTION: RALLYTROPHY 0x465e90
// Put3x has a volatile d[2] store (fakematch); the record and cp are derived from surface[i] inside the loop body,
// cp = &zStiffness.v[1] gives the +0x18 bias, and __forceinline Put3 / Put3x / Put2y helpers fix the operand orders.
// History: analysis/history/unk_465e90.md
void Car::LoadTyreDynamics(int value)
{
    CarSetupView* v = (CarSetupView*)this;
    unsigned int checksum[5] = { 0x660b, 0xe153, 0x8cb3, 0xb053, 0x080e };
    v->setup.value[0] = value;
    PathString path("data/global/dynamics/tire");
    path.Add(itoa(value, g_tireSetNumberText, 10));
    path.Add("dynamics.ini");
    Config config;
    config.Define(TyreKeys, 270);
    if (!config.Load(path.c_str(), true, true, checksum[value])) {
        throw std::runtime_error(AsString(
            PathString(MissingText(PathString("Missing variables in file: "), path.c_str()).c_str())));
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
    const TyreSurface* scale = &v->tyreScale[value];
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
        TyreSurface* s_ = &v->tyreSurface[i];
        float* cp = &s_->zStiffness.v[1];
        s_->rollingResistance = config.GetFloat(rollingResistance) * scale->rollingResistance;
        s_->inducedDrag = config.GetFloat(inducedDrag) * scale->inducedDrag;
        s_->pneumaticTrail = config.GetFloat(pneumaticTrail) * scale->pneumaticTrail;
        s_->pneumaticOffset = config.GetFloat(pneumaticOffset) * scale->pneumaticOffset;
        Put3(&cp[-1], *(const TyreF3*)&config.GetVector3(zStiffness), scale->zStiffness.v);
        Put3x(&cp[2], *(const TyreF3*)&config.GetVector3(xStiffness), scale->xStiffness.v);
        {
            const TyreF2& r = *(const TyreF2*)&config.GetVector2(cStiffness);
            *(int*)&cp[5] = r.i[0];
            *(int*)&cp[6] = r.i[1];
        }
        { float c_ = cp[5]; cp[5] = scale->cStiffness.v[0] * c_; }
        { float c_ = scale->cStiffness.v[1]; cp[6] = c_ * cp[6]; }
        Put2x(&cp[7], *(const TyreF2*)&config.GetVector2(zFriction), scale->zFriction.v);
        Put2y(&cp[9], *(const TyreF2*)&config.GetVector2(xFriction), scale->xFriction.v);
    }
    Bal(1); Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
}
// original: FUN_00466500
// FUNCTION: RALLYTROPHY 0x466500
void Car::SetGearingPreset(int value)
{
    setup[1] = value;
    drivetrain.SetGearing(value);
}

static __forceinline void SetRate(CarSetupView* v, int wheel, float rate)
{
    v->spring[wheel].rate = rate;
}

// FUNCTION: RALLYTROPHY 0x466520
// SYMBOL: ?SetSuspensionPreset@Car@@QAEXH@Z
// original: FUN_00466520
// Suspension preset: the four setup-derived values are stored before the four ApplyWheel calls.
// The rates are `wheel[n].rate` of a typed CarWheelSetup array (stride 0x34) written through a forceinline
// SetRate(v, n, rate).
// History: analysis/history/unk_465e90.md
void Car::SetSuspensionPreset(int value)
{
    CarSetupView* v = (CarSetupView*)this;
    v->setup.value[2] = value;
    SetRate(v, 0, v->springTable[v->setup.value[2]]);
    SetRate(v, 1, v->springTable[v->setup.value[2]]);
    SetRate(v, 2, v->damperTable[v->setup.value[2]]);
    SetRate(v, 3, v->damperTable[v->setup.value[2]]);
    ApplyWheel(0);
    ApplyWheel(1);
    ApplyWheel(2);
    ApplyWheel(3);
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
    lockLeft = tireTurnAngleIn * scale[value];
    lockRight = tireTurnAngleOut * scale[value];
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x466670
// SYMBOL: _$E23
typedef void Generated_466670();

// FUNCTION: RALLYTROPHY 0x466690
// SYMBOL: _$E22
typedef void Generated_466690();
