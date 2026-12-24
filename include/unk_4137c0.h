/* 2026-12-14 (iteration 175): src/unk_4137c0.cpp merged into src/unk_40c790.cpp (the Stage body TU); TextureCacheState unified in texture_loader.h.
 * Race scene setup (0x4137c0): flares/sky from the flare ini, weather, skid marks, car environment sprites.
 * Include after unk_481390.h, rallytrophy.h, unk_47c460.h, unk_4758b0.h, unk_474c50.h, unk_472c90.h and
 * unk_465e90.h. Layout is raw (offsets in the source); the owning class is unknown. */
#ifndef UNK_4137C0_H
#define UNK_4137C0_H
#include "nullstr.h"

// 2026-12-24 (iteration 340): FlareStringBase, FlareString and FlareStringInl had no user left (commit 14e29c31).
// 2026-12-18 (iteration 264): Stage::InitEnvironment builds the flare path with the real std::operator+(const char*, const string&)
// (0x408fd0); FlarePath had no other user. Old line:
#if 0
TmpString FlarePath(const char* prefix, const FlareString& name); // 0x408fd0: operator+(const char*, string)
#endif

// 2026-12-21 (iteration 286): StPath (texDir's type) instead of FlareString -- the cast at Stage::Stage's call is retired; all 42 functions of src/unk_40c790.cpp and the 110 in the other stage.h TUs identical. Old line (commit b870862):
// TmpString MissingText2(const FlareString& prefix, const char* name);
// 2026-12-23 (iteration 323): std::string. Previous line: commit 1a3dffb7.
std::string MissingText2(const std::string& prefix, const char* name); // 0x409130

#if 0 // 2026-12-15 (iteration 234): SceneSetup is the Stage (Stage::InitEnvironment, include/stage.h)
class SceneSetup {
public:
    void FUN_004137c0(const FlareString& dir); // 0x4137c0 (thiscall, ret 4)
};
#endif
#endif
