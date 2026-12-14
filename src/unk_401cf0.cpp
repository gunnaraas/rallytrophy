// Mesh-set loader (0x401cf0).
#include <string>
#include <stdexcept>
#include <string.h>
#include "unk_401cf0.h"
#include "debug_log.h"

// Error-message string of MeshSetLoader::Load: constructed with _Tidy (0x402700) as a call and assign(s, n)
// expanded (_Grow 0x402980 as a call, _Eos inline); appends expanded the same way with _Xlen (0x4bd00b).
struct MsgStr {
    MsgStr(const std::allocator<char>& a = std::allocator<char>()) : alloc(a)
    {
        Tidy(false);
    }
    MsgStr& operator=(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            ptr[len = n] = 0;
        }
        return *this;
    }
    ~MsgStr();                                       // 0x430720
    void Tidy(bool built);                           // 0x402700
    bool Grow(unsigned int n, bool trim);            // 0x402980
    MsgStr& operator+=(const char* s)
    {
        unsigned int m = strlen(s);
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = m + len, false)) {
            memcpy(ptr + len, s, m);
            ptr[len = n] = 0;
        }
        return *this;
    }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
struct MsgError : std::exception {                   // std::logic_error layout: exception("") + the string copy
    MsgError(const MsgStr& s) : std::exception(""), str(s) {}
    virtual ~MsgError();
    struct Copy {
        Copy(const MsgStr& x) : alloc(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }
        ~Copy();
        void Tidy(bool built);                       // 0x402700
        Copy& Assign(const MsgStr& x, unsigned int pos, unsigned int n);   // 0x4024f0
        std::allocator<char> alloc;
        char* ptr;
        unsigned int len, res;
    } str;
};
// NONMATCHING: RALLYTROPHY 0x401cf0
// 2026-11-17 (~27 compiles, 200 insns unchanged): file->parts[k] in the loop (ref, begin()[k], const copy), k/i loop forms, member-alias stores of frames (int*, self, NParts helper): frames still forwarded in ebx; the cascade starts at the prologue.
// 1186 vs 1213 bytes; the call sequence matches (20 calls) and the message string is a twin shaped like the
// original (Tidy call, inline assign/append around _Grow). Left: register allocation (the original keeps `this`
// in a slot and re-reads `frames` for every allocation) and the frame layout (0x48 vs 0x40).
// Tried 2026-10-30 night: LoadBal(1) inline-budget calls N=2..20 (no effect: Tidy/Grow/_Xlen/Assign are already calls here, the string is not the cause); volatile `frames` reads (hoisting `new MV[fr]` size and `nf` via `*(volatile int*)&frames` -> 1207 bytes, count loop and prologue then match but 234 insns differ); count/pp/k loop-form variants. Still differs: this/file registers (esi/edi in original, `this` spilled at [esp+0x18]), pp[k] not strength-reduced in original (index + [esp+0x1c]), second-loop temporaries in stack slots, EH-state store position inside the message string build, frame 0x48.
// Tried 2026-11-01 re-pass: 20 variants (MeshSetLoader* volatile self with frames re-read via self for nf and both new MV[] sizes, volatile pp, count = count + t temp, nf via volatile pointer, elems re-read, decl order); best 1209 vs 1213 bytes, 227 insns differ (from ~235), not within permuter range; prologue (fs:0 load after the pushes), esi/edi roles and the 0x48 frame still differ.
// Pass 2026-11-13: MsgError::Copy calls Tidy(false) before Assign (the original's _Tidy + assign pair); MSSub* local per subs[i] in both vertex loops (236 -> 200 insns differ, 1186 -> 1183 bytes). 25 variants of frames/nf/pp/count/elems forms gave nothing more.
// Pass 2026-12-06 (rung 10, ~50 compiles, 884 -> 873 differing bytes, 1183 -> 1208 vs 1213): (1) the 1.00 build has `DEBUG_LOG("error in name")` in the else of the frame-name test (restored; byte-neutral here); (2) the message string is `MsgStr msg; msg = "Invalid frame '";` (default ctor = Tidy call, then operator= = assign(s)) so the EH state-3 store lands before the first _Grow call like the original, not at the first append; (3) the x of each vertex is read through the MSVert pointer (`vp->v[0]`) and y..w through the walking float pointer, which gives the original's two induction pointers (ebx = v, ecx = v + 5 floats); (4) `file->parts[k]` per iteration loads begin() after the loop guard like the original. A real std::string/std::logic_error gives 1217 bytes (_Tidy inline, not a call), so the twin stays. Measured but NOT kept as steering: reading frames through a local `int* fp = &frames` (new MV[*fp], nf = *fp) reproduces the original's reload of frames and the load/add/store of count (795 differing, 1225 bytes); `volatile int* fp` 685 (1228 bytes). Open: why the original forgets the stored frames value (esi/edi roles: this in esi spilled to [esp+0x18], file in edi) and the 0x48 frame.
// Pass 2026-12-08 (rung 3, ~65 compiles, no change kept: 873 differing, 1208 vs 1213): frames is forwarded in ebx because the store and all reads go through `this`; reading it through a second pointer to the same object (`MeshSetLoader* self = this; new MV[self->frames]; nf = self->frames`, store still via this) breaks that CSE and reproduces the original's reloads of frames, the load/add/store of count and the early `this` slot (795 differing, 177-195 insns differ) but costs +12 bytes (1225) and rotates esi/edi/ebp/ebx roles (this->ebp, file->esi, sl spilled); declaring self anywhere, using it for count/elems/owner/tint, `int* fp = &frames`, total-local count sums, count = count + t forms, `int c = count` all leave the roles unchanged. Steering (alias), not merged.
// Pass 2026-12-08 (iteration 92 structure pass, ~75 compiles, no change kept: insdiff --norm 425 -> 425 lines, 203 insns, 1208 vs 1213): the original homes `this` at [esp+0x18] and keeps no register for frames (esi reused as the hoisted frames temp at the count loop, nf reloaded via the slot), ours holds the size() temp in ebx all function long. Not moving it: free forceinline LoadImpl (not inlined: 387 lines), struct copy `tint = *(MeshVec*)first->pivot` (1212 bytes, lea form, 471), n0 local / chained / unsigned / `if (frames)` first-statement forms (size 1213 with n0 but 436), inline Get/Set/AddCount helpers, count = count + n forms, decl-order and scope moves of i/el/e/nf/px/py, nf read directly as `frames` (all byte-identical to base). Alias `self->frames` only for nf is the best shape (350 lines, 177 insns, prologue matches, but 1220 bytes and this lands in ebx): steering, not kept.
// Pass 2026-12-09 (iteration 116, rung 2b, ~8 compiles): MsgError::Copy no longer pre-zeroes ptr/len/res before Tidy(false) (Tidy sets them; the original has no such stores): insdiff lines 349 -> 247, size 1208 -> 1196 vs 1213 (further from the original size, but the throw tail and the three dead stores match now), 884 differing bytes. Scoping the inner subs loop index (own unsigned j) changed nothing. Vertex loop as `for (; m > 0; m--)` (the form of the first loop; was `if (m > 0) do ... while`) kept: insdiff 247 -> 128 lines, 1196 -> 1202 bytes, 904 differing bytes. Measured, not kept: a/b element pointers both declared first (1214 bytes, 765 differing, but 318 lines); Put3 forceinline helper for both groups (1166 bytes, 172 lines, one-use steering); nrm/pos walking pointers (worse); `MeshSetLoader* self = this; nf = self->frames` on top (1206 bytes, 101 lines, 847 differing: steering, not kept); volatile self (1214, 119). Remaining: this in ebp instead of esi, count load/add/store (ours add [mem]), ecx base at v+2 floats instead of v+5 in the vertex loop, edi vs 0xffffffff in the new-state stores (91-92).
// 2026-12-13 (iteration 135, rung 3b, ~68 compiles): the tint stores go through a local `int* t = (int*)tint.f` (was a cast per store): the pointer store kills VC6's forwarding of `frames`, so nf and the two new MV[] sizes reload it from this like the original: insdiff --norm 257 -> 233 lines, 1202 -> 1210 bytes (orig 1213), 904 -> 788 differing. Left: this/file registers (ours file=esi, this=ebp; original this=esi + home slot, file=edi), prologue fs:0 order and frame 0x40 vs 0x48, vertex loop induction base v+2 floats vs v+5 (pre-increment, vp->v[k] and reorder forms all worse), movsx order of name[5]/name[6]. Also tried: volatile frames/count (1209-1222, 285+ lines), escape stores of this, local `parts` reference (1203 bytes, 210 lines, 868 differing: smaller line count but further in bytes, not kept), inline alloc helper taking this (identical), `self` alias (steering, 212 lines), loop-form/statement-order variants (all identical or worse).
// 2026-12-14 (iteration 144, rung 3b, ~44 compiles): nf is read per iteration inside the k loop (`for (k = 0; k < frames; k++) { int nf = frames; ...`, no hoisted copy before the loop): 1210 -> 1213 bytes (exact size), 788 -> 54 differing, insdiff --norm 233 -> 85 lines; prologue, registers and frame now match. Left: v[1..5] base in the vertex loop (ours ecx = v+2 floats, original v+5; offset-indexed v+1..5 forms, v = vp->v, const float*, per-iteration v all worse: 310+ lines), idx/sublist slot swap [esp+0x20/0x24], `file->parts[0]` deref scratch (edx vs ecx; front()/begin()/temp forms identical or worse), register rotation of the two memcpy append sites (memcpy arg order, n split forms identical or worse).
// Merge review 2026-12-14 (iteration 144): the in-loop `int nf = frames;` (one use) was dropped; `idx >= frames` directly gives the same 1213 bytes / 54 differing / 36 insdiff --norm lines.
// 2026-12-14 (iteration 145, rung 3b, ~55 compiles): vertex loop wrapped as `if (m > 0) { float* v = (float*)vp + 5; for (...) {... v[-4]..v[0] ...; d++; vp++; v += 11; } }`: the induction base is the declared init (VC6 otherwise picks the SECOND reference's address, v+2 floats; reversed ref order moved it to v+4), and the init inside the guard keeps the lea after the test; vp++ before v += 11 fixes the add order: 1213 bytes, 54 -> 33 differing, insdiff --norm 38 -> 30 lines (kept, natural-ish: biased pointer with negative indices). Steered (NOT kept, saved scratch/g.cpp): `char* d = ptr + len; memcpy(d, s, m);` in MsgStr::operator+= matches both append sites (33 -> 12 differing bytes, 10 lines). Left with it: file->parts[0] deref scratch (edx vs ecx; &/begin()+0/begin()[0] forms identical), idx vs sublist slots [esp+0x20/0x24] (idx count < s count; sl reuse, += idx forms identical; if(idx<0) else if(idx>=frames) split gives 1682 bytes, VC6 does not merge the throw blocks), lea ecx position (one slot before shl esi).
// Merge review 2026-12-14 (iteration 145): NOT merged (54 -> 33 bytes): the biased `float* v = (float*)vp + 5` with v[-4]..v[0] reads and the redundant `if (m > 0)` guard around the loop are code-shape steering, allowed only if the function goes exact. Saved as scratchpad leads/meshsetloader_biased_33bytes.cpp; with the one-use `char* d = ptr + len` in MsgStr::operator+= it reaches 12 bytes (leads/meshsetloader_12bytes_steer.cpp).
// 2026-12-14 (iteration 155, rung 3b, ~50 compiles, no change kept: 1213 bytes, 54 differing, 36 insdiff --norm lines): vertex-loop reads: all 64 vp->v[k]/v[k] spellings and 72 statement orders of the a/b groups (with b declared between the groups) leave the base at v+2 floats (best 50 bytes); the induction base only moves with a declared biased init (`float* v = (float*)vp + B` inside an `if (m > 0)` guard, v[k-B] reads: B=3 51, B=4 45, B=5 35, with lead 12 bytes via `char* d = ptr + len`), so no natural spelling found; a walking `*v++` pointer (v+1, +=5/+=6) is worse (681); a MeshVec pos/nrm view is worse (506). With the lead (12 bytes / 8 lines) three hunks are left and none moved: parts[0] deref scratch (edx vs ecx; &parts[0], begin(), front-like and `void* src` temp forms: identical or 1206 bytes), idx/s slots [esp+0x20/0x24] (both count 2, tie breaks to s; reference alias for s.subs 1246 bytes, begin()[i], separate j index, declaring s before idx, idx unsigned, direct d->a[idx].f[k] stores 425: all identical or worse), lea ecx one slot before shl esi (for-init, vp->v + 5, &vp->v[5], add order of d/vp/v: identical or worse). Best steered variant saved at scratchpad leads/meshsetloader_12bytes_steer.cpp.
void MeshSetLoader::Load(MSModelFile* file)
{
    frames = file->parts.size();
    if (frames != 0) {
        MSPart* first = new MSPart(file->parts[0]);
        int* pv = (int*)first->pivot;
        int px = pv[0];
        int py = pv[1];
        int* t = (int*)tint.f;
        t[0] = px;
        t[2] = pv[2];
        owner = (Owner*)first;
        t[1] = py;
        MSSubList* sl = first->meshes.At(0);
        unsigned i;
        for (i = 0; i < sl->subs.size(); i++)
            count += sl->subs[i]->n;
        MeshElem* el = new MeshElem[count];
        elems = el;
        if (count > 0) {
            MeshElem* q = el;
            for (int n = count; n != 0; n--) {
                q->a = (MeshVec*)new MV[frames];
                q->b = (MeshVec*)new MV[frames];
                q++;
            }
        }
        MeshElem* e = el;
        for (i = 0; i < sl->subs.size(); i++) {
            MSSub* sb = sl->subs[i];
            MSVert* v = sb->verts;
            int m = sb->n;
            for (; m > 0; m--) {
                e->dst = (float*)v;
                e++;
                v++;
            }
        }
        for (int k = 0; k < frames; k++) {
            MSPart* p = (MSPart*)file->parts[k];
            const char* name = p->name;
            if (name == 0)
                name = "";
            if (strnicmp(name, "frame", 5) == 0 && strlen(name) >= 7) {
                int idx = name[5] * 10 + name[6] - 0x210;
                if (idx < 0 || idx >= frames) {
                    MsgStr msg;
                    msg = "Invalid frame '";
                    msg += name;
                    msg += "'";
                    throw MsgError(msg);
                }
                MSSubList* s = p->meshes.At(0);
                MeshElem* d = el;
                for (i = 0; i < s->subs.size(); i++) {
                    MSSub* sb = s->subs[i];
                    MSVert* vp = sb->verts;
                    float* v = (float*)vp;
                    int m = sb->n;
                    for (; m > 0; m--) {
                            MeshVec* a = &d->a[idx];
                            a->f[0] = vp->v[0];
                            a->f[1] = v[1];
                            a->f[2] = v[2];
                            MeshVec* b = &d->b[idx];
                            b->f[0] = v[3];
                            b->f[1] = v[4];
                            b->f[2] = v[5];
                            d++;
                            v += 11;
                            vp++;
                        }
                }
            } else {
                DEBUG_LOG("error in name");
            }
        }
    }
}
