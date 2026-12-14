// BMF model chunk readers: batch (0x2c / 0x24 byte vertices), vertex array and polylist.
#include <string>
#include <stdexcept>
#include "unk_4b1af0.h"
#include "unk_476490.h"

// Layout view of File: stream pointer then name.
struct FileNameView { void* stream; std::string name; };
static __forceinline const std::string& FName(File* f) { return ((FileNameView*)f)->name; }

struct TriBuf { TriBuf() {} ~TriBuf() {} unsigned short s[4]; };
template<int N> struct TmpN { TmpN() {} ~TmpN() {} unsigned int r[N]; };
struct V11 { unsigned int f[11]; };
struct BStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Tidy(bool b);
    bool Grow(unsigned int n, bool trim);
    BStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); len = n; ptr[n] = 0; }
    }
    ~BStr() { Tidy(true); }
};
#pragma comment(linker, "/alternatename:?Tidy@BStr@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@BStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")

struct PStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void AssignCall(const char* s, unsigned int n);
    PStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; AssignCall(s, strlen(s)); }
    ~PStr() { if (ptr != 0) { if (((unsigned char*)ptr)[-1] != 0 && ((unsigned char*)ptr)[-1] != 255) --((unsigned char*)ptr)[-1]; else alloc.deallocate(ptr - 1, res + 2); } }
};

