#ifndef UNK_411600_H
#define UNK_411600_H
#include <string>
// Stage (the object built by 0x40c9b0, stage number at +4): race scene configuration parser.
// Members are named after the ini keys LoadConfig reads. Offsets 0x00-0x03 and the pads are unknown.
class StageConfigLoader {
public:
    void LoadConfig(const char* path);   // 0x411600: Animal*/Fog*/Color/Dynamics/Sound keys, then CPU split times
    char pad0[4];
    int stageNumber; // 0x4
    std::string stageName; // 0x8
    // fakematch: the unknown gap is split in six pads; LoadConfig's register/operand choices depend on the number of
    // declarations in the unit (any added or removed symbol flips it), and this count is one that stays exact.
    char pad18[0x40]; char pad58[0x40]; char pad98[0x40]; char padd8[0x40]; char pad118[0x40]; char pad158[0x48];
    float flareAlphaScale; // 0x1a0
    int fogMode; // 0x1a4
    char fogB, fogG, fogR; unsigned char fogA; // 0x1a8: fog colour bytes (FogColor rounded, 0 at 0x1ab)
    float fogRange[2]; // 0x1ac
    float fogDensity; // 0x1b4
    float skidMarkColor[3]; // 0x1b8
    float ambientColor[3]; // 0x1c4
    float sunColorStatic[3]; // 0x1d0
    float sunColorDynamic[3]; // 0x1dc
    float shadowRange[2]; // 0x1e8
    float shadowScale[2]; // 0x1f0
    float particleColor[4]; // 0x1f8
    float interiorWindowColor[4]; // 0x208
    int lensFlare; // 0x218
    std::string lensFlareSettings; // 0x21c
    int weatherEffect; // 0x22c
    float driveLightIntensity; // 0x230
    float animalSpeed[2]; // 0x234
    float animalAnimationSpeed; // 0x23c
    float animalActivateDistance; // 0x240
    float animalScareDistance; // 0x244
    float animalPropability; // 0x248
    int dynamics[20]; // 0x24c: R0-R4, T0-T9, S0-S4
    float elasticity[20]; // 0x29c: R0-R4, T0-T9, S0-S4
    char pad2ec[0x50];
    int reset[20]; // 0x33c: R0-R4, T0-T9, S0-S4
    float forceRange[20][2]; // 0x38c: R0-R4, T0-T9, S0-S4
    float bodyFriction[20]; // 0x42c: R0-R4, T0-T9, S0-S4
    float roughness[20]; // 0x47c: R0-R4, T0-T9, S0-S4
    int sparks[20]; // 0x4cc: R0-R4, T0-T9, S0-S4
    int splash[20]; // 0x51c: R0-R4, T0-T9, S0-S4
    int skidmark[20]; // 0x56c: R0-R4, T0-T9, S0-S4
    int effect1[20]; // 0x5bc: R0-R4, T0-T9, S0-S4
    int effect2[20]; // 0x60c: R0-R4, T0-T9, S0-S4
    float splashColor[4][4]; // 0x65c
    float splashRate[4]; // 0x69c
    char pad6ac[0x1d1c];
    std::string sounds[15]; // 0x23c8: R0-R4, T0-T9 Sound
    char pad24b8[0x20];
    float commentTimes[3]; // 0x24d8
    int cpuSplitMs[10]; // 0x24e4: CPUSplit0-9 for the difficulty level, in ms
    int cpuSplitScaledMs[10]; // 0x250c: same, times the per-level factor
};
#endif
