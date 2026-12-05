// Highscore tables (0x48fe20-0x49094f): class RecordTable, embedded in the game object at +0x5c30.
// Records are ScoreRecord (0x60 bytes); a list holds the ten best of one car class.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include <string.h>
#include <windows.h>

extern char DAT_005070b0[];            // default player name
extern int DAT_004ff344;               // file versions: 0x20010823
extern int DAT_004ff348;               // 0x20011129
extern int DAT_004ff34c;               // 0x20020111
extern int DAT_004ff350;               // 0x20020122 (current)
extern int DAT_004ff354[];             // car class remap for the older file versions
extern DWORD DAT_004ff3d4[];           // cipher key

// The file cipher (XXTEA over dwords); an empty class in the original (this is unused).
class Cipher {
public:
    Cipher() {}
    ~Cipher() {}
    void Encrypt(DWORD* data, DWORD* key, int count);   // 0x4010f0
    void Decrypt(DWORD* data, DWORD* key, int count);   // 0x401180
};

// FUNCTION: RALLYTROPHY 0x48fe20
RecordTable::RecordTable()
{
    dirty = 0;
    FUN_0048fe40();
}

// FUNCTION: RALLYTROPHY 0x48fe40
// 2026-12-04 rung 0: fixed 1 relocation target (GetSystemTime, not GetLocalTime)
// Plain indexing; the byte pointer at unk1f declared before the memset anchors the strength-reduced loop pointer
// at +0x1f (with record->unk1e/unk1f stores it anchors at +0x1e).
void RecordTable::FUN_0048fe40()
{
    SYSTEMTIME now;
    GetSystemTime(&now);
    for (int g = 0; g < 5; g++) {
        int count = 11;
        int base;
        if (!g) {
            count = 13;
            base = 0;
        } else {
            base = g * 11 + 2;
        }
        for (int h = 0; h < count; h++) {
            for (int k = 0; k < 23; k++) {
                int car = k;
                if (!k) {
                    car = 1;
                }
                for (int e = 0; e < 10; e++) {
                    ScoreRecord* record = (ScoreRecord*)records + ((base + h) * 23 + k) * 10 + e;
                    char* p = &record->unk1f;
                    memset(record, 0, sizeof(ScoreRecord));
                    strcpy(record->name, DAT_005070b0);
                    record->date = now;
                    p[-1] = 0;
                    p[0] = car;
                    int t = 0x8ca0;
                    int* split = record->splits;
                    for (; t < 0x60ae0; t += 0x8ca0) {
                        *split++ = t;
                    }
                    record->time = 0x57e40;
                    if (h < 3) {
                        record->time = 0x36ee80;
                    }
                    record->unk5c = 0.0f;
                }
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48ffd0
RecordEntry* RecordTable::FUN_0048ffd0(int a, int b, int c, int d)
{
    int group = a;
    if (group) {
        group = group * 11 + 2;
    }
    return (RecordEntry*)(records + (((group + b + 3) * 23 + d) * 10 + c) * 0x60);
}

// FUNCTION: RALLYTROPHY 0x490010
RecordEntry* RecordTable::FUN_00490010(int a, int b, int c, int d)
{
    int group = a;
    if (group) {
        group = group * 11 + 2;
    }
    return (RecordEntry*)(records + (((group + b) * 23 + d) * 10 + c) * 0x60);
}

// The record at (list, car class, rank), written out at every use as the inlined accessor 0x490010 leaves it.
#define RT_REC(list, car, i) ((ScoreRecord*)records + (((list) * 23 + (car)) * 10 + (i)))

// FUNCTION: RALLYTROPHY 0x490050
// Matched 2026-11-20: every record access written as the plain indexed expression RT_REC (no first/p/key locals);
// VC6 does its own CSE and strength reduction. Earlier attempts kept below.
// Insert by the 0x54 time into the list of the stage and the list of the car class.
// Same structure and size as the original; register allocation differs (key/record/first end up in other registers).
// Tried 2026-10-30 night: declaring i after result (i gets ebx) and `!a ? 0 : a*11+2` (jne layout) took 70->61; indexed loops, key/first order, self pointer, tp++ walkers did not help; original keeps this in ebp, key in esi, first in edi, ours allocates them differently (330 vs 341 bytes).
// Tried 2026-10-31 re-pass: char* p computed from the base (records + list*230*0x60 + 0x54) beside first took 61->43 insns; ~45 variants (decl-order permutations, list/key forms, volatile record/this, rederived first, first[i] stores) stayed at 43; original keeps this in ebp/record in eax short-lived and spills list into the key slot, ours puts this in eax and record in ebp (332 vs 341 bytes).
// Pass 2026-11-15 (r18): second loop with fresh locals (l2, f2, p2, k) keeps this in ebp like the original: 43 -> 35 insns, 332 -> 328 bytes; first-block decl permutations, scoped i in loop 1, key forms did not move it.
int RecordTable::FUN_00490050(ScoreRecord* record, int a, int b)
{
    int result = 0;
    int list = !a ? 0 : a * 11 + 2;
    list += b + 3;
    for (int i = 0; i < 10; i++) {
        if (record->splits[9] < RT_REC(list, 0, i)->splits[9]) {
            dirty = 1;
            if (!i) result = 1;
            for (int j = 9; j > i; j--) *RT_REC(list, 0, j) = *RT_REC(list, 0, j - 1);
            *RT_REC(list, 0, i) = *record;
            break;
        }
    }
    int car = record->unk1f;
    for (int k = 0; k < 10; k++) {
        if (record->splits[9] < RT_REC(list, car, k)->splits[9]) {
            dirty = 1;
            for (int j = 9; j > k; j--) *RT_REC(list, car, j) = *RT_REC(list, car, j - 1);
            *RT_REC(list, car, k) = *record;
            break;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4901b0
// Matched 2026-11-20: every record access written as the plain indexed expression RT_REC (no first/p/key locals);
// VC6 does its own CSE and strength reduction. Earlier attempts kept below.
// Insert by the 0x58 time.
// Same structure and size as the original; register allocation differs (key/record/first end up in other registers).
// Tried 2026-10-31: i declared after list (i gets ebx-like early zero not reproduced) took 70->61; i before/after result, chained init, indexed first[i].time, block-scoped time, key/first order did not help; original keeps i in ebx, key in esi, first in edi, ours puts i in eax (330 vs 341 bytes).
// Tried 2026-10-31 re-pass: char* p = records + list*230*0x60 + 0x58 stepped by 0x60 (61->43), then second store as first[i] = *record (43->35); ~30 variants (decl orders, ternary forms, volatile p/this, result placement, first derived from p) stayed at 35; still ours puts key in edi and this/record swapped vs original (this in ebp, key esi, first edi).
// 2026-11-11 (permute.py with the new mutations): `int i = 0` before `list += b + 3` and `i = 0` before the class
// list expression give the original's first half (this in ebp); 35 -> 13 insns. The original recomputes the last
// store from list and i (exact size with that form, but then this/record swap registers throughout); 128 ordering
// combinations, all 720 declaration orders and eight zero-first forms did not combine the two.
// 2026-11-18: flat second store records[list*10+i] (also via this-pointer, first-based, hoisted idx before/after first, flat compare, first[i].time compare without p) all regress 14 -> 56..96 insns (this/record swap, this in eax); no variant kept.
// Pass 2026-11-16 (r21): fresh locals (l2/f2/p2/k) in the second loop, with or without a fresh counter, regress 13 -> 35 insns here (this form needs i reused); fresh f2/p2/l2 with i reused stay at 13; recomputing the last store from list+i gives exact size but 54 insns.
int RecordTable::FUN_004901b0(ScoreRecord* record, int a, int b)
{
    int result = 0;
    int list = !a ? 0 : a * 11 + 2;
    list += b + 3;
    for (int i = 0; i < 10; i++) {
        if (record->time < RT_REC(list, 0, i)->time) {
            dirty = 1;
            if (!i) result = 1;
            for (int j = 9; j > i; j--) *RT_REC(list, 0, j) = *RT_REC(list, 0, j - 1);
            *RT_REC(list, 0, i) = *record;
            break;
        }
    }
    int car = record->unk1f;
    for (int k = 0; k < 10; k++) {
        if (record->time < RT_REC(list, car, k)->time) {
            dirty = 1;
            for (int j = 9; j > k; j--) *RT_REC(list, car, j) = *RT_REC(list, car, j - 1);
            *RT_REC(list, car, k) = *record;
            break;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x490310
// Matched 2026-11-20: every record access written as the plain indexed expression RT_REC (no first/p/key locals);
// VC6 does its own CSE and strength reduction. Earlier attempts kept below.
// Insert by the 0x58 time, without the +3 list offset.
// Same structure and size as the original; register allocation differs (key/record/first end up in other registers).
// Tried 2026-10-31 night: i first + result = i, (!a ? 0 : X) + b gave 70->68; a?X:0, if-form, indexed first[i].time, record-pointer loop, base alias, key/first predeclared, volatile key did not help; original keeps i in ebx, key in esi, first in edi, time in ecx (ours: i eax, key edi, time esi).
// Tried 2026-10-31 re-pass: char* p = records + list*230*0x60 + 0x58 stepped by 0x60, second store as first[i] = *record (70->35); ~30 variants (decl orders, p from first/&first->time, key/first order, volatile key, ternary forms) stayed at 35; ours puts key in edi and first in esi where the original has key esi, first edi (326 vs 339 bytes).
// 2026-11-11 (permute.py with the new mutations): `int i = 0` before `list += b + 3` and `i = 0` before the class
// list expression give the original's first half (this in ebp); 35 -> 13 insns. The original recomputes the last
// store from list and i (exact size with that form, but then this/record swap registers throughout); 128 ordering
// combinations, all 720 declaration orders and eight zero-first forms did not combine the two.
// Pass 2026-11-16 (r21): fresh locals (l2/f2/p2/k) in the second loop, with or without a fresh counter, regress 13 -> 35 insns here (this form needs i reused); fresh f2/p2/l2 with i reused stay at 13; recomputing the last store from list+i gives exact size but 54 insns.
int RecordTable::FUN_00490310(ScoreRecord* record, int a, int b)
{
    int result = 0;
    int list = (!a ? 0 : a * 11 + 2) + b;
    for (int i = 0; i < 10; i++) {
        if (record->time < RT_REC(list, 0, i)->time) {
            dirty = 1;
            if (!i) result = 1;
            for (int j = 9; j > i; j--) *RT_REC(list, 0, j) = *RT_REC(list, 0, j - 1);
            *RT_REC(list, 0, i) = *record;
            break;
        }
    }
    int car = record->unk1f;
    for (int k = 0; k < 10; k++) {
        if (record->time < RT_REC(list, car, k)->time) {
            dirty = 1;
            for (int j = 9; j > k; j--) *RT_REC(list, car, j) = *RT_REC(list, car, j - 1);
            *RT_REC(list, car, k) = *record;
            break;
        }
    }
    return result;
}


// The record of the oldest file version (0x68 bytes).
struct OldScoreRecord {
    char name[0x1e];                   // 0x00
    int carClass;                      // 0x20: index into DAT_004ff354
    char unk24;                        // 0x24: car class
    char pad25[3];
    SYSTEMTIME date;                   // 0x28
    int splits[10];                    // 0x38
    int time;                          // 0x60
    int unk64;
};

// FUNCTION: RALLYTROPHY 0x490470
// Was: NONMATCHING, 2 bytes (the 23-slot reloaded into esi in the original, ecx in ours).
// 2026-12-04 (rung 5): permute.py 3 seeds x ~95 rounds x ~15 variants (about 4000 compiles, 63 min), reorder.py on the store block (search space exhausted), 54 base/h/e/c type combinations, counts temp/split/post-increment forms, h+base+3 and 3+base+h orders, record fields re-read from the slot, unk5c order: all still 2 bytes (esi vs ecx).
// 2026-12-03 (agent): ~45 more (store order, c as int/unsigned/char/pre-decrement, counts[c] split or via temp, base+h+3 permutations in either or both stores, h from 3, record at e-loop scope, memset size, ternary form, field assignment order): still 2 bytes.
// 2026-12-03: ~14 more (counts[c] split/temp/commuted forms, record/old declared at h/g/function scope, c from old.unk24, loop h from 3, store order): still 2 bytes (esi vs ecx).
// 2026-11-20: 543 -> 2 differing bytes (929 = 929) by dropping every cached local: RT_REC(base + h, k, e) written out at each use
// in the first format (no record pointer), RT_REC(base + h + 3, ...) in the second (no hoisted +3), c = unk1f - 1 with car c + 1,
// and counts[c]++ (unsigned char) as the index. Residual: the 23*(base+h)+70 slot is loaded into esi in the original, ecx here
// (`mov esi,[esp+0x10]; add eax,esi`). No change from ~45 variants + permute.py (30 rounds): operand orders, raw index expressions,
// count pointer/reference, index/list/car locals (all worse), shared or unsigned loop variables, continue form, unk5c/time order.
// Earlier history (cached-pointer forms, 914-918 bytes, 77-94 insns) is in git.
// Loads the highscore file: the current format is the whole table, enciphered; the older formats are converted.
// 2026-12-04 rung 6 (agent, ~65 compiles): RT_REC as byte-arithmetic/&arr macro, free or member Rec() accessor (worse: 913 bytes), h-loop body as forceinline/inline helper (all 24 parameter orders: same 2 bytes), trivial predecessor, load after save, counts at function/g scope: no change; the esi/ecx pick looks independent of context.
// 2026-12-04 (loop rung 7): ~62 more variants (index types, counter temps, hoisted record/old, memcpy/zero loop): the same 2; counted `left` loops, list/count views and a slot reference go far worse (100-750).
// 2026-12-04 (rung 10): exact. The rank is read into an int first (`int n = counts[c]; *RT_REC(.., c + 1, n) = record; counts[c]++;`): the zero-extended count is then evaluated before `c + slot`, so ecx is taken when the slot is reloaded and VC6 picks esi. `counts[c]++` inside the index, or an `int n = counts[c]++` temp, evaluates the count after the sum (ecx free). unsigned n also matches; char/short/unsigned char n do not.
void RecordTable::FUN_00490470(const char* file)
{
    if (!File::Exists(file)) {
        dirty = 1;
        return;
    }
    File stream;
    stream.Open(file, 0x81);
    int magic;
    stream.Read(&magic, 4);
    if (magic == DAT_004ff350) {
        stream.Read(this, 0x133440);
        Cipher cipher;
        cipher.Decrypt((DWORD*)this, DAT_004ff3d4, 0x4cd10);
    } else if (magic == DAT_004ff34c) {
        dirty = 1;
    } else if (magic == DAT_004ff348) {
        dirty = 1;
        for (int g = 0; g < 5; g++) {
            int base = !g ? 0 : g * 11 + 2;
            for (int h = 0; h < 13; h++) {
                for (int k = 0; k < 23; k++) {
                    for (int e = 0; e < 10; e++) {
                        if (g > 0 && h > 10) {
                            ScoreRecord skipped;
                            stream.Read(&skipped, 0x60);
                        } else {
                            stream.Read(RT_REC(base + h, k, e), 0x60);
                            RT_REC(base + h, k, e)->unk1e = DAT_004ff354[(char)RT_REC(base + h, k, e)->unk1e];
                        }
                    }
                }
            }
        }
    } else if (magic == DAT_004ff344) {
        dirty = 1;
        for (int g = 0; g < 5; g++) {
            int base = !g ? 0 : g * 11 + 2;
            for (int h = 0; h < 10; h++) {
                unsigned char counts[22];
                memset(counts, 0, sizeof counts);
                for (int e = 0; e < 10; e++) {
                    OldScoreRecord old;
                    stream.Read(&old, 0x68);
                    if (g == 0 || h < 8) {
                        ScoreRecord record;
                        memcpy(record.name, old.name, 0x1e);
                        record.unk1e = DAT_004ff354[old.carClass];
                        record.unk1f = old.unk24;
                        record.date = old.date;
                        memcpy(record.splits, old.splits, sizeof(old.splits));
                        record.time = old.time;
                        record.unk5c = 0.0f;
                        *RT_REC(base + h + 3, 0, e) = record;
                        int c = record.unk1f - 1;
                        int n = counts[c];
                        *RT_REC(base + h + 3, c + 1, n) = record;
                        counts[c]++;
                    }
                }
            }
        }
    }
    stream.Close();
}

// FUNCTION: RALLYTROPHY 0x490820
// Saves the table (when dirty) as the current file version, enciphered.
void RecordTable::FUN_00490820(const char* file)
{
    if (dirty) {
        File stream;
        stream.Open(file, 0x82);
        stream.Write(&DAT_004ff350, 4);
        BYTE* copy = new BYTE[0x133440];
        memcpy(copy, this, 0x133440);
        Cipher cipher;
        cipher.Encrypt((DWORD*)copy, DAT_004ff3d4, 0x4cd10);
        stream.Write(copy, 0x133440);
        delete copy;
        stream.Close();
        dirty = 0;
    }
}

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x490920
// SYMBOL: _$E23
typedef void Generated_490920();

// FUNCTION: RALLYTROPHY 0x490940
// SYMBOL: _$E22
typedef void Generated_490940();
