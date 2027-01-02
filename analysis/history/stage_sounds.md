# Attempt history: src/stage_sounds.cpp (formerly src/unk_414fe0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x414fe0 `void StageSounds::FUN_00414fe0(PlaceObj* o)`

Was: NONMATCHING: built 204 vs original 205 bytes: in the inlined Chars6 the original keeps the buffer pointer in eax and the character in cl
(cmp cl,0xff = 3 bytes); we get ecx/al. Tried ~15 forms (p vs ptr locals, c scope/type, branch order).
2026-12-03: also tried unsigned c, p/q pointer locals, c in first test, split c reads, swapped Copy/Tidy branches, register c: no change.
2026-12-03 (rung 2): ~45 more variants (RC refcount macro/unsigned char, Shared() helper, c scope/init/int, ptr locals, MaxSize forms, branch order): all 204 bytes; only n!=0-first else-if reaches 205 but changes layout (worse).
2026-12-03: real std::string (name[6], at(6), c_str, begin) inlines _Tidy/_Copy: 148-165 bytes, no use. Faithful VC6 _Grow(n,trim)/_Freeze inline members: 204 again (identical code).
2026-12-05 (rung 10): exact. Twins (0x4af270 real std::string, 0x402650, 0x4130ff) show the eax/cl shape; Chars6 written as
VC6 operator[] (len < 6 || ptr == 0), _Freeze and _Grow(len) with an unsigned char& Refcnt helper instead of a cached char.
Stores the placement's position (f[5..7]) into the checkpoint slot numbered by the 7th character of its 7-character
name ('0'-based digit; slot 0 for other names).

## 0x4150b0 `void StageSounds::FUN_004150b0(PlaceObj* o)`

2026-11-18: MATCH. pd declared after the scale (store lands one gap early), then `double inv = 1.0f / len; rec->dir *= (float)inv;` moves it one gap later = original.
2026-11-17 (Claude): dst before ext.x (all 120 orders of the five setup statements tried) and pd declared before the scale: 1 insn left - the pd slot store is hoisted into the dir -= start block (orig: after fmul [eax+4]). pd via a ScaleRet helper, SetP helper, decl/assign splits, inv local: no better.
Tried 2026-10-31: CS() forceinline helper (reloads the name pointer), no pos local, ext.z before ext.y, n+1 temp: 72 -> 31 insns.
Tried 2026-10-31 re-pass: ~30 variants (ext init order, brace init, pos/dir copy forms, Length as named double/temps, n+1 forms, inline-order); only pos copy via PlaceVec* p/q helped, 31 -> 29. Remaining: inlined-asm arg slot order, dir copy via mov ecx,eax, ext.y/z kept on FPU across Length.
2026-11-15 r17: dir copy via PlaceVec* d/s with x,y,z stores (not struct assign) 29 -> 24 insns; Length/ext-init/up-init/n+1 variants no gain.
2026-11-17: size now exact (697), 24 -> 5 hunks: ext.y/z as doubles + (y*y+z*z) grouping reproduces the FPU-resident Length; PlaceCross/PlaceTransform
args via pointer locals. Round 2: pointer locals declared in order m,t,e,d for each PlaceTransform, pd/pu after up init: 5 -> 2 hunks.
Left: first call stores [ebp-0x24]=ecx before [ebp-0x8]=edi (orig after); scale fstp/arg-slot scheduling. Scale forms/ext.x moves no gain.

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    float* pe1 = &ext.x;
    PlaceTransform(pe1, pm1, dst, pt1);
// ----
    float* pd2 = &rec->end.x;
    PlaceTransform(pe, pm, pd2, pt);
// ----
    double bb = ext.y, c = ext.z;
    float rad = (float)sqrt(ext.x * ext.x + (bb * bb + c * c)) * 1.1f;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    float* pm1 = o->matrix;
