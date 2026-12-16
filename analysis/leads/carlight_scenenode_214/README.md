# CarLight : SceneNode probe (iteration 214, 2026-12-15)

Copies of the four files as probed (suffix `.probe` so no tool picks them up). The evidence for CarLight deriving
from SceneNode holds (EffectBase's ctor 0x4b2830 is SceneNode::SceneNode; unk4/unk8 are type/id; right..position are
rows of `world` at 0x60; 0xb8..0xcc is boundsA c/d/e/flags). In the probe the ctor, dtor, scalar deleting dtor and
SetSize are exact; the ctor needs `c = ScenePoint(0,0,0)` inside inline SceneBounds members.

Open: CarLight::Render is 6 bytes off. The x term of `Dot(-v, Forward())` loads `[eax]` before `[esi+0x80]`; the
original loads forward.x first. Seven accessor/Dot spellings gave the same 6 bytes; a local for b.x made it worse.
Landing it lets the car views' Show/SetParent calls become SceneNode::Detach 0x4b2b90 / AttachTo 0x4b2b30.

2026-12-15 (iteration 215): landed. Render goes exact when the position reads use `world.translation()` (SceneTransform's own row-3
accessor) instead of `world.m[12..14]`; the x-term order followed those reads, not Forward(). `SceneBounds::Enable()` dropped (plain
`boundsA.flags |= 1` is exact and keeps SnowFall 0x474c50 exact). See analysis/NOTES.md, iteration 215.
