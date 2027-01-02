# Attempt history: src/net_race.cpp (formerly src/unk_481390.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x481390 `NetRace::NetRace()`

Matched 2026-11-16: EraseY keeps the (dead for n == 0) insert branch so the default-argument temporary
stays; volatile unk844 store orders the `mov ecx,esi` before ClearMessages.

## 0x481940 `void NetRace::Update(int dt)`

Matched 2026-11-16: two FUN_0045b2c0 call sites (each branch calls and continues), volatile store of running.
One simulation step of dt ms: clock correction, lag/ping classification of
remote players, then the physics in steps of at most 4 ms.

## 0x481860 `void NetRace::Reset(int mode)`

2026-12-03: exact with the volatile running store the Replay/Ghost/Single Reset siblings use (was 89 differing bytes:
the scheduler hoisted the mode load, the setne and the two "= 1" stores above the zero stores).

## 0x4822b0 `void FormatTimeDelta(int time, char* text)`

Was: Built 306 / original 309 bytes: the original computes minutes / 10 right after minutes and keeps it in ebp for the
tens digit; ours defers that division (tried declaration order, started = i, locals for every digit).
2026-12-04 overnight: ~40 new variants; q, tens, ones order -> 308 bytes / 149 differing (was 306 / 274); the original order is q, ones, tens but ours then defers q behind the ones idiv. int tens/ones locals only; `short tens` reaches 309 (101 differing) but is steering, not kept. Types, positions of i/text[0], minutes - q*10, inline minutes/10 all tried.
Same lever as FormatSessionTime 0x486be0: the deferred q = minutes / 10 survives every declaration-order/temp form tried.
2026-12-04 (merge test): the FormatSessionTime dead clamp `if (tensOfMinutes > 9) tensOfMinutes = 9;` after the tens line or after the ones line gives 308 / 138 differing (not exact, not kept); the 1-byte size gap needs another lever first.
2026-12-04 rung 10: exact. The 1-byte gap was `add bl,0x30` (3 bytes) vs `add al,0x30` (2): the original sets
started = 1 at the top of the ones block, so al stays live and the ones digit goes through bl. With that, the
FormatSessionTime 0x486be0 shape (q, ones, tens; dead clamp; started = 1 first in the tens block) matches.

## 0x481e20 `void NetRace::FUN_00481e20()`

2026-12-04 rung 0: fixed 1 relocation target (5000.0f, not 1500.0f)
Flagged players are reset by FUN_00491110: at once when a remote player (DAT_00501314), else when flagged long
enough and the car is not in contact with any other unflagged car (as RaceMode::FUN_0048f500).
History: for-loop form enregistered the outer index in edi (278 vs 280); a while loop with i++ at the label matches.

## 0x482ce0 `int NetRace::OnMessage(const BYTE* data, int size)`

