#include <string>
#include <stdexcept>
#include "rallytrophy.h"
#include "unk_4ab910.h"
extern char* PTR_s_Out_of_memory_0050216c;
extern void* __cdecl PoolAlloc(unsigned int);
extern void __cdecl PoolFree(void*);
// NONMATCHING: RALLYTROPHY 0x4ab910
// MSVC6 exception temporary layout and per-format loop register allocation differ.
// Tried 2026-10-31: 6 discarded Bal(1) calls at start restore the out-of-line std::string _Eos/inline budget (348->199 with palette index form + exact 565/5551/4444 expressions from the asm); volatile zero `z` for the null test, h loaded before w: 175. Still differs: original keeps 0 in ebp (cmp esi,ebp in h guards, xor ebp,ebp after the call, not before) and `mov [esp+0x18],edi` spills sit after the alloc args; per-case row/h spill registers differ.
// Tried 2026-11-01 re-pass: 21 variants (z read-zero after alloc, h>z/x>z guards, volatile w/h loads, w-before-h, n=w*h*4 local, result split decl, fm local, named string temp, Bal moves): all 175-198 vs base 175; the compiler ignores z in guards and the ebp-zero / post-alloc spill order never moved.
// Tried 2026-11-01 Bal sweep: start 0-12 (0/1 worse 182/183, 2-12 all 175 at 1540 bytes), end 0-12 on start 0/2/6 (1 gives 225 at 1532, 2+ shrink to 1304/1264 and 250+ differ): no gain, still 175.
// 2026-11-16 pass: 175 -> 128 insns differ, code+jump table now 1556 = original (was 1540): case 5 '++s' in the for-increment, g/r split (g=,r=,g|=,a=,r|=), case 6 and case 1/2 declarations in b,g,r(,a) order; ~120 variants (z forms, or-order permutations, s++ tail in case 6) rejected. Left: volatile z prologue stores (orig keeps img/0 in edi/ebp across the whole function), case 3 row in eax vs ebp (ebp is the zero in the original), cmp/test h guards in cases 2/3.
// 2026-12-06 rung 10 (Sonnet, ~85 compiles): the volatile `z` is what costs the prologue: without it the pre-call spills of img/w match the original (893 -> 1221 raw bytes only because everything shifts; normalised line diff 158 -> 171) and the only first-divergence left is `xor ebp,ebp` + `cmp eax,ebp` after PoolAlloc (we emit `test eax,eax`, zero reg appears later in the throw block, so h guards stay `test`). Per NOTES 'Zero-constant register' the zero is hoisted to the dominator of its uses: the original needs a zero use in the main path. Not it (all identical to plain, folded): `T* result=0` / `row=0` / `d=0` before the alloc, `int zero=0` (+ (void)&zero, Bal(zero), &zero pointer), `!result`, `0==result`, `new unsigned[w*h]`, string named temp, unsigned h/w, y-counted/function-scope x loops, `i=0` reused as x counter; non-volatile `*(int*)&z=0`; volatile z placed after the loads or after the alloc (158/196).
// 2026-12-08 (steering cleanup): removed volatile z (null test is now `!result`). Steering bought: 893 differing bytes at 1556 -> 1221 at 1552 plain (see 2026-12-06 note). Retried zero-use forms (result=0 then assign, `== 0`, unused/used int n/y/i=0): all 1221, folded.
// 2026-12-08 steering cleanup (merge): the six discarded Bal(1) calls removed (steering in a non-exact function): 1552/1221 -> 1548/1304 differing. They stood in for inline expansions the original has and we lack (inline budget); finding those real inline sites is the lead.
// 2026-12-08 iteration 85 (~12 compiles): 2 discarded inline calls anywhere before the throw give 1552/1221 (1 does nothing, 3-6 the same as 2): the copy's _Eos is the only expansion short. No real site found before the throw: Ident()/accessor-style h/w loads (initialiser or assignment), an ArgbBytes(w,h) size helper, a NewArgb(count) alloc helper (with or without a probe) are not counted; an AllocOrThrow() inline helper wrapping the alloc+throw collapses the strings (1152/1417); the ConvertImageFormat TU content prepended to this file changes nothing (no TU-context effect).
// 2026-12-09 iteration 103 (~60 compiles, no change, insdiff --norm 155): the zero register EXISTS only with >=1 more zero store in the first throw than ours (1-8 volatile zero stores there flip the null test and all 8 h guards to `cmp esi,zero`, but the zero lands in ecx and splits in the throw block; the original keeps it in ebp across the whole string ctor); Bal(1) x2 inlines _Eos (143 lines) without making the zero exist. Not it: result/void* split, `if (result)` wrapper with the throw after (708), row hoisted to function scope (280, 1504 bytes), named string / logic_error(const char*) / named exception / assign() forms (155-216), std::string(P, strlen(P)) or char_traits::length (puts the zero in ebp and gives the cmp guards, but orders the scas before the Tidy stores and w guards also turn cmp: 189-199 lines). Left: the missing zero use inside the throw and what keeps the zero range alive past `or ecx,-1`.
// 2026-12-09 iteration 122, rung 3b (~38 compiles, no change kept, 1548/1304/155): the zero register is hoisted to the dominator block and placed before its first use in it, so its register depends on whether that use is before the PoolAlloc call: a volatile zero store BEFORE the call (any form) puts the zero live across the call in ebp and makes the whole first throw identical to the original (xor eax,eax, [38]/[3c]=ebp, [34]=edx, cmp eax,ebp, all h guards cmp); with Bal(1) x2 for the inline _Eos that is 130 lines (steering, 1556 bytes). Zero stores AFTER the call (in the throw, or `vz` after the alloc) put the zero in ecx right after the call (cmp eax,ecx; 164-195). The original therefore has a zero use before the call in the entry block that emits no code; `T* r=0; r=alloc`, `top=0` offset, `+base` (0) size/index terms (the last inlines _Eos like Bal x2: 143) are folded and do not make it exist. Hand-written CStr/AStr string temps (as 0x4ab010, 3 plain zero stores) also create the ebp zero at the top (147/177 lines, 1448/1392 bytes) but are puns and change the throw. Not kept; lead: find a natural pre-call zero use.
// 2026-12-14 (iteration 147, rung 3b, ~32 compiles): natural gains 155 -> 145 insdiff --norm lines (size 1548 / 1304 unchanged; the built size counts the 32-byte jump table + nop, real code is 8 bytes short of the original): cases 1/2 advance `++s` in the for-increment like case 5 (-4), case 5 declares g before `b|=b>>5` (-6). Rejected: y=0 / y-counted loop, w before h, h*w / <<2 size, `0<h`, `== (T*)0`, `int z=0` use, ++s placement variants in case 1. Left: the zero register still absent (all `cmp esi,ebp` guards, case 3/4 row in ebp vs eax, edi/esi string-pointer swap) and the inline _Eos at the last copy.
// 2026-12-14 (iteration 159, rung 3b, ~38 compiles): PoolAlloc(img->width*img->height*4) read straight from the members before the h/w locals (loads width then height as the original; 145 -> 131 lines), case 4/7 copy loops and case 2/6 index the source `s[x]` with `x<w` instead of walking `++s` (case 2 alone: 131 -> 10 lines, the zero-in-ebp/test-vs-cmp hunks vanish; case 6 -> 8; cases 1/5 indexed change nothing so they stay walking), size now 1556 = original (the earlier 1523 was a stale figure, jump table included now), 1304 -> 53 differing bytes, insdiff 145 -> 8 lines. Left: edi/esi swap of the Out-of-memory string pointer in the throw (only the file-static outOfMemory fixes it, rejected) and two epilogue reload orders (ebx,edi,ebp vs ebx,ebp,edi; eax,edi,ebx vs eax,ebx,edi). Not it: msg local / (const char*) cast, row declaration order, row+=stride before --h, row declared in the for-init (C2360 except the last case).
// 2026-12-14 merge review: kept (natural: indexed s[x] reads, PoolAlloc reading img->width*img->height like the original). The original is 1524 bytes of code plus a 32-byte switch table at 0x4abf04 (functions.csv's 1523 omits the table); now 1556 = 1556, 1304 -> 53 differing.
unsigned int* __fastcall FUN_004ab910(ImgW5* img, int)
{
    unsigned int* result = (unsigned int*)PoolAlloc(img->width*img->height*4);
    int h = img->height;
    int w = img->width;
    if (!result) throw std::logic_error(std::string(PTR_s_Out_of_memory_0050216c));
    unsigned int* d = result;
    unsigned char* row;
    switch (img->format) {
    case 0:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride)
            for (int x=0; x<w; ++x) {
                int i=row[x]*3; unsigned char* pal=img->palette;
                *d++=(((pal[i+2]|0xffffff00)<<8)|pal[i+1])<<8|pal[i];
            }
        break;
    case 1:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned short* s=(unsigned short*)row;
            for (int x=w; x>0; --x, ++s) {
                unsigned int v=*s, b=(v&31)<<3, g=(v&0x3e0)<<6, r=(v&0x7c00)<<9;
                *d++=((g&0x1fe000|r&0xffe0001f|b)>>5)|r|g|b|0xff000000;
            }
        }
        break;
    case 2:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned short* s=(unsigned short*)row;
            for (int x=0; x<w; ++x) {
                unsigned int v=s[x], b=(v&31)<<3, g=(v&0x7e0)<<5, r=(v&0xf800)<<8;
                *d++=((((g>>1)&0x1fe000)|(r&0xffe0001f)|b)>>5)|r|g|b|0xff000000;
            }
        }
        break;
    case 3:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned char* s=row;
            for (int x=w; x>0; --x, s+=3) *d++=(((s[2]|0xffffff00)<<8)|s[1])<<8|s[0];
        }
        break;
    case 4:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned int* s=(unsigned int*)row;
            for (int x=0; x<w; ++x) *d++=s[x]|0xff000000;
        }
        break;
    case 5:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned short* s=(unsigned short*)row;
            for (int x=w; x>0; --x, ++s) {
                unsigned int v=*s;
                unsigned int b=(v&31)<<3;
                unsigned int g=(v&0x3e0)<<6; b|=b>>5;
                unsigned int r=(v&0x7c00)<<9;
                g|=(g>>5)&0xff00;
                unsigned int a=v&0x8000;
                r|=(r>>5)&0xff0000;
                if (a) a=0xff000000;
                *d++=a|r|g|b;
            }
        }
        break;
    case 6:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned short* s=(unsigned short*)row;
            for (int x=0; x<w; ++x) {
                unsigned int v=s[x], b=(v&15)<<4, g=(v&0xf0)<<8, r=(v&0xf00)<<12, a=(v&0xfffff000)<<16;
                *d++=((r&0xff00000|a&0xf000000f|g&0xff000|b)>>4)|a|r|g|b;
            }
        }
        break;
    case 7:
        row=img->pixels;
        for (; h>0; --h, row+=img->stride) {
            unsigned int* s=(unsigned int*)row;
            for (int x=0; x<w; ++x) *d++=s[x];
        }
    }
    return result;
}
// NONMATCHING: RALLYTROPHY 0x4abf30
// TGA loader exception temporaries, header access widths and RLE loop scheduling differ.
// Tried 2026-10-31: 395->172: switch() for format/palette depth (cmp/je chain, signed count), pixel[8] (moves it with the string temps), bpp stores before width/height, per-branch row/step setup from a (header[17]>>5)&1 flag, ReadByte declared int (no movzx), n computed inside each RLE arm; Bal(1) sweeps (start/mid/end, 1-13) and throw/ctor forms did not change the third throw. Still differs: stack slots of the exception temps (orig pixel above them), third throw's std::string ctor/copy inlined in the original only, flag/type register swap (cl/dl).
// Tried 2026-11-01 re-pass: 6 discarded Bal(1) at function start (the sweep that matters; 3-5 give 136, 2 none) 172->114; ~35 variants: pixel/header decl order and scope (no effect or worse), inline_depth 0-255, named string/throw forms for the pixel-alloc throw; still differs: exception-temp slot (orig 0x30, ours 0x28, pixel swapped with it), esi/edi in the string copy, one string tail inlined (store) where ours calls out of line, cl/dl flag swap.
// 2026-11-16 pass: pixel[8] -> pixel[5] (any size 3-5 puts the exception temps below it, as in the original; texel reads are at most 4 bytes), row/step setup reads img->stride per branch (no hoist) 114 -> 86 insns, 2023 -> 2030 bytes; ~60 variants rejected: Bal grids, top/type declaration forms (int/uint/short top cost movzx/xor), pixel/header order, HStr twin for site-1 temp (worse), msg local (306 insns). Left: logic_error copy _Eos stays out of line at the last throw (inline budget), top/type cl/dl swap, h/w registers follow it.
// 2026-12-06 rung 10: file-static `static const char* outOfMemory` for this function (as VidImage::Create) fixes the edi/esi string-pointer swap at both Out-of-memory throws (587 -> 583; FUN_004ab910 keeps the extern: the static changed its size); Bal(1) x14 (13 is still 583; 14-24 give 525) lets the third logic_error copy inline its _Eos like the original (2030 -> 2032 bytes); `unsigned top` instead of uchar (xor edx,edx + cmp edx,ebx, but the original size and the loop registers) 525 -> 106 differing bytes at 2034. Left: top is edx/type cl in ours, original top cl (uchar, test cl,cl)/type dl; ~50 variants of top/type declaration/placement/use count, switch dispatch, split row/step ifs gave nothing.
// 2026-12-06 merge review: NOT adopted: the file-static outOfMemory (a different data object than PTR_s_Out_of_memory_0050216c, which the rest of this file and the original use) and the 22 Bal(1) calls (steering is only allowed in an exact function). Kept only `unsigned top`: 587 -> 559, 2032 vs 2034 bytes. The 106-byte state (static + 22 Bal + unsigned top) is the lead if the cl/dl top/type swap is ever solved.
// 2026-12-06 rung 2 (size gap): the missing 2 bytes are the third logic_error copy's inlined _Eos (mov ecx,[esp]/mov [esp],ebp/mov byte [ecx+ebp],0 vs push/lea/call out of line); only Bal(1) x22 closes it (2034, 110 differing), no Bal-free form found. ~20 variants on that base: top as uchar/char/schar/bool/&32/ushort/macro (529-580, 2029-2040 bytes; uchar shifts ebx-zero and cmp/test selection globally), local `type` int/uchar/uint at function head or before switch (1424+ worse). Nothing adopted.
// 2026-12-08 steering cleanup (merge): the six discarded Bal(1) calls removed (steering in a non-exact function): 2032/559 -> 1900/829; the size drop (134 bytes) shows the std::string ops go out of line without them, so the original has real inline expansions here that ours lacks (a lead: hand-expanded string helpers, inline accessors).
// 2026-12-08 inline-site hunt (Sonnet, ~55 compiles): the original's third string site is the most expanded one (ctor assign fully inline with max_size/_Xlen, logic_error copy _Grow + inline _Eos); ours is shaped like sites 1-2. Statements BEFORE the first throw raise it: 2 real inline calls (`int m=Mode(Mode(0xa1))`) -> 2030 bytes/740 differing, >=14 -> 2034/110, 3-4 same as 2, 5 drops back; discarded Bal after throw 1 overshoots (2161), trailing ones shrink it (1739); value-used accessors for header reads (Le16, Fld, a TgaHeader struct with 9 getters) all land AFTER the sites and shrink them (1758-1993); unused inline definitions, `std::logic_error(const char*)`, named msg local, PxStr twin with inline _Eos at site 3 (1937 but 920 differing) gave nothing. No natural inline site before throw 1 found.
// 2026-12-08 iteration 85 (~25 compiles): calls.py: at site 3 ours calls _Eos in the string ctor and assign for the logic_error copy; the original inlines both (copy = _Tidy+_Grow calls). Probes: 2 discarded inline calls anywhere before site 3 (start, after the header read, before the palette or the pixel alloc) give 2030/740 with only the two _Eos left out of line; after site 3 they shrink it (1798); 4 -> 2032/817, 8 -> 1993, 14 at the header -> 2161 (overshoot), 14 at the start with the file-static outOfMemory -> 2034/106 (the old ballast state). Real candidates tried before site 3: Le16() header-field helper (x3, not counted), SetEntry() palette helper (byte args 1896/1412, uint args 1984/1441: copy expands but the ctor collapses, palette code changes), SetDepth() bpp/bytesPerPixel/stride helper (1937/1500, same shape), +SetSize() (1904/1459), FormatForDepth() switch helper (1947/1454). The file-static outOfMemory alone: 829 -> 825 (not kept, see 2026-12-06 review). Open.
// 2026-12-13 (iteration 123, rung 3b, ~65 compiles): format from header[16] as an if/else-if chain instead of switch: 2 more string expansions inline (1900 -> 2030 bytes vs 2034, 829 -> 772 differing, insdiff 158 -> 120; only the two logic_error-copy _Eos calls at sites 2/3 stay out of line). The inline budget follows how many tests precede the throws: 3-6 discarded `if (header[16]==1) {}` after the original switch give 2032/559 (88 lines) and 6 give 2034/110 (62 lines; steering, not kept); a hybrid `if (==16) ... else switch` 764/112; the chain emits jne layout where the original has cmp/je x3 + default first (switch layout), so a natural source with more test nodes AND a switch is still the lead. Not it: preset format + switch, ternary, palette switch as if chain (1175), second switch (2055), case 8, local bpp (int/uchar), uchar/char/bool top and typed `type` local with the extra tests (529, top cl/dl swap stays), file-static string pointer (54 lines, different data object).
// 2026-12-14 (iteration 144, rung 3b, ~75 compiles): `unsigned char top` with the if-chain format (cl/dl top/type swap gone, insdiff 120 -> 88 lines, 2030 vs 2034, raw differing 772 -> 864), RLE `total` local dropped and w loaded before h in the 0x9 branch (lever u): 2032 bytes/101 lines alone; dropping total in both RLE branches alone gives 2034 bytes/616 differing/110 lines, but the original keeps total (imul esi,edx stored before the top test) and every form that keeps it in both branches lands 118-125 lines; top as `header[17]&32` / bool / header read in place, done+=n placements, palette test as switch, hoisted top/bpp/width reads, format switch (1900 bytes) all no better. Left: total spill in the RLE branches, the two logic_error-copy _Eos calls (2+2 bytes), 0x4abf30 string temps.
// Merge review 2026-12-14 (iteration 144): NOT merged. The 120 -> 88 line gain needs `total` dropped from the RLE branches (and w/h order differing per branch), but the original computes total (imul, stored before the top test) and differing bytes rose 772 -> 864; `unsigned char top` alone is worse (2028 bytes, 121 lines).
// 2026-12-14 (iteration 154, rung 3b, ~22 compiles): RLE branches load width before height (`int w=..; int h=..; int total=w*h`) and the 0x9 branch drops its `stride` local (reads img->stride like the 0xa branch): 2030 -> 2034 bytes (size gap closed), 772 -> 478 differing, insdiff 122 -> 112 lines. Not it: top as uchar on this base (2032/786, 99 lines), h*w order, x/done order, 0x9 step/row swap (2025), uchar top via ?: or declared early. Left: total spill/top test (test cl,cl vs cmp reg,ebx) and top/type register swap, format chain layout, two _Eos calls.
int __fastcall FUN_004abf30(ImgW5* img, int, const char* name)
{
    File file(name,0xa1);
    if (((ImageFileOps*)&file)->Error()) throw std::logic_error(std::string("Bitmap not loaded"));
    unsigned char header[18];
    unsigned char pixel[5];   // the original reserves this little; like it, an unvalidated bpp > 40 would overrun it
    file.Read(header,18);
    ((ImageFileOps*)&file)->Skip(header[0]);
    int count=header[5]|header[6]<<8;
    if (header[16]==16) img->format=1; else if (header[16]==24) img->format=3; else if (header[16]==32) img->format=7; else img->format=0;
    if (header[2]==1 || header[2]==9) {
        img->palette=(unsigned char*)PoolAlloc(0x300);
        if (!img->palette) throw std::logic_error(std::string(PTR_s_Out_of_memory_0050216c));
        unsigned char* p=img->palette+(header[3]|header[4]<<8)*3;
        switch (header[7]) {
        case 16:
            for (; count>0; --count, p+=3) {
                file.Read(pixel,2);
                unsigned int v=pixel[0]|pixel[1]<<8;
                p[0]=(unsigned char)(v<<3); p[1]=(v>>2)&0xf8; p[2]=(v>>7)&0xf8;
            }
            break;
        case 24:
            for (; count>0; --count, p+=3) {
                file.Read(pixel,3);
                p[0]=pixel[0]; p[1]=pixel[1]; p[2]=pixel[2];
            }
            break;
        case 32:
            for (; count>0; --count, p+=3) {
                file.Read(pixel,4);
                p[0]=pixel[0]; p[1]=pixel[1]; p[2]=pixel[2];
            }
        }
    }
    img->width=header[12]|header[13]<<8;
    img->height=header[15]<<8|header[14];
    img->bpp=header[16]; img->bytesPerPixel=(img->bpp+7)>>3;
    img->stride=img->width*img->bytesPerPixel;
    img->pixels=(unsigned char*)PoolAlloc(img->bytesPerPixel*img->height*img->width);
    if (!img->pixels) throw std::logic_error(std::string(PTR_s_Out_of_memory_0050216c));
    unsigned top=(header[17]>>5)&1;
    if (header[2]==1 || header[2]==2) {
        if (top) file.Read(img->pixels,img->bytesPerPixel*img->height*img->width);
        else {
            unsigned char* row=img->pixels+(img->height-1)*img->stride;
            int stride=img->stride;
            for (int y=0; y<img->height; row-=stride, ++y) file.Read(row,stride);
        }
    } else if (header[2]==9) {
        int w=img->width; int h=img->height; int total=w*h;
        int x=0, done=0;
        unsigned char* row; int step;
        if (top) { row=img->pixels; step=img->stride; }
        else { row=img->pixels+(h-1)*img->stride; step=-img->stride; }
        while (done<total) {
            int packet=((ImageFileOps*)&file)->ReadByte();
            if (packet&128) {
                int n=(packet&127)+1;
                done+=n;
                unsigned char v=((ImageFileOps*)&file)->ReadByte();
                for (; n>0; --n) {
                    row[x++]=v;
                    if (x>=img->stride) { x=0; row+=step; }
                }
            } else {
                int n=(packet&127)+1;
                done+=n;
                for (; n>0; --n) {
                    row[x++]=((ImageFileOps*)&file)->ReadByte();
                    if (x>=img->stride) { x=0; row+=step; }
                }
            }
        }
    } else if (header[2]==10) {
        int w=img->width; int h=img->height; int total=w*h;
        int x=0, done=0;
        unsigned char* row; int step;
        if (top) { step=img->stride; row=img->pixels; }
        else { step=-img->stride; row=img->pixels+(h-1)*img->stride; }
        while (done<total) {
            int packet=((ImageFileOps*)&file)->ReadByte();
            if (packet&128) {
                int n=(packet&127)+1;
                done+=n;
                file.Read(pixel,img->bytesPerPixel);
                for (; n>0; --n) for (int k=0; k<img->bytesPerPixel; ++k) {
                    row[x++]=pixel[k];
                    if (x>=img->stride) { x=0; row+=step; }
                }
            } else {
                int n=(packet&127)+1;
                done+=n;
                n*=img->bytesPerPixel;
                for (; n>0; --n) {
                    row[x++]=((ImageFileOps*)&file)->ReadByte();
                    if (x>=img->stride) { x=0; row+=step; }
                }
            }
        }
    } else { file.Close(); return 0; }
    file.Close();
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4ac730
int __fastcall FUN_004ac730(ImgW5* img, int, const char* name)
{
    unsigned char h[18];
    h[0]=28; h[1]=0; h[2]=2;
    h[3]=0; h[4]=0; h[5]=0; h[6]=0; h[7]=0;
    h[8]=0; h[9]=0; h[10]=0; h[11]=0;
    h[12]=(unsigned char)img->width; h[13]=(unsigned char)(img->width>>8);
    h[14]=(unsigned char)img->height; h[15]=(unsigned char)(img->height>>8);
    h[17]=32;
    if (img->format<5) {
        const int& height = img->height;
        ((ImageOps*)img)->Convert(3);
        h[16]=24;
        File f;
        if ((char)f.Open(name,0x82)) {
            f.Write(h,18);
            f.Write("Bugbear Entertainment Ltd. \0",h[0]);
            int n = height * img->width;
            f.Write(img->pixels,n*3);
            f.Close();
        }
    } else {
        ((ImageOps*)img)->Convert(7);
        h[16]=32;
        File f;
        if ((char)f.Open(name,0x82)) {
            f.Write(h,18);
            f.Write("Bugbear Entertainment Ltd. \0",h[0]);
            const int& height = img->height;
            int n = height * img->width;
            f.Write(img->pixels,n*4);
            f.Close();
        }
    }
    return 1;
}

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}
static __forceinline void ClampChannel(float& v)
{
    if (*(int*)&v<0) v=0.0f;
    else if (*(int*)&v>0x437f0000) v=255.0f;
}
// NONMATCHING: RALLYTROPHY 0x4ac920
// Bilinear arithmetic is complete; x87 temporaries, clamp expansion and register allocation differ.
// Tried 2026-10-30 night: byte-struct texels (PxQ), per-channel hi/lo clamp locals in the x loop, bpp branch flip, b ternary/else forms (260->140); j=ix+(ix<w-1) still sbb/neg vs original mov 1/jb/xor, sum order c3..c0 and stack slots still differ.
// Tried 2026-11-01 re-pass: 4 j=ix+(ix<w-1) forms (if/else, ++, int k; 160-196 worse) and 6 hi/lo clamp-local declaration orders (140-142, no gain); remaining 140 insns are slot allocation of hi/lo/weights, sum order and hoisted y-loop regs, too many for local edits.
// Tried 2026-11-01 Bal sweep: Bal(1) x0-12 at start crossed with end 0,1,2,3,4,6 (77 variants) all identical 140 insns/1074 bytes (no std::string in this function, so no inline budget to move); sum order c3..c0 with 7 hi/lo declaration orders, and 24 weight declaration permutations (151+ worse, 1067 bytes): no gain; original stores w0->-8,w1->-0x14,w2->-0x1c with w3 on the x87 stack and sums terms in w3,w2,w1,w0 order.
// 2026-11-16 pass: sums c3..c0, branch 'one' + byte-offset j4=(ix+one)<<2 for c1/c3, dst via img->pixels (140 -> 4 normalised hunk lines, 1085 vs 1080); left: y-loop head reloads edi=height (orig restores it with mov edi,ecx at the loop tail).
// 2026-11-18: y-loop edi reload unchanged (4 lines, 1085) by: do/while+guard, goto loop, while loop, hh/H copy in cond or body or everywhere, register h, rows countdown, height>y, y++, y declared outside, extra height use; hm=height-1 with y<=hm 54 worse.
// 2026-11-18 round 2 (slot order): 256 variants of 'blue=lo0/hi0' assigned-from-local (extra refs) = identical code (const-folded); 24 hi-perms, 24 lo-perms, 24 c0..c3 declaration orders: raw insdiff never below 216 (c orders worse, up to 410).
// 2026-12-06 rung 10 (Sonnet): first divergence is the y-loop plumbing (ours: back edge targets `mov edi,[ebp+0xc]` and the guard jumps over it; original keeps edi=height through the loop and restores it with `mov edi,ecx` before the back-edge jb) and the frame: in the original the four fistp temps (-0x60,-0x7c,-0x90,-0x74) are interleaved with the hi/lo floats in the low 2-ref group BELOW the four PxQ structs (-0x40..-0x58, stride 8), ours puts the fistp temps (-0x3c..-0x48) ABOVE the structs: raw bytes only match once that order does. Not it: nameless RoundF() operands in the expression, raw __asm fld/fistp in the body, ib..ia declared at function/loop scope or reversed (identical code).
// 2026-12-08 rung 2 (Sonnet), insdiff --norm stays 4 lines (1085): const params, y/x decl placement and step forms, y!=height, fy/a/b commuted or split, hm1/wm1 hoists, local height copy h in fy/alloc/loop/post (all unify to same code), post-loop statement orders (6-20 worse), shared Scale16 forceinline for fy/fx, row helper (69 worse), int y; the y-loop head reload `mov edi,[ebp+0xc]` (orig restores edi=ecx before the back-edge jb) never moved.
// 2026-12-09 rung 3 (Sonnet): slot order is a function of the compare/use order of hi/lo (declaration order, names and clamp spelling change nothing: fixed permutation [3,0,4,1,6,2,7,5] of the use index); 300 random hi/lo declaration orders, RoundF/FloatToInt/RoundTo/raw-asm result forms (r temps stay above the PxQ structs, ib..ia too), by-value Clamp helpers (constants fold, norm 48), Below() helpers, product/fy spellings, permute.py 12 rounds: no gain, insdiff --norm stays 4. Original keeps r at the same rank as hi/lo (below the structs); ours ranks r above.
// 2026-12-09 iteration 116, rung 2b (Sonnet): only the y-loop edi plumbing is left (+5: ours has a back-edge landing pad `jmp; mov edi,[ebp+0xc]`, the original restores edi=ecx at the tail before jb and serves exit and back edge with one copy). New forms, all identical code (4 norm lines, 1085): break-form loop, do/while with guard, y++, x loop as x++/while/!=, hm=height-1 local, dst/px/pre-declared dst forms, y declared at function scope after src, local decl order (y first: +11 worse), post-loop height store first. Count-down y loop 26 worse. Levers (a) volatile and (b) call fence do not apply (no member cached, no inline-result store); (d) budget: no inline helper is out of line here.
// 2026-12-14 (iteration 145, rung 3b, ~40 compiles): still 4 norm lines, 1085 vs 1080. No gain (4 = same, else worse): alloc into dst first (12), height/width store order (6), format store after palette (6), b from src*(iy+1) forms (10/63), dst[y*width+x] (208), const oh/ow locals for img->width/height in the loop (30-176), x/y declared at function scope, wm=width-1 hoist, ptr-add b (20), one Convert call (17), src initialised from pixels (17), oldFormat read late (18), width countdown (89), ty/sy placement (32-39), alloc spelled height*width*4 / <<2 / height*(width*4) (4), cond order (9). Frame hint: original src slot is above y (-0x20 vs -0x24), ours has y above src, same edi-head plumbing remains.
// 2026-12-14 (iteration 151, rung 3b, ~48 compiles): still 4 norm lines, 1085 vs 1080; the iteration-147 sibling pattern (ebp zero after PoolAlloc) does not apply here (the zero is already ecx and shared with y=0). No gain (4 = same, else worse): img->height=y after the loop (21), y declared outside/while/for(;;) forms, 0<height-y (20), y+1<=height (13), y<=height-1 (47), (y*65536) div (20), hm/ih/q locals inside the loop (4), ih for the iy test (204), ty/sy before iy (51) or before the x loop (4), b before a / ternary b (4), entry test swapped (9), alloc order / format store after palette (12/6), Convert ternary (17), signed y (8), if(height) wrapper (5). Left: only the y-loop edi restore (ours: head pad + exit copy; original: one `mov edi,ecx` before the back-edge jb) and y/src slot order.
// 2026-12-14 (iteration 158, rung 3b, ~17 compiles): still 4 norm lines, 1085 vs 1080 (the +5 is only the y-loop head pad `jmp; mov edi,[ebp+0xc]`). No gain (4 = same, else worse): src initialised from pixels (1083 bytes but 17 lines: moves the then/else layout, slots unchanged), const unsigned& H=height bound, break-form loop with ++y at the end, (unsigned)(int)height bound, hh=height-1 hoist, local fmt copy of format, height stored before width, sy inlined as (1.0f-ty) twice (25). Removing the post-loop height use keeps the pad, so the pad is the loop-head restore of the edi=height register variable, not the exit copy. Slot ranks still differ: original sy > x > dst > ty > y > src (low to high address), ours x > dst > sy > ty > src > y.
void __fastcall FUN_004ac920(ImgW5* img, int edx, unsigned int width, unsigned int height, unsigned int format)
{
    struct PxQ { unsigned char b,g,r,a; };
    if (width==(unsigned int)img->width && height==(unsigned int)img->height) return;
    unsigned int oldFormat=img->format;
    unsigned int* src;
    if (img->bytesPerPixel!=4) {
        src=FUN_004ab910(img,edx);
        PoolFree(img->pixels); PoolFree(img->palette);
    } else src=(unsigned int*)img->pixels;
    img->format=7;
    img->pixels=(unsigned char*)PoolAlloc(width*height*4); img->palette=0;
    unsigned int* dst=(unsigned int*)img->pixels;
    for (unsigned int y=0; y<height; ++y) {
        unsigned int fy=((y<<16)/(height-1))*((unsigned int)img->height-1);
        unsigned int iy=fy>>16;
        unsigned int* a=src+img->width*iy;
        unsigned int* b;
        if (iy>=(unsigned int)img->height-1) b=a; else b=a+img->width;
        float ty=(float)(fy&65535)*0.0000152587890625f;
        float sy=1.0f-ty;
        for (unsigned int x=0; x<width; ++x) {
            float hi0=255.0f,lo0=0.0f,hi1=255.0f,lo1=0.0f,hi2=255.0f,lo2=0.0f,hi3=255.0f,lo3=0.0f;
            unsigned int fx=((x<<16)/(width-1))*((unsigned int)img->width-1);
            unsigned int ix=fx>>16;
            unsigned int one=1; if (ix>=(unsigned int)img->width-1) one=0; unsigned int j4=(ix+one)<<2;
            PxQ c0=((PxQ*)a)[ix], c1=*(PxQ*)((char*)a+j4), c2=((PxQ*)b)[ix], c3=*(PxQ*)((char*)b+j4);
            float tx=(float)(fx&65535)*0.0000152587890625f;
            float w0=(1.0f-tx)*sy, w1=tx*sy, w2=(1.0f-tx)*ty, w3=tx*ty;
            float blue=(float)c3.b*w3+(float)c2.b*w2+(float)c1.b*w1+(float)c0.b*w0+0.5f;
            float green=(float)c3.g*w3+(float)c2.g*w2+(float)c1.g*w1+(float)c0.g*w0+0.5f;
            float red=(float)c3.r*w3+(float)c2.r*w2+(float)c1.r*w1+(float)c0.r*w0+0.5f;
            float alpha=(float)c0.a*w0+(float)c2.a*w2+(float)c1.a*w1+(float)c3.a*w3+0.5f;
            if (*(int*)&blue<*(int*)&lo0) blue=0.0f; else if (*(int*)&blue>*(int*)&hi0) blue=255.0f; if (*(int*)&green<*(int*)&lo1) green=0.0f; else if (*(int*)&green>*(int*)&hi1) green=255.0f; if (*(int*)&red<*(int*)&lo2) red=0.0f; else if (*(int*)&red>*(int*)&hi2) red=255.0f; if (*(int*)&alpha<*(int*)&lo3) alpha=0.0f; else if (*(int*)&alpha>*(int*)&hi3) alpha=255.0f;
            int ib=RoundF(blue), ig=RoundF(green), ir=RoundF(red), ia=RoundF(alpha);
            *dst++=(((ia<<8|ir)<<8|ig)<<8)|ib;
        }
    }
    PoolFree(src);
    img->width=width; img->height=height; img->stride=width*4; img->bpp=32; img->bytesPerPixel=4;
    if (format!=0xffffffff) { ((ImageOps*)img)->Convert(format); return; }
    ((ImageOps*)img)->Convert(oldFormat);
}
