// Stage sound-point loader (0x416260): data/stage<N>.npf (0x2c-byte records at +0x24c8, count +0x24cc)
// and data/stage<N>.spf (SoundSource array at +0x24d4, count +0x24d0).
#include <string>
#include <new>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "unk_416260.h"

#define AT(T, off) (*(T*)((char*)this + (off)))

struct NpfRec {            // 0x2c bytes: 4 speech ids, two Vector3 at 0x14 and 0x20 (array through the EH iterators)
    char id[4];
    char pad[0x28];
    NpfRec() {}
    ~NpfRec();             // 0x40b480
};
struct SfxRec {            // sound table entry (stride 0x20) in the Game object at +0x139490
    BYTE alloc;
    const char* ptr;       // +4
    unsigned int len;      // +8
    unsigned int res;      // +0xc
    float height;          // +0x10
    int volume;            // +0x14
    float nearDist;        // +0x18
    float farDist;         // +0x1c
};
extern int DAT_0050143c;
extern char* DAT_0056b0c8;
extern char DAT_00508440[];   // _itoa scratch buffer

// The one path string of LoadSoundFiles, in the flavours the original has at each site: default ctor and the
// first appends out of line, then appends expanded around _Grow (0x402980) / _Eos (0x402960) calls, and the
// in-loop assign/append expanded with _Eos inline.
struct SndPath {
    SndPath(const std::string& x) : alloc(*(const std::allocator<char>*)&x) { Tidy(false); Assign(x, 0, std::string::npos); }
    ~SndPath() { ((std::string*)this)->~basic_string(); }
    void Tidy(bool built);                                               // 0x402700
    SndPath& Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
    SndPath& AppendOut(const char* s, unsigned int n);                   // 0x403ba0
    bool Grow(unsigned int n, bool trim);                                // 0x402980
    void Eos(unsigned int n);                                            // 0x402960
    void AppendA(const char* s)                                          // append(s): _Grow and _Eos as calls
    {
        unsigned int m = strlen(s);
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = m + len, false)) {
            memcpy(ptr + len, s, m);
            Eos(n);
        }
    }
    void AssignB(const char* s)                                          // assign(s): _Grow as a call, _Eos inline
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
    void AppendB(const char* s, unsigned int m)                          // append(s, n): _Grow as a call, _Eos inline
    {
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = m + len, false)) {
            memcpy(ptr + len, s, m);
            ptr[len = n] = 0;
        }
    }
    void AppendS(const SfxRec* x)                                        // append(*(string*)x, 0, npos)
    {
        unsigned int n = std::string::npos;
        unsigned int k = x->len;
        if (k < n) n = k;
        if (std::string::npos - len <= n) {
            std::_Xlen();
        }
        unsigned int e;
        if (0 < n && Grow(e = n + len, false)) {
            memcpy(len + ptr, x->ptr == 0 ? "" : x->ptr, n);
            ptr[len = e] = 0;
        }
    }
    const char* c_str() const { return ptr == 0 ? "" : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// NONMATCHING: RALLYTROPHY 0x416260
// Tried 2026-10-31: found pos.y += r->height, append(*(string*)r,0,npos), per-iteration Vector3 (EH state 5), float pos/ints declared at top
// (229->162; 142 if num is char[4], which the original frame implies but we keep char[8] in its own blocks); still differs:
// `this` in ebx / zero in ebp (original swapped), NpfRec loop strength-reduced (original steps a plain pointer), and the
// path dtor exit ordering. Volatile zero/self, pointer loops, i++/src++ placement, decl orders did not flip ebx/ebp.
// num[4] rejected (2026-11-01): _itoa of the stage int overflows 4 bytes from 1000 up, so the buffer stays 8.
// Tried 2026-11-01 re-pass (num[8] kept): 23 more variants (volatile zero/self, decl orders, hoisted num/pos/count/recs/i, recs++ and src++ loops, float pos[3] = 1821 bytes but 184 insns) stay at 162 insns; ebx/ebp roles unchanged.
// Pass 2026-11-16 (r26): no change kept (162 insns, 1837/1822). Register-masked diff shows the only real differences are the ebx(this)/ebp(zero) swap
// and the NpfRec loop base bias (+0x20 here, plain recs in the original); the extra inlined path dtor at `return` (+30) is the other. Nesting the second
// phase in `if (Exists)` removes that dtor but f2 then shares f's 16K slot (frame 0x40c0 vs 0x8138); do/while, while, else, extra braces do the same.
// Also no effect: &recs[i] alias, pointer/char* steppers, named Vector3 members, hoisted i/zero, len+ptr order, reorder.py.
// 2026-12-05 (rung 10, dead-log pass): 1.00 logs 'Load pacenotes' (after the two clears), 'Loading pacenotes' (after the magic/version check) and 'load soundfile %s' with path.c_str() (before the .spf Exists). Restored here: identical code (1837/814). Plain std::string (+=, =) with the three logs: sites 2-3 append and 7-8 _Eos inline (1973/1417). Any 3 extra inline expansions (e.g. an inline getter for DAT_0056b0b0 at its 3 sites) give the original's exact string call pattern (append(s,n) out of line twice, _Grow/_Eos calls up to .spf, _Eos inline in the loop; nested phase 2 needs 4, the return-path dtor counts one) at 1818 bytes, but ebx/ebp stay swapped and the `this` spill slot is missing (ebx/ebp-swapped diff 330 lines vs 314 here): not kept.
// 2026-12-08 (k1): inline getter Snd() for DAT_0056b0b0 (3 sites, the three-extra-inline-calls lever) closes the size gap: 1822 == 1822 bytes, 807 differing (register swap ebx/ebp unchanged). No effect: decl-order permutations of the 4 int locals, shared zero local, i hoisted, count2 in the loop test, pointer/char* NpfRec steppers (1822/807 or worse), extra zero inits (+4..+8 bytes). NOT MERGED (merge review 2026-12-08): the one-use Snd() accessor is steering in a non-exact function (same ruling as Car::LoadTextures' MaterialOf); keep it as the size lever for when the ebx/ebp swap is solved.
// 2026-12-09 (rung 2, w6): base without Snd() stays 1837/1822, 814 differing, insdiff --norm 194. Snd() getter would give 1822 size-exact/190 lines (steering, not kept). ~45 compiles, none better than 194: NpfRec cursor forms (r++ in for/body, pointer loop test, recs[i] via AT field, id* local), loop bound via AT(0x24cc) (201), Read straight into the member field (273), phase 2 nested in if(Exists) (1791 bytes, 170 lines but shrinks the frame: f/f2 share a slot, not the original), src via AT(0x24d4)[i] (207), hoisted i/tmp/count, AppendA npos-first, this alias, Vector3/float[3] members, clear-order swap, extra AT(4) read in loop. Left: ebx(this)/ebp(zero,i) swap, NpfRec +0x20 base bias, early-return epilogue.
// 2026-12-13 (iteration 133, rung 3b, ~42 compiles): indexing the SoundSource array (`src[i]`, AddSource(&src[i])) instead of the src++ stepper fixes the ebx(this)/ebp(i) swap: insdiff --norm 192 -> 116 lines (size 1841/1822, 985 differing bytes: more bytes, far fewer lines). Left: NpfRec +0x20 base bias, early-return path dtor cloned (+30 bytes; nesting phase 2 in if(Exists) gives 92 lines but 1795 bytes, f/f2 share a slot), AppendA loads npos after strlen (original before, len as memory operand), lea-temp rotation in the Read(&local) pushes. No effect: hoisted stage int (worse, takes a register), shared num buffer (1819 bytes, 217 lines), count2 loop test, Read order swap, p/char* NpfRec forms, AppendA operand forms.
// 2026-12-14 (iteration 150, rung 3b, ~8 compiles): a local `NpfRec* r = recs + i` for the per-record id/Read(+0x14/+0x20) accesses (5 uses, natural) removes the +0x20 base bias: 1838/1822 bytes (was 1841), 812 differing bytes (was 985), insdiff --norm 118 lines (116 before: bias hunk gone, scratch-register hunks shifted). Nesting phase 2 in if(Exists) on top: 94 lines but 1792 bytes (f/f2 share a slot, as before), not kept. No effect: len+ptr in AppendA memcpy. Left: lea/edx scratch rotation in the Read(&local) pushes, AppendA load order, early-return path dtor clone (+30).
// 2026-12-14 (iteration 158, rung 3b, ~30 compiles): magic/ver as a header struct `struct { int magic, ver; } h` (natural: the file header's two ints, in file order) gives 1838/1822 bytes, 807 differing (was 812), insdiff --norm 116 lines (unchanged). The original keeps ONE path-dtor expansion (the early .spf-missing exit jumps into the shared tail, pops before the `je`) and f/f2 in separate slots (f at esp+0x4c, f2 at +0x40c4): f2 as function-scope object after `return` keeps the slots but clones the dtor (+30); every nested form (if(Exists), goto/label, do-while+break, for(;;)+break) shares f's slot (1792 bytes, 92 lines, frame 0x40c0 vs 0x8138); goto over `File f2` is error C2362; ctor-before-Exists gives 1857/139. No effect: SfxRec::c_str() accessor or `x->ptr ? x->ptr : ""` in AppendS, ptr+len vs len+ptr in AppendS memcpy, decl-order permutations of idx/count2/header, 3-exit form (`if (magic bad) { f2.Close(); return; }`, 1856/121). Left: AppendS register roles (orig M in esi, src via eax; ours M in edi, src in esi), Read(&local) lea rotation one step behind (orig ecx,edx,eax), early-exit dtor clone.
// 2026-12-14 (iteration 163, rung 3b, ~0 compiles): re-read all history, ehmap (no EH frame to compare) and sizegap: gap is the cloned early-return path dtor (+30) offset by -19/-5/-4/-3 in AppendA/AppendS; every remedy for that (nesting, goto, do-while, for(;;), ctor-before-Exists, 3-exit) is already recorded, so no new compiles were spent. No change kept.
void StageSoundLoader::LoadSoundFiles()
{
    int idx, count2;
    struct { int magic, ver; } h;
    AT(NpfRec*, 0x24c8) = 0;
    AT(int, 0x24cc) = 0;
    SndPath path(AT(std::string, 8));
    path.AppendOut("data/stage", strlen("data/stage"));
    {
        char num[8];
        _itoa(AT(int, 4), num, 10);
        path.AppendOut(num, strlen(num));
    }
    path.AppendA(".npf");
    if (File::Exists(path.c_str())) {
        File f;
        f.Open(path.c_str(), 0x81);
        f.Read(&h.magic, 4);
        f.Read(&h.ver, 4);
        if (h.magic == 0x1234 && h.ver == 100) {
            int count;
            f.Read(&count, 4);
            AT(int, 0x24cc) = count;
            NpfRec* recs = new NpfRec[count];
            AT(NpfRec*, 0x24c8) = recs;
            for (int i = 0; i < count; i++) {
                NpfRec* r = recs + i;
                for (int j = 0; j < 4; j++) {
                    int tmp;
                    f.Read(&tmp, 4);
                    r->id[j] = (char)tmp;
                    if (tmp != -1)
                        DAT_0056b0b0->LoadSpeech(tmp);
                }
                f.Read((char*)r + 0x14, 0xc);
                f.Read((char*)r + 0x20, 0xc);
            }
        }
        f.Close();
    }
    path.Assign(AT(std::string, 8), 0, std::string::npos);
    path.AppendA("data/stage");
    {
        char num[8];
        _itoa(AT(int, 4), num, 10);
        path.AppendA(num);
    }
    path.AppendA(".spf");
    if (!File::Exists(path.c_str()))
        return;
    File f2;
    f2.Open(path.c_str(), 0x81);
    f2.Read(&h.magic, 4);
    f2.Read(&h.ver, 4);
    if (h.magic == 0x3100 && h.ver == 100) {
        f2.Read(&count2, 4);
        AT(int, 0x24d0) = count2;
        SoundSource* src = new SoundSource[count2];
        AT(SoundSource*, 0x24d4) = src;
        for (int i = 0; i < AT(int, 0x24d0); i++) {
            Vector3 pos;
            f2.Read(&pos, 0xc);
            f2.Read(&idx, 4);
            SfxRec* r = (SfxRec*)(DAT_0056b0c8 + idx * 0x20 + 0x139490);
            path.AssignB("data/soundfx/");
            path.AppendS(r);
            src[i].is3D = true;
            src[i].loop = true;
            src[i].SetSample(DAT_0056b0b0->LoadSample(path.c_str()));
            src[i].SetVolume(r->volume * DAT_0050143c / 100);
            src[i].SetRange(r->nearDist, r->farDist);
            pos.y = pos.y + r->height;
            src[i].SetPosition(&pos);
            DAT_0056b0b0->AddSource(&src[i]);
        }
    }
    f2.Close();
}