// NONMATCHING: RALLYTROPHY 0x4b1af0 (inlined std::string/throw construction differs from original)
// Tried 2026-10-31 re-pass: if(i<n) for(q=...;;) guard loops bloat (+100 bytes) here, only the plain for(i=n,q=v+5;i>0;i--,q+=11) form works; ntris read through an address-taken pointer (ntris spilled like the original) 91->67; still differs: file/ntris-counter ebx/ebp swapped (file gets ebp), mov ecx,esi/lea d placement vs jle, r[7]/r[8] reload rotation, tri-loop store interleave; per-store block temps, p[0..2], p+=3 and PStr/BStr variants no effect.
// Tried 2026-11-01 twin-idiom re-pass: ReadBatchSmall's named temp for vertex word 6 + volatile first two tri stores, plain ntris (no address-taken pn) 67->34 (969 vs 970 bytes); still differs: file/ntris registers swapped (original file=ebx, ntris=ebp; ours reversed; cnt copies, f aliases, countdown loop, volatile file no effect), lea esi/mov ecx,esi before jle, third add esi,2 one slot early; permute -r 40 found nothing better.
// 2026-11-18: ReadBatchSmall's explicit guards (if (nverts > 0) on loop 1; i = 0; if (ntris > 0) for (p = idx; ...) on loop 2) 70 -> 62 and fixes the jle/mov ecx,esi and third add esi,2 scheduling hunks; file/ntris ebx/ebp swap remains (nt copy, ntris*3*2, declaration order, mid-ctor decls no effect).
// 2026-12-03: ntris*3*2 / (ntris*3)<<1, mid-decl order, nt copy, File* const alias, countdown loop 2 all unchanged (604 B) or worse; the 1 byte is just lea eax,[ebp+ebp*2+0] (ebp base forces disp8), so it is purely the file=ebx/ntris=ebp swap.
// 2026-12-04 (loop, ~45 compiles): unsigned/short ntris, end-pointer/countdown loops, const std::string& name, File& alias, extra FName use, mesh store order (575 differing, steering only, not kept), permute.py 162 rounds and reorder.py (0 reorderable blocks): the file/ntris ebx/ebp swap stays.
// 2026-12-05 (debug-log lever): not applicable. The 1.00 logger sites here are all file_error's "file error: %s %s", which 1.01 still calls (empty FUN_00402c90, already in the header ctor); no compiled-out log to restore.
// 2026-12-06 (loop rung 2, ~14 compiles): ReadBatchSmall's `unsigned short a = t[0]; p++` form with all three stores volatile 604 -> 601 (only the file/ntris ebx/ebp swap remains; Small has file=ebp, ntris=ebx and matches, so the original Big has extra ntris weight). No effect: t[3], t outside loop, TmpN decl order, &tmp.r[0], ntris*3*2, unsigned ntris, i != 0, ntris > i, mesh store order, new order, File* f alias; V11 local 914.
// 2026-12-08 (steering cleanup): volatile stores/tests removed (plain p[0..2] stores, plain t[k] >= nverts): 969/970 bytes, 604 diff -> 953/970, 621 diff. The volatile form bought 16 bytes of size and 17 diff bytes; restore if the ebx/ebp swap is ever solved.
// 2026-12-08 (cleanup pass 2): index stores moved after the bounds test (plain, steering-free; idx is unreachable after the throw): 973/970 bytes, 575 diff (better than the volatile form's 604). With the stores before the test and `unsigned short a` hoist: 953, 621. (Merge review 2026-12-08: the test-before-store order (973/575) was NOT kept: the original stores the three indices before the bounds test; restored the store-first plain form.)
// 2026-12-06 (merge review): the agent's extra volatile third store + `unsigned short a` read (604 -> 601) was not merged: steering kept for a partial gain.
// 2026-12-13 (iteration 123, rung 3b, ~14 compiles): no change kept (still 953/970, 621 diff, 92 insdiff lines). Tried: for(i=0,p=idx;...) without the ntris guard, mesh ntris store hoisted before the loops (949, 595 diff but 117 insns), short ntris (967, 642), new unsigned short[ntris*3], one-line and late ntris declarations, idx allocated after tmp, DynamicMesh allocated after tmp (947, 671), Read(t,6): all unchanged or worse. Best partial: unsigned short loop counter j (962, 600 diff, same 92 insns) changes behaviour for ntris > 65535 so not kept. file=ebx/ntris=ebp swap remains.
// 2026-12-13 (iteration 143, rung 3b, ~12 compiles): `*p++ = t[k]` stores and unsigned compares `t[k] >= (unsigned)nverts` (natural): insdiff --norm 92 -> 65 lines, 954/970, 626 diff bytes (was 953, 621; bytes slightly worse but far fewer differing instructions; remaining hunks are the file=ebx/ntris=ebp swap and its consequences). No effect: t via pointer, short t, unsigned nverts (956, 68), reversed test order (67), `i < ntris` / `0 < n` guards, ntris*3*sizeof(short).
// 2026-12-13 merge review (iteration 143): the `(unsigned)nverts` compares were NOT kept: the original tests with jge (signed, int promotion of t[k]), the cast gives jae; kept only the `*p++ = t[k]` stores (agent-measured 69 insdiff --norm lines alone).
// 2026-12-14 (iteration 155, rung 3b, ~36 compiles): the triangle record read into a class temp (TriBuf, same shape as TmpN: ctor/dtor, `tri.s[k]` reads) instead of a plain `unsigned short t[4]` local: stores through p now kill the t loads like the original (word loads for the stores, separate dword&0xffff loads for the compares, no hoisted dword CSE), 954/970 -> 969/970, 626 -> 455 differing, insdiff --norm 71 -> 49 lines; only the file=ebx/ntris=ebp swap and its consequences remain. Plain local, pointer to local array, union/bitfield views, short t, inline compare helper, p via mesh member, `!=`/no-guard loop tests: no gain. A pointer into the vertex scratch (t = (unsigned short*)r) gives 963/970 and 44 lines but shrinks the frame by 8 bytes.
// 2026-12-14 merge review: kept TriBuf: the original's unwind map has a second destructible local (state 3, parent = the record temp's state 2), so a class temp here is evidence-backed, not steering. 954 -> 969 bytes, 626 -> 455.
void ModelFile::ReadBatch(File* file, ModelOut* out)
{
    int mat = FUN_004af230(file);
    int nverts = FUN_004af230(file);
    int ntris = FUN_004af230(file);
    DynamicMesh* mesh = new DynamicMesh;
    BmfVertex* v = new BmfVertex[nverts];
    unsigned short* idx = (unsigned short*)operator new(ntris * 6);
    TmpN<11> tmp; unsigned int* r = tmp.r;
    TriBuf tri;
    int i; unsigned int* q;
    if (nverts > 0) for (i = nverts, q = (unsigned int*)v + 5; i > 0; i--, q += 11) {
        file->Read(r, 0x2c);
        q[-5] = r[0]; q[-4] = r[1]; q[-3] = r[2]; q[-2] = r[3]; q[-1] = r[4]; q[0] = r[5];
        unsigned int c = r[6] | 0xff000000; q[1] = c; q[2] = r[7]; q[3] = r[8]; q[4] = r[7]; q[5] = r[8];
    }
    unsigned short* p;
    i = 0; if (ntris > 0) for (p = idx; i < ntris; i++) {
        file->Read(tri.s, 8);
        *p++ = tri.s[0]; *p++ = tri.s[1]; *p++ = tri.s[2];
        if (tri.s[0] >= nverts || tri.s[1] >= nverts || tri.s[2] >= nverts)
            throw file_error(FName(file), *(std::string*)&BStr("BMF batch chunk failed due to illegal vertex index"));
    }
    *(short*)((char*)mesh + 0xe) = ntris;
    *(short*)((char*)mesh + 0xc) = nverts;
    *(void**)((char*)mesh + 8) = idx;
    *(void**)((char*)mesh + 4) = v;
    *(void**)mesh = materials[mat];
    out->batches.push_back(mesh);
}