// ----
PlaceTransform(&ext.x, pm1, dst, pt1)
```

## 2026-12-28 (fakematch tags replaced)

AddSplit 0x4150b0: X87XformT and X87Cross of the shared headers instead of PlaceTransform and PlaceCross; the pointers dst, pt1, pm, pt, pe, pd, pu and the double `inv` are gone
(three tags). Causes: the parameter order (result first), `rec` declared behind ext, `rec->length = rec->dir.Length(); rec->dir *= 1.0f / rec->length;` without a local.
LoadSounds 0x415370: SurfSlot's ranges are Vec2, copied with CopyVector and scaled with Vec2::operator*= (include/vec2.h), instead of the file's own struct V2 and casts to it.

## AddSplit and the log macro (2026-12-28)

With the two logs of 1.00 ("loc: ...", "axis: ...") AddSplit 0x4150b0 got an exception frame: 728 bytes instead of 697. 1.00 itself has the frame, 1.01 has not. With
`extern "C"` on DebugLog in include/debug_log.h it is exact and no other function changes (`throw()`, tried here only, does the same). So the statement that 1.01's macro leaves cannot throw.

## 2026-12-28 (third pass, nothing replaced)

LoadSoundFiles 0x416260 with its three logs: the third append to `path` is a call and the fourth is expanded only with four more inline calls behind them (Snd three times, GetSfx once; traced shares 106 and 112,
append needs 111). Without GetSfx, without one Snd, with `path(name)`: 78 lines; `path += r->file.c_str()` in place of GetSfx: 31 lines. Snd had no tag; it has one now.

## 0x416260 LoadSoundFiles, 2026-12-28: Snd() and GetSfx stay

Forced Vec3 members (stage.md, 0x40c9b0, sets S1 and S2) change nothing: without Snd() 1973 bytes, with `&g_game->sfx[idx]` 1899, without both 1980, instead of 1822.

## Notes moved from the source (2027-01-01)

### Stage::AddPoint 0x4149d0

```text
Vec3's operator- (0x414330) is called out of line; its live result gives the original its EH frame.
Appends a track point at the body's current position once it is more than 10 units from the last one.
History: analysis/history/unk_414750.md
```

### DefaultResetPoint 0x414dc0

```text
The reset point handed out when a cell has none. It has the layout of ResetPoint (include/race.h), but not its type: a member with a
constructor of its own leaves a constructor call in NearestResetPoint, which the original does not have. The original does register a
destructor for it at exit (0x414fa0), so its matrix has a destructor and no constructor.
```

### Stage::NearestResetPoint 0x414dc0

```text
Nearest reset point to position among those of its cell, then moved back by flag steps (clamped to the stage).
The count is one local used by the guard and by the clamp: a global register web that is split around the loop (first
part edi, the clamp reads it from memory again). `best` belongs inside the guard: declared before it, its colouring
priority is -18 against the count's -16 and the count takes ebp.
History: analysis/history/unk_414870.md
```

### Snd 0x416260

```text
fakematch: 2026-12-28 (untagged until now): ours, and used by LoadSoundFiles only: the appends to `path` need four more inline calls behind them (these three and
Game::GetSfx); with fewer the third append is expanded, which the original calls. Any four would do, so which ones the original had is open.
```

### Stage::LoadSoundFiles 0x416260

```text
Both phases sit inside one `do { ... } while (0)`, with `break` for the missing .spf: f and f2 keep separate slots and the
early exit jumps into the one path-destructor tail. One function-scope `char num[4]` serves both _itoa calls, with separate
magic/ver ints (the original's frame); as in the original, the buffer overflows for stage numbers >= 1000 (stages are
single digits). The source array is allocated by the member count (with the local count2 the loop bound is hoisted and
i counts down). The three log calls stand at the places of the 1.00 build.
History: analysis/history/unk_416240.md
```

### std::vector<TrackPoint>::insert 0x416a40

```text
std::vector<TrackPoint>::insert(iterator, size_type, const TrackPoint&): the VC6 template instance. The element is a
16-float block with an element-wise copy constructor, then a float and an int, with an out-of-line destructor. The float
matters: VC6 hoists the int out of the fill loop but re-reads the float each iteration, as the original does.
```

### Stage::AddSplit 0x4150b0 (2027-01-01)

```text
The tag stays for the place of `rec`. `ext.Clear();` (the member of Vec3) replaces `ext.z = 0.0f; ext.y = 0.0f;`, with `SplitGate* rec = &splits[n];` after it and the
x extent next. The pointer in front of `ext` gives 15 differing bytes, `Vec3 ext(0.0f, 0.0f, 0.0f)` 2.
```

## 2027-01-01

Stage::AddSplit 0x4150b0: `(t[6] - '0') * 10 + (t[7] - '0')` replaces `t[6] * 10 + t[7] - 0x210` (same bytes). The place of `rec`: 198 forms, 15 bytes at best.

Stage::LoadSoundFiles 0x416260: with inline members SoundSource::Set3D(bool) and SetLoop(bool) in include/sound.h, a local `SoundSource& source = src[i];` and
`pos.y += r->height;` the function is exact without the Snd() accessor. Car::InitSounds and Stage::LoadSounds are exact with the two members as well. Not applied
here because of the header. Game::GetSfx stays necessary: four inlined calls are needed behind the last append.

## Stage::LoadSoundFiles 0x416260, 2027-01-01: GetSfx against a Vec2 range (not applied)

Exact without Game::GetSfx (`SfxRecord* r = &g_game->sfx[idx];`) when SfxRecord::attenuation is a Vec2 and SoundSource has an inline
`void SetRange(const Vec2& range) { SetRange(range.x, range.y); }`: `source.SetRange(r->attenuation)` is then the fourth inline call behind the last append.
Car::InitSounds is exact with the overload and without it. Car::UpdateSounds is not exact with it (1355 bytes differ), and a by-value overload breaks all three.
So only LoadSoundFiles needs the overload, and it would take the place of GetSfx as a member with one need. It also changes the symbol count for
Stage::LoadConfig (9 bytes, the known tie).

## Stage::AddSplit 0x4150b0, 2027-01-01: the place of `rec`

A search from the form with `rec` in front of `ext` (1,400 forms, 5 exact): all five set `rec` after ext is cleared and before `ext.x`, where it is now.
So the place is well supported, and `ext.Clear();`, `rec`, then the two edges of the gate is a plain order. The tag stays for the maintainer to decide.

## 0x4150b0 `Stage::AddSplit`: compared with the 1.00 build

2027-01-02: With real log calls our text gives the 1.00 code. With `rec` in front of `ext` 6 lines differ.

## Stage::AddSplit 0x4150b0, 2027-01-02 (tag stays)

1,170 forms, 12 exact: `rec` (pointer or reference) always stands after ext is cleared and before `ext.x`. `splits[n]` written out at all or the first uses is not exact.

## 2027-01-02 (Stage::AddSplit 0x4150b0)

96 forms. Exact also without Clear(): `Vec3 ext; ext.y = ext.z = 0.0f;`, then the gate, then x for each end. In front of `ext` or behind the first store of x the gate's line still differs (15 bytes in front).

## 2027-01-02: nothing replaced

AddSplit 0x4150b0: 44 forms, exact only with `rec` after ext is cleared; `rec` first 15 bytes, a zeroing constructor or Set() 2 bytes.
LoadSoundFiles 0x416260: `&g_game->sfx[idx]`, a reference or pointer sum: 1271 bytes.
