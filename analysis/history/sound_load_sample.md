# Attempt history: src/sound_load_sample.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x498ec0 `Sample* T_56b0b0::LoadSample(const char* name)`

Was: Size exact (1152), 118 bytes differ. Remaining: the original keeps `name`'s address in edx (lea edx,[ebp+0x1c], then
[ebp+0x20]) where we use edi, and stores `refs = 1` as an immediate just before File::Exists; we sink it after the
call (CSE with the EH state store through edi). Today: ObjectList::AddTail `Node* next = node->next; m_free = next;
m_freeCount -= 1;` gives the original's tail (was +4 bytes); `refs = 1` moved before name.assign gives the exact size.
Tried without gain: refs before milesMemory/new, name = name / assign(name), message ctor forms, bool refs.
Also tried (no gain): `std::string& n = sample->name` / `std::string* n = &sample->name` with refs before assign (112 bytes but assign no longer inlined: worse structure), refs after assign/Exists (size -3), `found` local, hoisted `message`, strlen into local, `name =` operator.
2026-12-04 (rung 3, ~60 cycles, no gain): message ctor forms (a-h), refs after assign puts the store right but VC6 then CSEs refs=1 with the File EH state 1 through edi (mov edi,1; 1149 bytes); refs=3-2/true/refs=0 then ++ / comma with Exists / info,decompressed hoisted / msg hoisted / unsigned size / Exists via bool all no better; refs++ after assign (needs uninit read, behaviour change) is 86 bytes: the lever is stopping that CSE, unresolved.
2026-12-05 (rung 10): exact. Evidence: the EH state store for `message` sits after its first assign (so a const char*
constructor), refs = 1 after the name copy, and the 1.00 witness's six log calls. With the compiled-out log statements
restored, the plain `sample->name = name; sample->refs = 1; std::string message("..."); message += name;` matches.
VC6's inlining of _Eos depends on the amount of non-inline code that follows a site (dummy statements move it).
original: T_56b0b0::LoadSample
Returns the loaded sample with this name (adding a reference), or loads it.
ADPCM and MPEG layer 3 files are decompressed by Miles into Miles memory.