// FUNCTION: RALLYTROPHY 0x4b1ec0
// Record temp sized to the record (TmpN<9>), vertex cursor based at word 5, explicit `if (n > 0)` guards on both
// loops. The three index stores are volatile with p++ after the first two; the first index is read into an unsigned
// short before the third p++. The volatile casts only steer scheduling; the original source form is unknown.
// History: analysis/history/unk_4b1af0.md
void ModelFile::ReadBatchSmall(File* file, ModelOut* out)
{
    int mat = FUN_004af230(file);
    int nverts = FUN_004af230(file);
    int ntris = FUN_004af230(file);
    DynamicMesh* mesh = new DynamicMesh;
    BmfVertex* v = new BmfVertex[nverts];
    unsigned short* idx = (unsigned short*)operator new(ntris * 6);
    TmpN<9> tmp; unsigned int* r = tmp.r;
    int i; unsigned int* q;
    if (nverts > 0) for (i = nverts, q = (unsigned int*)v + 5; i > 0; i--, q += 11) {
        file->Read(r, 0x24);
        q[-5] = r[0]; q[-4] = r[1]; q[-3] = r[2]; q[-2] = r[3]; q[-1] = r[4]; q[0] = r[5];
        unsigned int c = r[6] | 0xff000000; q[1] = c; q[2] = r[7]; q[3] = r[8]; q[4] = r[7]; q[5] = r[8];
    }
    unsigned short* p;
    i = 0; if (ntris > 0) for (p = idx; i < ntris; i++) {
        unsigned short t[4];
        file->Read(t, 6);
        *(volatile unsigned short*)p = t[0]; p++; *(volatile unsigned short*)p = t[1]; p++; *(volatile unsigned short*)p = t[2];
        unsigned short a = t[0]; p++;
        if (a >= nverts || (*(volatile int*)&t[1] & 0xffff) >= nverts || (*(volatile int*)&t[2] & 0xffff) >= nverts)
            throw file_error(FName(file), *(std::string*)&BStr("BMF batch chunk failed due to illegal vertex index"));
    }
    *(short*)((char*)mesh + 0xe) = ntris;
    *(short*)((char*)mesh + 0xc) = nverts;
    *(void**)((char*)mesh + 8) = idx;
    *(void**)((char*)mesh + 4) = v;
    *(void**)mesh = materials[mat];
    out->batches.push_back(mesh);
}

// FUNCTION: RALLYTROPHY 0x4b2290
void ModelFile::ReadVertices(File* file, ModelOut* out)
{
    int n = FUN_004af230(file);
    BmfVec12* a = new BmfVec12[n];
    out->verts = a;
    out->vertCount = n;
    file->Read(a, n * 12);
}

// FUNCTION: RALLYTROPHY 0x4b2330
void ModelFile::ReadPolylist(File* file, ModelOut* out)
{
    int n = FUN_004af230(file);
    out->polyCount = n;
    int bytes = n << 4;
    unsigned int* p = (unsigned int*)operator new(bytes);
    out->polys = p;
    file->Read(p, bytes);
    int i = 0; unsigned int* q;
    if (i < n) for (q = p;;) {
        unsigned int k = *q;
        if (k >= materials.size()) {
            PStr msg("BMF polylist chunk failed: illegal material index");
            throw file_error(FName(file), *(std::string*)&msg);
        }
        *q = (unsigned int)materials[k];
        i++; q += 4; if (i >= n) break;
    }
}