Was: 2026-11-18 (not kept): the original keeps one int in ebp (loaded from the 2nd parameter at entry, `mov ebp,K ... mov eax,ebp` at each exit, timeGetTime result in ebp). Reusing the parameter (`size = K; return size;`, `size = timeGetTime()`) or a `length = size` local in every return shape (per-case return, break, goto, mixed tails; ~25 compiles) never enregisters it: norm 97 -> 88 but raw 167 -> 184, and the timer case would need size restored, so nothing kept.
2026-12-03: now 740 vs 739; address-taken length (`int* out = &length`), volatile length, split declaration: no change / worse.
2026-12-04 (size-gap pass, ~38 compiles, none kept): unsigned/register/DWORD length, split declaration, default case (break/return/length=size), do-while wrap, switch on cached type, pointer copy of data, `length = timeGetTime()` shared with the timer value, `int& length = size`, size reused as result, dead reads of length (case 4 compare, trailing test), pointer-written length: all stay 740/513 differing (or worse, 748-756); the constants still fold into the returns and ebp never holds the result.
744 vs 739 bytes. The original keeps the result in ebp (loaded with `size`
on entry, set to each case's constant after Unlock, then `mov eax,ebp` in
duplicated epilogues); this build folds the constants into the returns.
Tried returns per case, a result variable with and without a default
case, assigning the parameter, and inline per-message handlers (worse:
nested inlining stops vector::size from inlining).
Tried 2026-10-30 night: ~20 variants (early/late result assignment, goto-done, volatile/reference result, size reused as result, unsigned switch, dummy locals); result constants still fold into returns instead of living in ebp, 52 insns differ; all 128 splits of return K vs length=K;break across the 7 cases (the Player::FUN_00491490 form) compile to identical bytes (52 differ, 127=all-return gives 55), as do `length=K; return length;`, `return length=K;`, and do/while wrapping.
Tried 2026-10-31 re-pass: case 6 as an inline loop with no null test (matches the original; 52->50); ~18 more variants (size as result with return/break/(size=K), uninit length + default, register/unsigned/goto-done, type local, dead size store): ebp still never holds the result, constants fold into returns; the only remaining case-6 diff (strcpy dest spilled to [esp+0x18]) is a consequence of ebp being busy in the original.
2026-12-04 rung 10: exact. The result lives in ebp because cases 5 and 6 set `length` at their top (case 5 before
the m_localPlayer test, case 6 before Lock: the original's `mov ebp,K` positions), not after the work; case 2 reads
data[2] in the loop condition (no count local), which puts the time in ebp and the id in eax. The restored 1.00
log in case 4 is byte-neutral.
Handles one race message; returns its size.

## 0x4831c0 `void NetRace::ServiceNetwork()`

// Close (1924 vs 1898 bytes): control flow and call sequence match; what
// differs is `this` in ebp instead of ebx (so the original's cached zero
// register is lost), the stack layout (frame 0x568 vs 0x390: the original
// overlaps the message arrays with the ansi/wide buffers) and the 0x1c/0x24
// temps. Tried inline_depth, auto_inline, local references: no effect.
// Tried 2026-10-30 night: !x/else restructure of the Close arm, volatile/plain/dead-store zero locals (VC6 folds them, original caches xor ebp,ebp), self volatile, peer uncached, loop forms, union overlay of ansi/wide with message arrays (frame 0x368, 320 insns); all stay ~323 because this stays in ebp.
// Tried 2026-11-01 re-pass: 9 variants of a volatile/plain/pointer-read zero local `z` (function top, before UpdateMessages, before the chat block, before the host loop) used for the unk858/860/85c compares and stores, SendTo/DestroyPeer zero args, plus self volatile; all 323-346 insns differ (323 best), `this` stays in ebp, so no improvement.
// 2026-11-11: frame 0x568 -> 0x36c (original 0x390) and 1924 -> 1918 bytes by following the stack-slot sharing
// rule (NOTES "Stack slot sharing"): ansi/wide as one 0x200-byte struct (shares the 0x2e8 player-info slot, as
// the original's addresses esp+0xa0 / esp+0x1a0 show), MsgState messages[8] (the original keeps it at the chat
// line's 0x50 slot), and a BufferDesc/handle per sending block. Still 0x24 short, and `this` is in ebp, not ebx.
// 2026-11-13: 330 -> 196 insns differ (this now in ebx like the original): the unk860/unk85c send loops read
// m_players[i]->field directly (original reloads the element after each message byte store) and the clock loop
// counts down from a hoisted size (no per-iteration size()/bounds check). Still missing: the original caches a
// zero register (xor ebp,ebp) from the chat block through the host loop; we only cache it in sub-ranges.
// 2026-12-06 rung 10 (Sonnet, ~55 compiles, no byte change; still 1929 vs 1898, 350 normalised diff lines): the 1.00 twin starts at
// 0x47efb0's function head (v100.py mis-locates it; real head ~0x47ed00..0x47f360, frame also 0x390) and has TWO "error: %s" logger calls
// (v100log sees one: its size is truncated): GetLocalHostAddresses != 0x80158100 and GetPeerAddress < 0, both with the dxerr string
// 0x49e390; restored with DEBUG_LOG, byte-neutral here. 1.00 also keeps a cached zero (ebx there, ebp in 1.01) and the dead pre-call
// `addresses = 0` slot store that 1.01 keeps (we drop it; addresses as call argument, init at declaration, hr locals, volatile: no
// effect or regime B). Mechanism (NOTES "Zero-constant register"): the 31 extra bytes are all the missing zero register
// (push 0 / mov [m],0 / test+cmp vs push ebp / mov [m],ebp / cmp [m],ebp). One extra zero store in the chat block flips the allocation
// to a different regime (zero beats `this`: this=ebp, zero=esi/edi; 677+ diff lines), so the original sits between: zero cached from the
// chat block with this=ebx. Message byte stores are sub-then-type descending in the original (ascending in ours even with the source
// order swapped), probably another symptom of the zero register. Also tried: nested ifs for the chat guard, DWORD handle=0, address=0.
// 2026-12-09 rung 2 (Sonnet, ~100 compiles): 151 -> 93 normalised diff lines, size 1929 -> 1943 (the zero register is still missing, see below).
// Worked: the name copied as one 8-byte NameKey (the original keeps the first dword in a register across the message store), message arrays
// indexed `messages[i].f` instead of a walking `out` pointer (the original reloads the element pointer after every message byte store; ours
// CSE'd it), int temps for the three BYTE fields (the original reads dwords), `address = 0` at declaration with `count = 0` just before the
// first GetLocalHostAddresses (the original's dead top-of-branch zero store is the address slot), peer read after the message buffer setup.
// LEAD (steering, not merged): wrapping the chat block in `do { ... } while (0);` moves the cached zero's start to the chat guard and gives
// 1902 vs 1898 bytes, 316 differing bytes, 30 diff lines (a real `while` flips to the other regime, 321 lines); no natural source form found.
// Merge review 2026-12-09: merged only the messages[i] indexing and the address/count declarations (1941 bytes, insdiff 151 -> 124). NOT merged (steering in a non-exact function): the NameKey struct puns on message.name and Player::unk1830/1834, the one-use int temps a/b/c for the BYTE fields (if the original reads dwords, the Player field types are the lead), and the one-use `peer` local in the chat block. All together: 1943, 93 lines.
// 2026-12-09 iteration 113 (rung 7, 3 compiles): RaceMode::running is now volatile: byte-neutral here (1941/1410, insdiff 124). The original tests every volatile flag as `xor ebp,ebp; cmp [m],ebp` (unk85c, running): the per-block zero register, ours `mov eax,[m]; test`. unk858 volatile breaks NetRace ctor/OnMessage (not volatile); `int sum = 0` above the running test: 1930/1407 but insdiff 140 (not kept).
// 2026-12-09 iteration 120 (rung 3b, ~85 compiles, volatile running/unk844 already in): kept the natural parts only (peer read after the message buffer setup in the chat block, `Player* player` hoisted above the clock loop's unk34 test, `DWORD id = player->id` read after the delta*other test where the original loads it): 1941 -> 1937 bytes, insdiff 124 -> 96. STEERED variant (scratch only, not merged) is size-EXACT 1898/1898, insdiff 10, 164 differing bytes (1410 before): the chat block wrapped in `do { if (...) {...} } while (0);` (any other wrapper, break/goto/for-once/while, gives 73 lines; the do-while moves the cached zero's start to the chat guard, as the 2026-12-09 rung 2 lead), the name read as `struct NameKey { int a, b; } name = *(NameKey*)RandomName(8);` (value copy; a pointer copy re-reads), message.name[0..7] and player->unk1830 stored from it, and one-use int temps for the three BYTE message fields (the original loads dwords: Player fields are int, MsgPlayerInfo's BYTE; an int temp keeps the dword load). Frame 0x36c vs 0x390: MsgPlayerInfo messages[20] gives 0x390 (164 bytes) but the original's text/array base is 0xa0 vs ours 0x84. Left in the steered variant: (1) `mov [esp+N],eax` of name[0] sinks after the SendTo pushes (original stores it right after the load; 120 statement orders of the six name/buffer stores all give 10 lines), (2) the vtable load `mov edx,[edi]` of the unk860/unk85c SendTo sits right after Unlock in ours, after the buffer.data store in the original (size/data order, one-use peer locals, DAT_0056b0b8->m_peer: no effect or +60 lines). Tried and failed: free inline function for the chat block (107), `m_players[i]->` repeated instead of a player local in the clock loop (42-59), nested/guarded forms of the chat block (73).
// 2026-12-09 iteration 121 (rung 3b, ~330 compiles incl. sweeps): kept natural parts only (1941 bytes, insdiff 124 -> 116): `WCHAR wide[0x100]` (the text struct is 0x300 bytes, so the frame is 0x390 with MsgPlayerInfo messages[19]; no pad needed), message.sub stored before message.type (original order), host loop index its own variable (the original keeps it at a different slot from the first loops' i and from peer). STEERED variant is now 2 insdiff lines, 22 differing bytes, 1898/1898 (scratch best_2lines.cpp, not merged): iteration-120 steering plus (a) ONE function-scope `BufferDesc buffer; DWORD handle;` shared by the unk860/unk85c/clock blocks while the chat and name blocks keep block-local ones (all five local or all shared: 125-164 bytes; this reproduces the original's slots 0x28/0x30 and 0x40/0x48), (b) `WCHAR wide[0x100]` + messages[19] (frame 0x390 exactly, no messages[20] pad), (c) a separate loop index for the host player loop (peer no longer shares i's slot), (d) message.sub before message.type. Only left: `mov [msg+2],eax` (name[0]) sinks below the SendTo pushes (original stores it right after the load); 120 orders of the five later stores, memcpy, struct copy, seq/pointer forms, one extra copy, buffer stores before the name copy: all keep it (or break size).
// Merge review 2026-12-09: the kept `peer` and `id` locals are one-use temps (steering, function not exact); without them
// (only `Player* player` hoisted) it is 144 lines, worse than the current 124, so the source is unchanged. Steered variant:
// analysis lead file not in repo (scratch leads/servicenetwork_4831c0_10lines.cpp, 1898 bytes, 164 differing, 10 lines).

## 0x4831c0 `void NetRace::ServiceNetwork()`, 2026-12-25 (iteration 361)

Lines above the function until iteration 361 (exact since iteration 122):

// 2026-12-09 iteration 122 (rung 3b): EXACT. Why it matches: the name is copied with memcpy into message.name and then
// memcpy'd from message.name into player->unk1830 (the original's order: load name[0], store it into the message, load name[1];
// the stack copy is then forwarded to the player stores), the host loop index is loop-local, plus the iteration-121 steering
// tagged `fakematch:` below (do/while(0) chat wrapper for the cached zero register, one-use peer/id locals, int temps for the
// BYTE message fields). Without any one of them: do/while 1939 bytes, peer 11 bytes, int temps 45 bytes, id 87 bytes differ.

The do/while(0) is gone. An empty `do { } while (0);` in front of the player check was exact too, so only a block boundary before the guard was missing.
`if (removalAllowed && m_removed.size() > 0)` in place of two nested ifs supplies it. Not exact (insdiff lines): plain guard with the nested ifs 159; the check
as an inline member 159; the removal as an inline member 493 to 583; NetSession::SendTo(id, data, size, ...) as an inline helper 441.
Still needed: the `peer` local of the player check (without it 8 lines: the original reads g_netSession before `message.id = ...`, so a statement
of its own reads it there) and `id` in the clock loop (11 forms without it: 42 to 97 lines). `local` is not needed but harmless.

## FormatTimeDelta 0x4822b0 (2026-12-28)

The dead clamp `if (tensOfMinutes > 9) tensOfMinutes = 9;` and the locals `tensOfMinutes` / `ones` are gone. The plain form is
`tens = minutes / 10; minutes %= 10; tens %= 10;`, with `minutes` itself used as the ones digit. A third variable for the
ones digit (`ones = minutes % 10`, or `ones = minutes` afterwards) is what recomputed the quotient.

## NetRace 0x4831c0: `peer` and `id` (2026-12-28, tags kept)

Six more forms without `peer` (8 to 150 lines) and three without `id` (50 lines; `delta` or `offset` reused for `half` changes nothing).

## Notes moved from the source (2027-01-01)

NetRace::UpdateGhostedPlayers 0x481e20

Keeps remote players ghosts all the time in ghost mode. Any other ghost becomes solid again after 5000 ms, once its
car no longer overlaps the box of a car that is not a ghost.
A while loop with i++ at the label (a for loop enregisters the outer index in edi).

FormatTimeDelta 0x4822b0

Writes a time difference in ms as "+M:SS:hh" without leading zeros.
Same shape as FormatSignedTimeDelta 0x486be0; `started = 1` comes first in the first two digit blocks, the third has none.

NetRace::OnMessage 0x482ce0

Handles one race message; returns its size.
`length` is set at the top of cases 5 and 6 (the original's mov ebp,K positions); case 2 reads data[2] in the
loop condition.

NetRace::DrawPingIcon 0x484190

Right/bottom edges are stored in place (not via SetQuad) so x+w is computed before y+h; w is declared first.
Draws one 16x16 icon from the 2x2 sheet of m_pingSprite (kind 0..2, 2 = the best connection).

## NetRace::ServiceNetwork 0x4831c0, 2027-01-01

Without `peer` 11 bytes differ (also with GetLocalPlayer() and a local for the host), without `id` 28 or more (65 forms). Exact without `id` only when the clamp and
the send are a function with one caller, which takes the id as a parameter.

## 0x4831c0 `NetRace::ServiceNetwork`: compared with the 1.00 build

2027-01-02: The instructions of both one-use locals (peer, id) are in 1.00; those of the plain calls are not.

## NetRace::ServiceNetwork 0x4831c0, 2027-01-02 (tags stay)

288 forms of the key response without `peer` (m_peer or GetPeer(), `m_localPlayer` read again or named, orders of the message and the buffer): 11 bytes at best.
