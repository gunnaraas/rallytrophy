# std::string stand-ins (iteration 222, 2026-12-15)

Question: can the per-file std::string stand-ins (PinnedString, C_String, CStr, StPath, ... with `Tidy`/`Grow`/`Eos`/
`Assign`/`Append` declared for basic_string::_Tidy 0x402700, _Grow 0x402980, _Eos 0x402960, assign 0x4024f0/0x404ba0,
append 0x403ba0, about 250 definite rows of analysis/phantom-findings.txt) be replaced by the real `std::string` of the
same VC6 <xstring> with identical bytes?

Answer: not as a sweep. Only two classes of use convert today; the rest are inline-budget models.

## Why the stand-ins exist

The out-of-line basic_string members are instantiated once (src/unk_4024f0.cpp `template class std::basic_string<char>;`
plus SYMBOL markers for 0x4024f0/0x402700/0x402960/0x402980/0x402ab0/0x402bd0/0x402aa0; 0x403ba0 in unk_403230.cpp,
0x404ba0 in unk_403c90.cpp, 0x408a80/0x408d10/0x408de0/0x408ef0 in config.cpp, 0x414550 replace and 0x4b26f0 insert by
address-of). Every caller decides per site whether VC6 expands an inline member (assign, append, _Eos, _Grow, _Tidy,
~basic_string) or calls the instance. NOTES "VC6 inline budget, measured (2026-11-12)": a per-function budget of inline
call sites, spent from the last statement backwards. The original mixes calls and expansions per site; the stand-ins
pin each site's choice by hand: a declared-only member (forced call, linked by `/alternatename` or left unresolved,
match.py ignores relocation targets) or an inline hand expansion (forced inline). VC6 has no other source-level way to
force a call to an inline template member (`#pragma inline_depth`/`auto_inline` do not move it, NOTES iteration 185).

## Measured (single-file compiles, real std::string in place of the stand-in)

| site | stand-in | real form | result |
|---|---|---|---|
| Wheel::Wheel 0x46c2c0 | WheelNameString | `Name() = "tire null obj";` | exact (kept) |
| std::string::_Freeze 0x414750 | FreezeStringData::Freeze | `template class std::basic_string<char>;` + SYMBOL `?_Freeze@...` | exact (kept); `template void ...::_Freeze();` alone emits nothing |
| GameScreen2DD4::LoadLayout 0x4270c0, MenuScreen2A8::LoadLayout 0x42aee0, Game::LoadMainMenuLayout 0x434e00, RaceOptionsMenu::LoadLayout 0x440890 | PinnedString | `std::string path("...ini")` | DIFF in all four (+2/+4/+2/+1 bytes), one cause: ours expands _Eos, the original calls 0x402960 |
| same, 0x4270c0 | + H1c_RectVector | real `m_items.push_back` (sites 1-4, or 1-5) | _Eos still inline; all five real: 1281 vs 1286 (the original expands one size() of the fifth insert that we call) |
| SkidMarks::SkidMarks 0x4741a0 | SkStr | `Name() = "SkidMark"` / `assign(s)` | 632 vs 696: the original expands _Tidy(true) in _Grow's n==0 trim arm, ours calls it; `assign(s, 8)` 527 |
| DrawContext::DrawContext 0x4b7a40 | DrawNameString | `name = "Scene"` | 473 vs 393: ours expands _Grow (with _Tidy/_Copy calls), the original calls 0x402980 |
| SceneNode 0x4b2830 / CopyFrom 0x4b2a10 | SceneName, SceneStringView | `std::string name` member, `name.assign(source.name, 0, npos)` | ctor 314 vs 358 (_Tidy expanded, original calls), CopyFrom 457 vs 257 (assign expanded, original calls 0x4024f0) |
| Car::Car 0x45e480 (NONMATCHING) | ObjectName | `body->name = ...; sv->name = ...` | 13661 -> 13864 bytes (orig 13705), differing 8622 -> 8918 |
| Stage::Stage 0x40c9b0 (NONMATCHING) | StMsg/StLogicError | `throw std::logic_error(std::string(fmt, NameOf(p)))` | 8646 -> 8847 (orig 8656), differing 4904 -> 5096 |
| Car::InitSounds 0x4666a0 | NameString/TmpString/SoundPath | `std::string name; name = dir + config.GetString(..)` | 2465 vs 2361; call list identical except that ours expands ~string (_Tidy(true)) of the first four of the seven `dir + x` temporaries, the original calls 0x402700 |
| RaceSession::Run 0x4921d0 | ReplayName | `std::string name; name = ...; name += ...` | 3213 vs 3171 |
| earlier: MeshSetLoader 0x401c10 (iteration 116), LapString 0x487b50 (iteration 185), Config 0x405670 erase | MsgStr, LapString, ConfigStringErase | real | all inline more than the original |

Direction: in 9 of the 10 mismatching contexts our compile EXPANDS more than the original (the exception is SkidMarks,
the first function of its TU). By the budget model the original spent more inline expansions after each site, i.e. the
rest of each original function had more inline calls than our source (real vector/insert where we have hand twins,
inline helpers where we have macros or raw stores), or the original build had a smaller budget. The PinnedString menus
need exactly one expansion more after the string; InitSounds exactly four.

## Recipe

1. A stand-in that DEFINES an out-of-line basic_string member (its marker body is the <xstring> member) -> SYMBOL
   marker on the real instance, emitted by an explicit class instantiation. Exact, no budget involved.
2. A stand-in used at one literal assignment in a function with budget to spare -> plain `std::string` operation. Try
   it; exact in 1 of 9 contexts tried.
3. Everything else: the stand-in pins a budget decision. Converting it is per-function work: first make the rest of the
   function real (vector push_back, inline helpers instead of macros/hand copies), then check whether the string sites
   fall into place (NOTES iterations 44/67, Game 0x430f60 grid). Not a header sweep, and never a header change that
   reaches the reactors without measuring them.
4. Do not trade a stand-in for `#define private public` + direct `_Grow`/`_Tidy` calls: the members are inline, so the
   budget still decides (not measured here; follows from the same mechanism), and the hack hides TU boundaries
   (iteration 183/184).

## Leads

- InitSounds 0x4666a0: four expansions short. Candidates after the string block: COPY3/COPYR macros (8 hand copies of
  ConfigVector3) as inline copies of a real type, InitSlot/InitCrash as inline helpers. Measure with real std::string.
- The four PinnedString menu loaders + C_String (unk_4243b0 0x4243b0 module, unk_450ee0, unk_420490): one expansion short
  each, all with hand vector twins (H1c_RectVector & co.). One common source form after the string would retire
  PinnedString and the C_String copies together.
- Stage::Stage's throw messages are `std::string(first, last)` (the iterator-range ctor called with a format literal and
  the object name), thrown as std::logic_error: semantically settled, bytes wait for the Stage budget.
- 0x414480 (Func414480 in unk_414330.cpp) returns the address of 0x4e1344: it is basic_string::_Nullstr (out of line),
  a free function under another name (not a phantom row, same treatment as _Freeze).
